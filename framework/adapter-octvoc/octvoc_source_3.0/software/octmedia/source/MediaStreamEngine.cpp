/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamEngine.cpp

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
#include "../include/octmedia_base.h"
#include "../porting/MediaOs.h"
#include "../../include/vocallo/pkt_api/octvc1_pkt_api_default.h"
#include "../../include/vocallo/octvc1_macro.h"

#include <time.h>


using namespace Octasic::Media;


tOCT_UINT32 g_ulNbOpenPlayer     = 0;
tOCT_UINT32 g_ulNbOpenRecorder   = 0;
tOCT_UINT32 g_ulNbBytesAllocated = 0;
tOCT_UINT32 g_ulNbBytesPerEngine = 0;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMediaStreamEngine
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamEngine::CMediaStreamEngine(
    const tPOCTMEDIA_FSE_INST_CREATE_PARMS    fi_OctmediaFseInit  ) :		
        m_eFileIoThreadState(eMEDIA_THREAD_STATE_INIT),
        m_ePacketThreadState(eMEDIA_THREAD_STATE_INIT),
        m_eStreamerThreadState(eMEDIA_THREAD_STATE_INIT),
        m_eCaptureThreadState(eMEDIA_THREAD_STATE_INIT),
		m_dFileIoCpuUsage(0),
		m_dPacketizerCpuUsage(0),
		m_dStreamerCpuUsage(0),	
        m_hPktApiInst(fi_OctmediaFseInit->hPktApiInst), 
		m_ulMaxNumMSO(fi_OctmediaFseInit->ulMaxNumMediaStreamerObject),
        m_achMediaStreamObj(NULL), 
		m_atActiveObj(NULL), 		
        m_hActiveMsoMutex(0),
        m_hFileIoProcessSignal(0),
        m_hPacketProcessSignal(0),
        m_hStreamerProcessSignal(0),
        m_hCaptureProcessSignal(0),
		m_ulFileIoProcessSignalTimeMs(0),
		m_ulPacketProcessSignalTimeMs(0),
        m_ulFileIoThreadId(0), 
		m_ulPacketThreadId(0), 
		m_ulStreamerThreadId(0),
        m_ulCaptureThreadId(0),			
		m_LogOutput(std::clog.rdbuf()),
        m_pEngineUserContext(fi_OctmediaFseInit->pEngineUserContext ),
		m_ulEventDropCnt(0)
{
    tOCT_UINT32 ulRc = cOCTMEDIA_FSE_RC_OK;
    int iWaitTime = 0;

    m_pfnOctMediaFseEvent = fi_OctmediaFseInit->pfnOctMediaFseEvent;

    m_ulMsoMemSize = (sizeof(CMediaStreamPlayer) > sizeof(CMediaStreamRecorder)) ? sizeof(CMediaStreamPlayer) : sizeof(CMediaStreamRecorder);

    /* allocate memory for the array of MSO */
    try{
        m_achMediaStreamObj = new char [m_ulMaxNumMSO * m_ulMsoMemSize];
        g_ulNbBytesAllocated += (m_ulMaxNumMSO * m_ulMsoMemSize);
    }
    catch (bad_alloc&)
    {
        g_ulNbBytesAllocated -= (m_ulMaxNumMSO * m_ulMsoMemSize);
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_OUT_OF_MEMORY;
    }

    /* allocate memory for the array of active media stream object*/
    try{
        m_atActiveObj = new tMEDIA_STREAMER_OBJ_CTX[m_ulMaxNumMSO];
        g_ulNbBytesAllocated += (m_ulMaxNumMSO * sizeof(tMEDIA_STREAMER_OBJ_CTX) );
    }
    catch (bad_alloc&)
    {
        g_ulNbBytesAllocated -= (m_ulMaxNumMSO * sizeof(tMEDIA_STREAMER_OBJ_CTX) );
        
        /* de-allocate memory for the array of MSO */
        delete[] m_achMediaStreamObj;
        g_ulNbBytesAllocated -= (m_ulMaxNumMSO * m_ulMsoMemSize);
        
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_OUT_OF_MEMORY;
    }
    
    g_ulNbBytesPerEngine = m_ulMaxNumMSO * (m_ulMsoMemSize + sizeof(tMEDIA_STREAMER_OBJ_CTX) );

    /* Initialize the array of active Player and Recorder */
    for(unsigned long ulMsoIdx = 0; ulMsoIdx < m_ulMaxNumMSO; ulMsoIdx++)
    {
        /* Player and Recorder */
        m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive           = cOCT_FALSE;
        m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask = cOCTMEDIA_MSO_ALL_THREAD_INACTIVE;
        m_atActiveObj[ulMsoIdx].poMediaObj                          = reinterpret_cast<CMediaStreamPlayer *>(&m_achMediaStreamObj[ulMsoIdx * m_ulMsoMemSize]);

        MediaOsCreateLock( &m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
    }

    /* Create a Mutex for the active Media Stream Object (MSO) list */
    ulRc |= MediaOsCreateLock(&m_hActiveMsoMutex);

	/* Create the processing signals */
	ulRc |= MediaOsCreateSyncSignal(&m_hFileIoProcessSignal);
	ulRc |= MediaOsCreateSyncSignal(&m_hPacketProcessSignal);
	ulRc |= MediaOsCreateSyncSignal(&m_hStreamerProcessSignal);
    ulRc |= MediaOsCreateSyncSignal(&m_hCaptureProcessSignal);
    ulRc |= MediaOsCreateSyncSignal(&m_hEventProcessSignal);

	/* Initialize Log mechanism */
	{
		/* set log output (file OR console) */
		if(NULL != fi_OctmediaFseInit->szLogFileName)
		{
			m_LogFile.open((const char *)fi_OctmediaFseInit->szLogFileName, ios::out);

			if(!m_LogFile.fail())
			{
				m_LogOutput.rdbuf( m_LogFile.rdbuf() );
			}
		}

		m_LogOutput.m_uiSystemStartTimeUs = MediaOsGetTimeUs();

		SetLogOutput(&m_LogOutput);
		SetLogMask(fi_OctmediaFseInit->ulLogMask);
	}
	/* Magic number must be good before we start the threads */
    m_ulMagicNum = cMEDIA_STREAM_ENGINE_MAGIC_NUMBER;

	{
		tOCT_UINT32 ulRandomSeed;
		time_t			tCpuTime		= 0;
		time(&tCpuTime);
		ulRandomSeed = (tOCT_UINT32)(tCpuTime & 0xFFFFFFFF);
		srand(ulRandomSeed);
	}
	m_ulEngineSignature = rand();

    /* Create all Threads */
    ulRc |= MediaOsCreateThread((PSZ)"FileIoThread",
                                CMediaStreamEngine::FileIoThread,
                                cMEDIA_OS_THREADPRIO_NORMAL,
                                this,
                                cMEDIA_OS_DEFAULT_THREAD_STACK_SIZE,
                                &m_ulFileIoThreadId ); 
    
    ulRc |= MediaOsCreateThread((PSZ)"PacketThread",
                                CMediaStreamEngine::PacketThread,
                                cMEDIA_OS_THREADPRIO_NORMAL,
                                this,
                                cMEDIA_OS_DEFAULT_THREAD_STACK_SIZE,
                                &m_ulPacketThreadId ); 

    ulRc |= MediaOsCreateThread((PSZ)"StreamerThread",
                                CMediaStreamEngine::StreamerThread,
                                cMEDIA_OS_THREADPRIO_NORMAL,
                                this,
                                cMEDIA_OS_DEFAULT_THREAD_STACK_SIZE,
                                &m_ulStreamerThreadId );

    ulRc |= MediaOsCreateThread((PSZ)"CaptureThread",
                                CMediaStreamEngine::CaptureThread,
                                cMEDIA_OS_THREADPRIO_NORMAL,
                                this,
                                cMEDIA_OS_DEFAULT_THREAD_STACK_SIZE,
                                &m_ulCaptureThreadId ); 

    ulRc |= MediaOsCreateThread((PSZ)"EventThread",
                                CMediaStreamEngine::EventThread,
                                cMEDIA_OS_THREADPRIO_NORMAL,
                                this,
                                cMEDIA_OS_DEFAULT_THREAD_STACK_SIZE,
                                &m_ulEventThreadId ); 

    mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

    /*Wait for the threads to be completly started before returning */
    while( eMEDIA_THREAD_STATE_INIT == m_eFileIoThreadState   ||
           eMEDIA_THREAD_STATE_INIT == m_ePacketThreadState   ||
           eMEDIA_THREAD_STATE_INIT == m_eStreamerThreadState ||
           eMEDIA_THREAD_STATE_INIT == m_eCaptureThreadState  ||
           eMEDIA_THREAD_STATE_INIT == m_eEventThreadState  )
    {
        MediaOsSleepMs(100);
	    iWaitTime += 100;
	    if(iWaitTime > 10000)
	    {
            ulRc = (tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK;
            if( eMEDIA_THREAD_STATE_INIT == m_eStreamerThreadState )
                Log( eLOG_ENGINE_STREAMER_THREAD_STATUS, " Streamer | Thread not started" );
            if( eMEDIA_THREAD_STATE_INIT == m_eCaptureThreadState )
                Log( eLOG_ENGINE_CAPTURE_THREAD_STATUS,  " Capture  | Thread not started" );
            if( eMEDIA_THREAD_STATE_INIT == m_eFileIoThreadState )
                Log( eLOG_ENGINE_FILE_IO_THREAD_STATUS,  " FileIo   | Thread not started" );
            if( eMEDIA_THREAD_STATE_INIT == m_ePacketThreadState )
                Log( eLOG_ENGINE_PACKET_IO_THREAD_STATUS, " Packet  | Thread not started" );
            if( eMEDIA_THREAD_STATE_INIT == m_eEventThreadState )
                Log( eLOG_ENGINE_PACKET_IO_THREAD_STATUS, " Event  | Thread not started" );


		    mMEDIA_DEBUG_ASSERT(!"Much too long, the threads should have started!");
		    break;
	    }
    }

    /*An error occurred, clean-up the allocated ressources */
    if( ulRc )
    {
        /*Stop threads that have been started */
        /* FileIo Thread */
        if( m_eFileIoThreadState == eMEDIA_THREAD_STATE_INIT ) {
            m_eFileIoThreadState = eMEDIA_THREAD_STATE_STOP;
        } else {
            m_eFileIoThreadState = eMEDIA_THREAD_STATE_STOP_REQUEST;
	        MediaOsSetSyncSignal(m_hFileIoProcessSignal);
        }

        /* Packet Thread */
        if( m_ePacketThreadState == eMEDIA_THREAD_STATE_INIT ) {
            m_ePacketThreadState = eMEDIA_THREAD_STATE_STOP;
        } else {
            m_ePacketThreadState = eMEDIA_THREAD_STATE_STOP_REQUEST;
           	MediaOsSetSyncSignal(m_hPacketProcessSignal);
        }

        /* Streamer Thread */
        if( m_eStreamerThreadState == eMEDIA_THREAD_STATE_INIT ) {
            m_eStreamerThreadState = eMEDIA_THREAD_STATE_STOP;
        }else {
            m_eStreamerThreadState = eMEDIA_THREAD_STATE_STOP_REQUEST;
        	MediaOsSetSyncSignal(m_hStreamerProcessSignal);
        }
        
         /* Capture Thread */
        if( m_eCaptureThreadState == eMEDIA_THREAD_STATE_INIT ) {
            m_eCaptureThreadState = eMEDIA_THREAD_STATE_STOP;
        } else {
            m_eCaptureThreadState = eMEDIA_THREAD_STATE_STOP_REQUEST;
            MediaOsSetSyncSignal(m_hCaptureProcessSignal);
        }

        /* Event Thread */
        if( m_eEventThreadState == eMEDIA_THREAD_STATE_INIT ) {
            m_eEventThreadState = eMEDIA_THREAD_STATE_STOP;
        } else {
            m_eEventThreadState = eMEDIA_THREAD_STATE_STOP_REQUEST;
            MediaOsSetSyncSignal(m_hEventProcessSignal);
        }


        /* wait for all threads to stop */
        while(( eMEDIA_THREAD_STATE_STOP != m_eFileIoThreadState)  ||
              ( eMEDIA_THREAD_STATE_STOP != m_ePacketThreadState)  ||
              ( eMEDIA_THREAD_STATE_STOP != m_eStreamerThreadState ||
                eMEDIA_THREAD_STATE_STOP != m_eCaptureThreadState ||
                eMEDIA_THREAD_STATE_STOP != m_eEventThreadState ))
        {
            MediaOsSleepMs(100);
		    iWaitTime += 100;
		    if(iWaitTime > 30000)
		    {
			    mMEDIA_DEBUG_ASSERT(!"Much too long, the threads should have stopped!");

                if( eMEDIA_THREAD_STATE_STOP != m_eStreamerThreadState )
                    Log( eLOG_ENGINE_STREAMER_THREAD_STATUS, " Streamer | Thread not stopped (system cleanup failed )" );
                if( eMEDIA_THREAD_STATE_STOP != m_eCaptureThreadState )
                    Log( eLOG_ENGINE_CAPTURE_THREAD_STATUS,  " Capture  | Thread not stopped (system cleanup failed )" );
                if( eMEDIA_THREAD_STATE_STOP != m_eFileIoThreadState )
                    Log( eLOG_ENGINE_FILE_IO_THREAD_STATUS,  " FileIo   | Thread not stopped (system cleanup failed )" );
                if( eMEDIA_THREAD_STATE_STOP != m_ePacketThreadState )
                    Log( eLOG_ENGINE_PACKET_IO_THREAD_STATUS, " Packet  | Thread not stopped (system cleanup failed )" );
                if( eMEDIA_THREAD_STATE_STOP != m_eEventThreadState )
                    Log( eLOG_ENGINE_PACKET_IO_THREAD_STATUS, " Event  | Thread not stopped (system cleanup failed )" );


			    break;
		    }
        }

        /* de-allocate memory for the array of MSO */
        if(m_achMediaStreamObj)
        {
            delete[] m_achMediaStreamObj;
            g_ulNbBytesAllocated -= (m_ulMaxNumMSO * m_ulMsoMemSize);
         }

        /* de-allocate memory for the array of active MSO */
        if(m_atActiveObj)
        {
            delete[] m_atActiveObj;
            g_ulNbBytesAllocated -= (m_ulMaxNumMSO * sizeof(tMEDIA_STREAMER_OBJ_CTX) );

        }

    	/* stop log mechanism */
	    m_LogFile.close();

        /* Free Mutex */
        if( m_hActiveMsoMutex ) 
		{
            MediaOsFreeLock(m_hActiveMsoMutex);
			m_hActiveMsoMutex = cMEDIA_OS_INVALID_LOCK;
		}

        ulRc = cOCTMEDIA_FSE_RC_OK;
	    /* Free the processing signals  */
        if(m_hFileIoProcessSignal) {
	        ulRc |= MediaOsFreeSyncSignal(m_hFileIoProcessSignal);
        }
        if(m_hPacketProcessSignal) {
	        ulRc |= MediaOsFreeSyncSignal(m_hPacketProcessSignal);
        }
        if(m_hStreamerProcessSignal) {
	        ulRc |= MediaOsFreeSyncSignal(m_hStreamerProcessSignal);
        }
        if(m_hCaptureProcessSignal) {
            ulRc |= MediaOsFreeSyncSignal(m_hCaptureProcessSignal);
        }
        if(m_hEventProcessSignal) {
            ulRc |= MediaOsFreeSyncSignal(m_hEventProcessSignal);
        }

        mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

        m_ulMagicNum = 0;

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_OUT_OF_MEMORY;
    }


}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CMediaStreamEngine
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamEngine::~CMediaStreamEngine()
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_UINT32 ulRc = cOCTMEDIA_FSE_RC_OK;
    /* Stop all Threads */
	int iWaitTime = 0;

    m_eFileIoThreadState   = eMEDIA_THREAD_STATE_STOP_REQUEST;
    m_ePacketThreadState   = eMEDIA_THREAD_STATE_STOP_REQUEST;
    m_eStreamerThreadState = eMEDIA_THREAD_STATE_STOP_REQUEST;
    m_eCaptureThreadState  = eMEDIA_THREAD_STATE_STOP_REQUEST;
    m_eEventThreadState    = eMEDIA_THREAD_STATE_STOP_REQUEST;

	/* signal the threads to check their state */
	MediaOsSetSyncSignal(m_hFileIoProcessSignal);
	MediaOsSetSyncSignal(m_hPacketProcessSignal);
	MediaOsSetSyncSignal(m_hStreamerProcessSignal);
    MediaOsSetSyncSignal(m_hCaptureProcessSignal);
    MediaOsSetSyncSignal(m_hEventProcessSignal);

    /* wait for all threads to stop */
    while(( eMEDIA_THREAD_STATE_STOP != m_eFileIoThreadState)  ||
          ( eMEDIA_THREAD_STATE_STOP != m_ePacketThreadState)  ||
          ( eMEDIA_THREAD_STATE_STOP != m_eStreamerThreadState)||
          ( eMEDIA_THREAD_STATE_STOP != m_eCaptureThreadState) ||
          ( eMEDIA_THREAD_STATE_STOP != m_eEventThreadState)   )
    {
        MediaOsSleepMs(100);
		iWaitTime += 100;

		/* signal the threads to check their state */
		if( eMEDIA_THREAD_STATE_STOP != m_eFileIoThreadState )
			MediaOsSetSyncSignal(m_hFileIoProcessSignal);
		if( eMEDIA_THREAD_STATE_STOP != m_ePacketThreadState )
			MediaOsSetSyncSignal(m_hPacketProcessSignal);
		if( eMEDIA_THREAD_STATE_STOP != m_eStreamerThreadState )
			MediaOsSetSyncSignal(m_hStreamerProcessSignal);
		if( eMEDIA_THREAD_STATE_STOP != m_eCaptureThreadState )
			MediaOsSetSyncSignal(m_hCaptureProcessSignal);
		if( eMEDIA_THREAD_STATE_STOP != m_eEventThreadState )
			MediaOsSetSyncSignal(m_hEventProcessSignal);

		if(iWaitTime > 10000)
		{
			mMEDIA_DEBUG_ASSERT(!"Much too long, the threads should have stopped!");

			//! todo\ this should be in the thread errors. 

            if( eMEDIA_THREAD_STATE_STOP != m_eStreamerThreadState )
                Log( eLOG_ENGINE_STREAMER_THREAD_STATUS, " Streamer | Thread not stopped" );
            if( eMEDIA_THREAD_STATE_STOP != m_eCaptureThreadState )
                Log( eLOG_ENGINE_CAPTURE_THREAD_STATUS,  " Capture  | Thread not stopped" );
            if( eMEDIA_THREAD_STATE_STOP != m_eFileIoThreadState )
                Log( eLOG_ENGINE_FILE_IO_THREAD_STATUS,  " FileIo   | Thread not stopped" );
            if( eMEDIA_THREAD_STATE_STOP != m_ePacketThreadState )
                Log( eLOG_ENGINE_PACKET_IO_THREAD_STATUS, " Packet  | Thread not stopped" );
            if( eMEDIA_THREAD_STATE_STOP != m_eEventThreadState )
                Log( eLOG_ENGINE_PACKET_IO_THREAD_STATUS, " Event  | Thread not stopped" );

			break;
		}
    }

    /*This is not a valid engine anymore*/
    m_ulMagicNum = 0;

    /* Free Mutex */
    ulRc |= MediaOsFreeLock(m_hActiveMsoMutex);

	/*Set Mso Mutex as Invalid lock */
	m_hActiveMsoMutex = cMEDIA_OS_INVALID_LOCK;

	/* Free the processing signals */
	ulRc |= MediaOsFreeSyncSignal(m_hFileIoProcessSignal);
	ulRc |= MediaOsFreeSyncSignal(m_hPacketProcessSignal);
	ulRc |= MediaOsFreeSyncSignal(m_hStreamerProcessSignal);
    ulRc |= MediaOsFreeSyncSignal(m_hCaptureProcessSignal);
    ulRc |= MediaOsFreeSyncSignal(m_hEventProcessSignal);

    mMEDIA_DEBUG_ASSERT( ulRc == cMEDIA_OS_RC_OK );

    if( ulRc == cMEDIA_OS_RC_OK )
    {
        m_hFileIoProcessSignal   = 0;
        m_hPacketProcessSignal   = 0;
        m_hStreamerProcessSignal = 0;
        m_hCaptureProcessSignal  = 0;
        m_hEventProcessSignal    = 0;
    }

    /* Close all active Player and Recorder */
    {
        CMediaStream   * poMediaStream;
        for(unsigned long ulMsoIdx = 0; ulMsoIdx < m_ulMaxNumMSO; ulMsoIdx++)
        {
            /* For all media stream object */
            if(m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive)
            {
                poMediaStream = m_atActiveObj[ulMsoIdx].poMediaObj;
                poMediaStream->~CMediaStream();         // explicit destructor call
            }

            MediaOsFreeLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
			m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock = cMEDIA_OS_INVALID_LOCK;
        }
    }

    /* de-allocate memory for the array of MSO */
    if(m_achMediaStreamObj)
    {
        delete[] m_achMediaStreamObj;
        g_ulNbBytesAllocated -= (m_ulMaxNumMSO * m_ulMsoMemSize);
    }

    /* de-allocate memory for the array of active MSO */
    if(m_atActiveObj)
    {
        delete[] m_atActiveObj;
        g_ulNbBytesAllocated -= (m_ulMaxNumMSO * sizeof(tMEDIA_STREAMER_OBJ_CTX) );
    }

	/* stop log mechanism */
	m_LogFile.close();
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetMsoHandle
*                   
*   Description:    Return the handle for mso idx .
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
//! Get MSO handle for a given idx
CMediaStream * CMediaStreamEngine::GetMsoHandle( tOCT_UINT32 f_ulMsoIdx  )
{
	if( m_ulMaxNumMSO > f_ulMsoIdx )
		return m_atActiveObj[f_ulMsoIdx].poMediaObj;

	return NULL;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsMsoHandleActiveInThisEngine
*                   
*   Description:    Verify that a given handle belong to an active mso .
*
*   Return:        true if the given handle belongs to this Engine
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamEngine::IsMsoHandleActiveInThisEngine( CMediaStream * f_poMediaObj )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_UINT32         ulRc = cOCTMEDIA_FSE_RC_OK;
    unsigned long       ulMsoIdx;

    for(ulMsoIdx = 0; ulMsoIdx < m_ulMaxNumMSO; ulMsoIdx++)
    {
        if( m_atActiveObj[ulMsoIdx].poMediaObj == f_poMediaObj)
        {
            /*The MSO is found */

            ulRc = MediaOsWaitLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock, cMEDIA_MSO_LOCK_TIMEOUT );
			if( ulRc != cOCTMEDIA_FSE_RC_OK )
			{
				mMEDIA_DEBUG_ASSERT( 0 );
				continue;
			}

            if( m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive )
            {
                 mMEDIA_DEBUG_ASSERT( 
                    mOCTMEDIA_IS_SET( m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask,
                                      cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK ) );

                /*Mark the capture thread as active for this MSO*/
                mOCTMEDIA_CLEAR_BIT( m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask,
                                     cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK );

                /*The lock will be release when the packet will be save in the MSO */
                MediaOsReleaseLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
                return true;
             }

             MediaOsReleaseLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
             break;
       }
    }
    return false;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OpenMediaStreamPlayer
*                   
*   Description:    Retrieve stats.
*
*   Return:         nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::GetEngineStats( tPOCTMEDIA_FSE_STATS_PARMS  f_pMediaFseStats )
{
    f_pMediaFseStats->dFileIoCpuUsage		= m_dFileIoCpuUsage;
    f_pMediaFseStats->dPacketizerCpuUsage	= m_dPacketizerCpuUsage;
    f_pMediaFseStats->dStreamerCpuUsage 	= m_dStreamerCpuUsage;
    f_pMediaFseStats->ulEventDropCnt 	    = m_ulEventDropCnt;
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetCaptureThreadAsInactive
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::SetCaptureThreadAsInactive( tOCT_INT32 f_lMsoIdx  )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    MediaOsWaitLock( m_atActiveObj[f_lMsoIdx].hMediaStreamerObjLock, cMEDIA_MSO_LOCK_TIMEOUT );

    mMEDIA_DEBUG_ASSERT( mOCTMEDIA_IS_CLEAR( m_atActiveObj[f_lMsoIdx].ulMediaStreamerObjThreadInactiveMask,
                                           cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK ) );


    mOCTMEDIA_SET_BIT( m_atActiveObj[f_lMsoIdx].ulMediaStreamerObjThreadInactiveMask,
                         cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK );

    MediaOsReleaseLock( m_atActiveObj[f_lMsoIdx].hMediaStreamerObjLock );
}

/*-------------------------------------------------------------------------------------
    PLAYER
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OpenMediaStreamPlayer
*                   
*   Description:    Open a CMediaFilePlayer object.
*
*   Return:         CMediaStreamPlayer object ptr
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamPlayer* CMediaStreamEngine::OpenMediaStreamPlayer(tOCTMEDIA_FSE_PLAYER * fi_ptPlayerCfg)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

	CMediaStreamPlayer * poMediaStreamPlayer = NULL;
    unsigned long        ulMsoIdx;

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	

    /* search for a free object */
    for(ulMsoIdx = 0; ulMsoIdx < m_ulMaxNumMSO; ulMsoIdx++)
    {
        if( !m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive )
        {
            memset(m_atActiveObj[ulMsoIdx].poMediaObj, 0x0, m_ulMsoMemSize);
            poMediaStreamPlayer = new(m_atActiveObj[ulMsoIdx].poMediaObj) CMediaStreamPlayer();
            g_ulNbOpenPlayer++;
            break;
        }
    }

    if(!poMediaStreamPlayer)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);
		m_hActiveMsoMutex = cMEDIA_OS_INVALID_LOCK;
        
		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_MAX_ACTIVE_STREAMER;
    }

    /* Initialize the Player object */
    {
        poMediaStreamPlayer->SetPlayerConfig(fi_ptPlayerCfg);
        poMediaStreamPlayer->SetMediaStreamType(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER);
        poMediaStreamPlayer->ResetPlaylistFileIdx();

		/* Set Log service */
		poMediaStreamPlayer->SetLogOutput(&m_LogOutput);

		poMediaStreamPlayer->InitAllRemoteWithLogService();
		poMediaStreamPlayer->InitAllBufferWithLogService();

        /* Set retrieving informations */
        poMediaStreamPlayer->SetMsoMediaInstanceOwner(reinterpret_cast<tOCTMEDIA_FSE_HANDLE>(this));
        poMediaStreamPlayer->SetMsoArrayIdx(ulMsoIdx);

        /* Queue the requested action */
        poMediaStreamPlayer->QueueReqActionPush(eMSO_ACTION_BUFFERING);
        poMediaStreamPlayer->m_eLastRequestAction = eMSO_ACTION_BUFFERING;

    }

	/* Log message */
	poMediaStreamPlayer->GetLog(eLOG_MSO_API_CMD_OPEN)
		<< "MSO type: Player | Index: " << poMediaStreamPlayer->GetMsoArrayIdx()
		<< " | Open cmd ---> Loop in file: " << ((poMediaStreamPlayer->GetLoopFile()) ? "TRUE" : "FALSE") << endl;
	poMediaStreamPlayer->ReleaseLog(eLOG_MSO_API_CMD_OPEN);

    mMEDIA_DEBUG_ASSERT( m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask == cOCTMEDIA_MSO_ALL_THREAD_INACTIVE );
   
    /* Activate the Player object */
    /* For a given MSO, capture thread is only active when receiving a packet for this MSO */
    MediaOsWaitLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock , cMEDIA_MSO_LOCK_TIMEOUT );
	    
	m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask    = cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK;
    m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive               = cOCT_TRUE;
    
	MediaOsReleaseLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
	
    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	/* Signal the packet */
	Log(eLOG_ENGINE_PACKET_IO_THREAD_SIGNAL, " FSE | Open cmd |  Signal PacketThread");
	MediaOsSetSyncSignal(m_hPacketProcessSignal);

    return poMediaStreamPlayer;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CloseMediaStreamPlayer
*                   
*   Description:    Close a CMediaFilePlayer object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::CloseMediaStreamPlayer(CMediaStreamPlayer * fi_poMediaStreamPlayer)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamPlayer->GetMsoArrayIdx();
	tOCT_UINT32	ulRc;

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	
    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    if((eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamPlayer->GetMainProcessState()) ||
       (cOCT_FALSE == fi_poMediaStreamPlayer->QueueReqActionIsEmpty()))
    {
        /* All threads must be active at this point */
        mMEDIA_DEBUG_ASSERT( 
              mOCTMEDIA_IS_CLEAR( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask, 
                                cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK |
                                cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK | 
                                cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK ) );

        tOCT_UINT32 ulTotalSleepTimeMs = 0;

        if(!fi_poMediaStreamPlayer->QueueReqActionIsEmpty())
        {
            if(eMSO_ACTION_STOP != fi_poMediaStreamPlayer->m_eLastRequestAction)
            {
                fi_poMediaStreamPlayer->QueueReqActionPush(eMSO_ACTION_STOP);
            }
        }
        else if(eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamPlayer->GetMainProcessState())
        {
            fi_poMediaStreamPlayer->QueueReqActionPush(eMSO_ACTION_STOP);
        }

        /* Wait for the MSO to stop */
        while(  (eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamPlayer->GetMainProcessState())   || 
                (eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamPlayer->GetFileIoProcessState()) ||
                (!fi_poMediaStreamPlayer->QueueReqActionIsEmpty())                   )
        {
		    ulRc =  MediaOsSetSyncSignal(m_hFileIoProcessSignal);
		    ulRc |= MediaOsSetSyncSignal(m_hPacketProcessSignal);
		    ulRc |= MediaOsSetSyncSignal(m_hStreamerProcessSignal);

			mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
            ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

            if( cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs )
            {
				fi_poMediaStreamPlayer->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
					<< "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
					<< " | Error stopping MSO (At close cmd) " << endl
					<< "MainProcessState = "  
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamPlayer->GetMainProcessState()) << endl
					<< "FileIoProcessState = "
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamPlayer->GetFileIoProcessState()) << endl
					<< "StreamerProcessState = "
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamPlayer->GetStreamerProcessState()) << endl;
				fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

				MediaOsReleaseLock(m_hActiveMsoMutex);

				throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
            }
        }
    }

	/* Set the MSO to Not Active */
    {
        tOCT_UINT32 ulNbTry = 0;

		m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive = cOCT_FALSE;


		ulRc =  MediaOsSetSyncSignal(m_hFileIoProcessSignal);
		ulRc |= MediaOsSetSyncSignal(m_hPacketProcessSignal);
		ulRc |= MediaOsSetSyncSignal(m_hStreamerProcessSignal);

		mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

        while( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask != cOCTMEDIA_MSO_ALL_THREAD_INACTIVE && 
			   ulNbTry < cMEDIA_STREAM_ENGINE_STOP_NB_TRY)
        {
			/* make sure that all threads are not using the MSO */
            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);

			/* Signal thread if necessary */
			if ( (m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask & cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK) == 0)
            {
				 ulRc |= MediaOsSetSyncSignal(m_hFileIoProcessSignal);
            }

			/* Signal thread if necessary */
			if ( (m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask & cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK) == 0)
			{
				 ulRc |= MediaOsSetSyncSignal(m_hPacketProcessSignal);
            }

			/* Signal thread if necessary */
			if ( (m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask & cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK) == 0)
	        {
				 ulRc |= MediaOsSetSyncSignal(m_hStreamerProcessSignal);
			}

			mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );
 
            /* Packets received should be save now */
            mMEDIA_DEBUG_ASSERT( 
                mOCTMEDIA_IS_SET( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask, 
                                  cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK ) );

            ulNbTry++;          
        }
          
        /* Verify for timout */
		if(ulNbTry >= cMEDIA_STREAM_ENGINE_STOP_NB_TRY)
        {
			fi_poMediaStreamPlayer->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
			    << "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
			    << " | Error closing MSO | ThreadInactiveMask = 0x"  << hex << m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask << endl;
			fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

			fi_poMediaStreamPlayer->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
				<< "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
				<< " | Error closing MSO" << endl
				<< "MainProcessState = "  
				<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamPlayer->GetMainProcessState()) << endl
				<< "FileIoProcessState = "
				<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamPlayer->GetFileIoProcessState()) << endl
				<< "StreamerProcessState = "
				<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamPlayer->GetStreamerProcessState()) << endl;
			fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

			MediaOsReleaseLock(m_hActiveMsoMutex);

			throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_CLOSE_TIMEOUT_ERROR;
		}
    
    
	    /* Log message */
	    fi_poMediaStreamPlayer->GetLog(eLOG_MSO_API_CMD_CLOSE)
		    << "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
		    << " | Close cmd" << endl;
	    fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_API_CMD_CLOSE);

        mMEDIA_DEBUG_ASSERT( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask == cOCTMEDIA_MSO_ALL_THREAD_INACTIVE );
        mMEDIA_DEBUG_ASSERT( m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive == FALSE );

    }

    /* Close the object */
    fi_poMediaStreamPlayer->~CMediaStreamPlayer();  // explicit destructor call

#ifdef OCTMEDIA_OPT_ASSERT
    memset( m_atActiveObj[lMsoIdx].poMediaObj, lMsoIdx+0xA, m_ulMsoMemSize );
#endif

    g_ulNbOpenPlayer--;

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ModifyMediaStreamPlayer
*                   
*   Description:    Modify a CMediaFilePlayer object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::ModifyMediaStreamPlayer(
    CMediaStreamPlayer                  * fi_poMediaStreamPlayer,
    tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD * fi_ptStreamModifyCmd)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamPlayer->GetMsoArrayIdx();
	tOCT_UINT32 ulRc;

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    ulRc = MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

	if(!(fi_poMediaStreamPlayer->AutoStopIsReached() && fi_poMediaStreamPlayer->QueueReqActionIsEmpty()))
	{
		if(eMSO_ACTION_STOP != fi_poMediaStreamPlayer->m_eLastRequestAction)
		{
			/* Release Mutex */
			MediaOsReleaseLock(m_hActiveMsoMutex);

			throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_MODIFY_CMD_ERROR;
		}

		/* Wait for the MSO to stop */
		{
			tOCT_UINT32 ulTotalSleepTimeMs = 0;

			while((eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamPlayer->GetMainProcessState()) && !fi_poMediaStreamPlayer->QueueReqActionIsEmpty())
			{
			    ulRc =  MediaOsSetSyncSignal(m_hFileIoProcessSignal);
			    ulRc |= MediaOsSetSyncSignal(m_hPacketProcessSignal);
			    ulRc |= MediaOsSetSyncSignal(m_hStreamerProcessSignal);

				mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

				MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
				ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

				if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
				{
					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
				}
    		}
		}
	}

    /* Set Info */
    {
        /* Loop flag */
        /* Logging */
        /* Playlist */
        fi_poMediaStreamPlayer->SetPlayerConfig( &fi_ptStreamModifyCmd->PlayerConfig );


        fi_poMediaStreamPlayer->ResetPlaylistFileIdx();
    }

	/* Log message */
	fi_poMediaStreamPlayer->GetLog(eLOG_MSO_API_CMD_MODIFY)
		<< "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
		<< " | Modify cmd ---> Loop in file: " << ((fi_poMediaStreamPlayer->GetLoopFile()) ? "TRUE" : "FALSE") << endl;
	fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_API_CMD_MODIFY);

    /* Queue the requested action */
    fi_poMediaStreamPlayer->QueueReqActionPush(eMSO_ACTION_BUFFERING);
    fi_poMediaStreamPlayer->m_eLastRequestAction = eMSO_ACTION_BUFFERING;

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       InfoMediaStreamPlayer
*                   
*   Description:    Info on a CMediaFilePlayer object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::InfoMediaStreamPlayer(
    CMediaStreamPlayer                * fi_poMediaStreamPlayer,
    tOCTMEDIA_FSE_MSG_PLAYER_INFO_RSP * fo_ptStreamInfoRsp)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamPlayer->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
	MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

	/* Log message */
	fi_poMediaStreamPlayer->GetLog(eLOG_MSO_API_CMD_INFO)
		<< "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
		<< " | Info cmd" << endl;
	fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_API_CMD_INFO);

    /* Get Info */
    fi_poMediaStreamPlayer->GetPlayerConfig( &fo_ptStreamInfoRsp->PlayerConfig );

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ReqActionStreamPlayer
*                   
*   Description:    Request an action on a CMediaFilePlayer object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::ReqActionStreamPlayer(
    CMediaStreamPlayer * fi_poMediaStreamPlayer,
    eMSO_ACTIONS         fi_eRequestedAction)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamPlayer->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Process Requested Action */
    {
        eMSO_ACTIONS eLastReqAction = fi_poMediaStreamPlayer->m_eLastRequestAction;
		string       szReqAction;

        switch(fi_eRequestedAction)
        {
        case eMSO_ACTION_PLAY:
			{
				szReqAction = "Play";

				if(!(fi_poMediaStreamPlayer->AutoStopIsReached() && fi_poMediaStreamPlayer->QueueReqActionIsEmpty()) &&
				   (eMSO_ACTION_PLAY == eLastReqAction))
				{
					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_ALREADY_STARTED;
				}
			}
            break;

        case eMSO_ACTION_STOP:
			{
				szReqAction = "Stop";

				if((fi_poMediaStreamPlayer->AutoStopIsReached() && fi_poMediaStreamPlayer->QueueReqActionIsEmpty()) ||
				   (eMSO_ACTION_STOP == eLastReqAction))
				{
					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_ALREADY_STOPPED;
				}
			}
            break;

        case eMSO_ACTION_PAUSE:
			{
				szReqAction = "Pause";

				if((fi_poMediaStreamPlayer->AutoStopIsReached() && fi_poMediaStreamPlayer->QueueReqActionIsEmpty()) ||
				   (eMSO_ACTION_STOP == eLastReqAction))
				{
					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_ALREADY_STOPPED;
				}
				else if(!(fi_poMediaStreamPlayer->AutoStopIsReached() && fi_poMediaStreamPlayer->QueueReqActionIsEmpty()) &&
					    (eMSO_ACTION_PAUSE == eLastReqAction))
				{
					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_ALREADY_PAUSED;
				}
			}
            break;

        default:
			{
				/* Release Mutex */
				MediaOsReleaseLock(m_hActiveMsoMutex);

				throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_INVALID_CMD;
			}
            break;
        }

        /* Wait for space in the request action Queue */
        {
            tOCT_UINT32 ulTotalSleepTimeMs = 0;

            while(fi_poMediaStreamPlayer->QueueReqActionIsFull())
            {
                MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
                ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

                if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
                {
                    /* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_CMD_TIMEOUT_ERROR;
                }
            }
        }

        /* Queue the requested action */
        fi_poMediaStreamPlayer->QueueReqActionPush(fi_eRequestedAction);
        fi_poMediaStreamPlayer->m_eLastRequestAction = fi_eRequestedAction;

		/* Log message */
		fi_poMediaStreamPlayer->GetLog(eLOG_MSO_API_CMD_ACTION)
			<< "MSO type: Player | Index: " << fi_poMediaStreamPlayer->GetMsoArrayIdx()
			<< " | " << szReqAction << " cmd" << endl;
		fi_poMediaStreamPlayer->ReleaseLog(eLOG_MSO_API_CMD_ACTION);
    }

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	/* Signal the packet */
	Log(eLOG_ENGINE_PACKET_IO_THREAD_SIGNAL, " FSE | Action cmd |  Signal PacketThread");
	MediaOsSetSyncSignal(m_hPacketProcessSignal);
}


/*-------------------------------------------------------------------------------------
    RECORDER
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OpenMediaStreamRecorder
*                   
*   Description:    Open a CMediaFileRecorder object.
*
*   Return:         CMediaStreamRecorder object ptr
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMediaStreamRecorder* CMediaStreamEngine::OpenMediaStreamRecorder(tOCTMEDIA_FSE_RECORDER * fi_ptRecorderCfg)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    CMediaStreamRecorder * poMediaStreamRecorder = NULL;
    unsigned long          ulMsoIdx;

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	
    /* Verify that the file is not already used in the engine */
	if( IsOutputFileAlreadyUsedInThisEngine( &fi_ptRecorderCfg->RecordFile.MediaFile ) == TRUE )
	{
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_FILE_ALREADY_USED;
	}
  
    /* search for a free Recorder object */
    for(ulMsoIdx = 0; ulMsoIdx < m_ulMaxNumMSO; ulMsoIdx++)
    {
        if( !m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive )
        {
            mMEDIA_DEBUG_ASSERT( m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask == cOCTMEDIA_MSO_ALL_THREAD_INACTIVE );
            memset(m_atActiveObj[ulMsoIdx].poMediaObj, 0x0, m_ulMsoMemSize);
            poMediaStreamRecorder = new(m_atActiveObj[ulMsoIdx].poMediaObj) CMediaStreamRecorder();
            g_ulNbOpenRecorder++;
            break;
        }
    }



    if(!poMediaStreamRecorder)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_MAX_ACTIVE_STREAMER;
    }

    /* Initialize the Recorder object */
    {
        poMediaStreamRecorder->SetMediaStreamType(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER);
        poMediaStreamRecorder->SetMediaFile(&fi_ptRecorderCfg->RecordFile);

		/* Set Log service */
		poMediaStreamRecorder->SetLogOutput(&m_LogOutput);
		poMediaStreamRecorder->SetLogMask(fi_ptRecorderCfg->ulLogMask);
		poMediaStreamRecorder->InitAllRemoteWithLogService();

        /* Set retrieving informations */
        poMediaStreamRecorder->SetMsoMediaInstanceOwner(reinterpret_cast<tOCTMEDIA_FSE_HANDLE>(this));
        poMediaStreamRecorder->SetMsoArrayIdx(ulMsoIdx);

         /* Queue the requested action */
        poMediaStreamRecorder->QueueReqActionPush(eMSO_ACTION_RECORD_INIT);
        poMediaStreamRecorder->m_eLastRequestAction = eMSO_ACTION_RECORD_INIT;
    }

	/* Log message */
	poMediaStreamRecorder->GetLog(eLOG_MSO_API_CMD_OPEN)
		<< "MSO type: Recorder | Index: " << poMediaStreamRecorder->GetMsoArrayIdx()
		<< " | Open cmd" << endl;
	poMediaStreamRecorder->ReleaseLog(eLOG_MSO_API_CMD_OPEN);
    
    mMEDIA_DEBUG_ASSERT( m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask == cOCTMEDIA_MSO_ALL_THREAD_INACTIVE );

    /* For a given MSO, capture thread is only active when receiving a packet for this MSO */
    /* Activate the Recorder object */
    MediaOsWaitLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock , cMEDIA_MSO_LOCK_TIMEOUT );  

	m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask    = cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK;
	m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive              = cOCT_TRUE;
    
	MediaOsReleaseLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
	
    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

    MediaOsSetSyncSignal(m_hPacketProcessSignal);
    MediaOsSetSyncSignal(m_hFileIoProcessSignal);

    return poMediaStreamRecorder;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CloseMediaStreamRecorder
*                   
*   Description:    Close a CMediaFileRecorder object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::CloseMediaStreamRecorder(CMediaStreamRecorder * fi_poMediaStreamRecorder)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamRecorder->GetMsoArrayIdx();
	tOCT_UINT32	ulRc;

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    ulRc = MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* MSO not ready to be closed ? */
    if((eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamRecorder->GetMainProcessState()) ||
       (!fi_poMediaStreamRecorder->QueueReqActionIsEmpty()))
    {
        /* All threads must be active at this point */
        mMEDIA_DEBUG_ASSERT( 
              mOCTMEDIA_IS_CLEAR( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask, 
                                cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK |
                                cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK | 
                                cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK ) );

        tOCT_UINT32 ulTotalSleepTimeMs = 0;

        if(!fi_poMediaStreamRecorder->QueueReqActionIsEmpty())
        {
            if(eMSO_ACTION_STOP != fi_poMediaStreamRecorder->m_eLastRequestAction)
            {
                fi_poMediaStreamRecorder->QueueReqActionPush(eMSO_ACTION_STOP);
            }
        }
        else if(eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamRecorder->GetMainProcessState())
        {
            fi_poMediaStreamRecorder->QueueReqActionPush(eMSO_ACTION_STOP);
        }

        /* Wait for the MSO to stop */
        while((eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamRecorder->GetMainProcessState()) || (!fi_poMediaStreamRecorder->QueueReqActionIsEmpty()))
        {
		    ulRc = MediaOsSetSyncSignal(m_hPacketProcessSignal);
			ulRc |= MediaOsSetSyncSignal(m_hFileIoProcessSignal);

			mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
            ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

			/* Verify for stop timeout */
            if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
            {
				fi_poMediaStreamRecorder->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
					<< "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx()
					<< " | Error stopping MSO (At close cmd) " << endl
					<< "MainProcessState = "  
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamRecorder->GetMainProcessState()) << endl
					<< "FileIoProcessState = "
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamRecorder->GetFileIoProcessState()) << endl;

					
				fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

				MediaOsReleaseLock(m_hActiveMsoMutex);

				throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
            }
        }
    }

	/* Set the MSO to Not Active */
    {
        tOCT_UINT32 ulNbTry = 0;

		m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive = cOCT_FALSE;


		ulRc =  MediaOsSetSyncSignal(m_hFileIoProcessSignal);
		ulRc |= MediaOsSetSyncSignal(m_hPacketProcessSignal);
		ulRc |= MediaOsSetSyncSignal(m_hStreamerProcessSignal);

		mMEDIA_DEBUG_ASSERT( ulRc == cMEDIA_OS_RC_OK );

        while( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask != cOCTMEDIA_MSO_ALL_THREAD_INACTIVE && 
			   ulNbTry < cMEDIA_STREAM_ENGINE_STOP_NB_TRY)
        {
			/* make sure that all threads are not using the MSO */
            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);

			/* Signal thread if necessary */
			if ( (m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask & cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK) == 0)
            {
				 ulRc |= MediaOsSetSyncSignal(m_hFileIoProcessSignal);
            }

			/* Signal thread if necessary */
			if ( (m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask & cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK) == 0)
			{
				 ulRc |= MediaOsSetSyncSignal(m_hPacketProcessSignal);
            }

			/* Signal thread if necessary */
			if ( (m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask & cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK) == 0)
	        {
				 ulRc |= MediaOsSetSyncSignal(m_hStreamerProcessSignal);
			}

			mMEDIA_DEBUG_ASSERT( ulRc == cMEDIA_OS_RC_OK );

            /* Packets received should be save now */
            mMEDIA_DEBUG_ASSERT( 
                mOCTMEDIA_IS_SET( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask, 
                                  cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK ) );
            ulNbTry++;          
        }
          
		/* Verify acitve state timout */
		if(ulNbTry >= cMEDIA_STREAM_ENGINE_STOP_NB_TRY)
        {
			fi_poMediaStreamRecorder->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
			    << "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx()
			    << " | Error closing MSO | ThreadInactiveMask = 0x"  << hex << m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask << endl;
			fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

			MediaOsReleaseLock(m_hActiveMsoMutex);

			throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_CLOSE_TIMEOUT_ERROR;
		}
    
	    /* Log message */
	    fi_poMediaStreamRecorder->GetLog(eLOG_MSO_API_CMD_CLOSE)
		    << "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx()
		    << " | Close cmd" << endl;
	    fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_API_CMD_CLOSE);

        mMEDIA_DEBUG_ASSERT( m_atActiveObj[lMsoIdx].ulMediaStreamerObjThreadInactiveMask == cOCTMEDIA_MSO_ALL_THREAD_INACTIVE );
        mMEDIA_DEBUG_ASSERT( m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive == FALSE );
    }

    /* Close the object */
    fi_poMediaStreamRecorder->~CMediaStreamRecorder();  // explicit destructor call

#ifdef OCTMEDIA_OPT_ASSERT
    memset( m_atActiveObj[lMsoIdx].poMediaObj, lMsoIdx+0xA, m_ulMsoMemSize );
#endif

    g_ulNbOpenRecorder--;

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ModifyMediaStreamRecorder
*                   
*   Description:    Modify a CMediaFileRecoder object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::ModifyMediaStreamRecorder(
    CMediaStreamRecorder                  * fi_poMediaStreamRecorder,
    tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD * fi_ptStreamModifyCmd        ) 
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamRecorder->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* Verify that the file is not already used in the engine */
	if( IsOutputFileAlreadyUsedInThisEngine( &fi_ptStreamModifyCmd->RecorderConfig.RecordFile.MediaFile ) == TRUE )
	{
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);
        
		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_FILE_ALREADY_USED;
	}
  
    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }

    if( !fi_poMediaStreamRecorder->QueueReqActionIsEmpty() )
	{
		if(eMSO_ACTION_STOP != fi_poMediaStreamRecorder->m_eLastRequestAction)
		{
			/* Release Mutex */
			MediaOsReleaseLock(m_hActiveMsoMutex);

			throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_IS_NOT_STOPPED;
		}

		/* Wait for the MSO to stop */
		{
			tOCT_UINT32 ulTotalSleepTimeMs = 0;

			while((eMSO_PROCESS_STATE_IDLE != fi_poMediaStreamRecorder->GetMainProcessState()) && !fi_poMediaStreamRecorder->QueueReqActionIsEmpty())
			{
			    MediaOsSetSyncSignal(m_hPacketProcessSignal);
				
				MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
				ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

				if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
				{
					fi_poMediaStreamRecorder->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
						<< "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx()
						<< " | Error stopping MSO (At Modify cmd)" << endl
						<< "MainProcessState = "  
						<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamRecorder->GetMainProcessState()) << endl
						<< "FileIoProcessState = "
						<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStreamRecorder->GetFileIoProcessState()) << endl;
					fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
				}
			}
		}
	}

    /* Set Info */
    {
        /* Playlist */
        fi_poMediaStreamRecorder->SetMediaFile(&fi_ptStreamModifyCmd->RecorderConfig.RecordFile);
		/* Logging */
		fi_poMediaStreamRecorder->SetLogMask(fi_ptStreamModifyCmd->RecorderConfig.ulLogMask);
    }

	/* Log message */
	fi_poMediaStreamRecorder->GetLog(eLOG_MSO_API_CMD_MODIFY)
		<< "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx() << endl;
	fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_API_CMD_MODIFY);

    /* Queue the requested action */
    fi_poMediaStreamRecorder->QueueReqActionPush(eMSO_ACTION_RECORD_INIT);
    fi_poMediaStreamRecorder->m_eLastRequestAction = eMSO_ACTION_RECORD_INIT;

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       InfoMediaStreamRecorder
*                   
*   Description:    Info on a CMediaFileRecorder object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::InfoMediaStreamRecorder(
    CMediaStreamRecorder                * fi_poMediaStreamRecorder,
    tOCTMEDIA_FSE_MSG_RECORDER_INFO_RSP * fo_ptStreamInfoRsp)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamRecorder->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	
    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }

	/* Log message */
	fi_poMediaStreamRecorder->GetLog(eLOG_MSO_API_CMD_INFO)
		<< "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx()
		<< " | Info cmd" << endl;
	fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_API_CMD_INFO);

    /* Get Info */
    {
        /* Loop flag */
        fi_poMediaStreamRecorder->GetMediaFile( &fo_ptStreamInfoRsp->RecorderConfig.RecordFile );

		/* Logging */
		fo_ptStreamInfoRsp->RecorderConfig.ulLogMask = fi_poMediaStreamRecorder->GetLogMask();
    }

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ReqActionStreamRecorder
*                   
*   Description:    Request an action on a CMediaFilePlayer object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::ReqActionStreamRecorder(
    CMediaStreamRecorder *  fi_poMediaStreamRecorder,
    eMSO_ACTIONS            fi_eRequestedAction)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_INT32  lMsoIdx = fi_poMediaStreamRecorder->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!m_atActiveObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    /* Process Requested Action */
    {
		string       szReqAction;
        eMSO_ACTIONS eLastReqAction = fi_poMediaStreamRecorder->m_eLastRequestAction;

        switch(fi_eRequestedAction)
        {
        case eMSO_ACTION_RECORD_INIT:

				szReqAction = "RecInit";

            break;

        case eMSO_ACTION_RECORD:

				szReqAction = "Record";

               	if( fi_poMediaStreamRecorder->QueueReqActionIsEmpty() &&
				    eMSO_ACTION_RECORD == eLastReqAction )
				{
					/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_ALREADY_STARTED;
				}

            break;

        case eMSO_ACTION_STOP:

                szReqAction = "Stop";

                if( fi_poMediaStreamRecorder->QueueReqActionIsEmpty() &&
				    eMSO_ACTION_STOP == eLastReqAction )
				{
                   	/* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_RECORDER_ALREADY_STOPPED;
				

                }


            break;

        case eMSO_ACTION_PAUSE:
        default:
			{
				/* Release Mutex */
				MediaOsReleaseLock(m_hActiveMsoMutex);

				throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_INVALID_CMD;
			}
            break;
        }

        /* Wait for space in the request action Queue */
        {
            tOCT_UINT32 ulTotalSleepTimeMs = 0;

            while(fi_poMediaStreamRecorder->QueueReqActionIsFull())
            {
                MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
                ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

                if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
                {
                    /* Release Mutex */
					MediaOsReleaseLock(m_hActiveMsoMutex);

					throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_CMD_TIMEOUT_ERROR;
                }
            }
        }

        /* Queue the requested action */
        fi_poMediaStreamRecorder->QueueReqActionPush(fi_eRequestedAction);
        fi_poMediaStreamRecorder->m_eLastRequestAction = fi_eRequestedAction;

		/* Log message */
		fi_poMediaStreamRecorder->GetLog(eLOG_MSO_API_CMD_ACTION)
			<< "MSO type: Recorder | Index: " << fi_poMediaStreamRecorder->GetMsoArrayIdx()
			<< " | request " << szReqAction << " cmd" << endl;
		fi_poMediaStreamRecorder->ReleaseLog(eLOG_MSO_API_CMD_ACTION);
    }

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	/* Signal the packet */
	Log(eLOG_ENGINE_PACKET_IO_THREAD_SIGNAL, " FSE | Action cmd |  Signal PacketThread");
	MediaOsSetSyncSignal(m_hPacketProcessSignal);
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsOutputFileAlreadyUsedInThisEngine
*                   
*   Description:    Verify if the file is already used in the engine
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CMediaStreamEngine::IsOutputFileAlreadyUsedInThisEngine( tOCTMEDIA_FSE_FILE * f_poMediaFile )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    bool bAlreadyUsed = false;

    CMediaStreamRecorder		* pRecorder = NULL;
    tOCTMEDIA_FSE_RECORDFILE      RecordFile;

    for( tOCT_UINT32 ulMsoIdx = 0; ulMsoIdx < m_ulMaxNumMSO; ulMsoIdx++ )
    {
        if( m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive )
        {
            if( m_atActiveObj[ulMsoIdx].poMediaObj->GetMediaStreamType()!=cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER )
                continue;

            pRecorder = (CMediaStreamRecorder*) m_atActiveObj[ulMsoIdx].poMediaObj;
            pRecorder->GetMediaFile( &RecordFile );

            if( strcmp( (char*)RecordFile.MediaFile.szFileName, (char*)f_poMediaFile->szFileName ) == 0 )
            {
                bAlreadyUsed = true;
                break;
            }
        }
    }

    return bAlreadyUsed;
}



/*-------------------------------------------------------------------------------------
    CHILD REMOTE
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       AddRemote
*                   
*   Description:    Add a Remote child to a CMediaStream object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::AddRemote(
    CMediaStream            * fi_poMediaStream,
    tOCTMEDIA_FSE_REMOTE    * fi_ptRemote,
    tOCTMEDIA_FSE_REMOTE_ID * fo_ulRemoteId)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tMEDIA_STREAMER_OBJ_CTX * patActiveStreamObj = (cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == fi_poMediaStream->GetMediaStreamType()) ? m_atActiveObj : m_atActiveObj;
    tOCT_INT32                lMsoIdx            = fi_poMediaStream->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    mMEDIA_DEBUG_ASSERT(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID != lMsoIdx);
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
       throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

	if((eMSO_ACTION_STOP        != fi_poMediaStream->m_eLastRequestAction) &&
	   (eMSO_ACTION_BUFFERING   != fi_poMediaStream->m_eLastRequestAction) &&
       (eMSO_ACTION_RECORD_INIT != fi_poMediaStream->m_eLastRequestAction) )
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_NOT_STOPPED;
    }

    /* Wait for the MSO to stop */
    {
        tOCT_UINT32 ulTotalSleepTimeMs = 0;

        while((eMSO_PROCESS_STATE_IDLE != fi_poMediaStream->GetMainProcessState()) && !fi_poMediaStream->QueueReqActionIsEmpty())
        {
            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
            ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

            if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
            {
				fi_poMediaStream->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
					<< "MSO type: Gen | Index: " << fi_poMediaStream->GetMsoArrayIdx()
					<< " | Error MSO is not stopped (at AddRemote cmd) " << endl
					<< "MainProcessState = "  
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStream->GetMainProcessState()) << endl
					<< "FileIoProcessState = "
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStream->GetFileIoProcessState()) << endl;
				fi_poMediaStream->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

                /* Release Mutex */
				MediaOsReleaseLock(m_hActiveMsoMutex);

                throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
            }
        }
    }

    /* Add Remote */
    *fo_ulRemoteId = fi_poMediaStream->AddRemote(fi_ptRemote);

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	if(cOCTMEDIA_FSE_REMOTE_ID_INVALID == *fo_ulRemoteId)
	{
		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_MAX_ACTIVE_REMOTE;
	}
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       RemoveRemote
*                   
*   Description:    Remove a Remote child from a CMediaStream object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::RemoveRemote(
    CMediaStream            * fi_poMediaStream,
    tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tMEDIA_STREAMER_OBJ_CTX * patActiveStreamObj = (cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == fi_poMediaStream->GetMediaStreamType()) ? m_atActiveObj : m_atActiveObj;
    tOCT_INT32                lMsoIdx            = fi_poMediaStream->GetMsoArrayIdx();
	tOCTMEDIA_FSE_REMOTE_ID   ulRemoteId;

    /* sanity check (MSO index is valid?) */
    mMEDIA_DEBUG_ASSERT(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID != lMsoIdx);
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

	if((eMSO_ACTION_STOP      != fi_poMediaStream->m_eLastRequestAction) &&
	   (eMSO_ACTION_BUFFERING != fi_poMediaStream->m_eLastRequestAction))
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_NOT_STOPPED;
    }

    /* Wait for the MSO to stop */
    {
        tOCT_UINT32 ulTotalSleepTimeMs = 0;

        while((eMSO_PROCESS_STATE_IDLE != fi_poMediaStream->GetMainProcessState()) && !fi_poMediaStream->QueueReqActionIsEmpty())
        {
            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
            ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

            if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
            {
				fi_poMediaStream->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
					<< "MSO type: Gen | Index: " << fi_poMediaStream->GetMsoArrayIdx()
					<< " | Error MSO is not stopped (at RemoveRemote cmd) " << endl
					<< "MainProcessState = "  
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStream->GetMainProcessState()) << endl
					<< "FileIoProcessState = "
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStream->GetFileIoProcessState()) << endl;
				fi_poMediaStream->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

                /* Release Mutex */
				MediaOsReleaseLock(m_hActiveMsoMutex);

                throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
            }
        }
    }

    /* Remove Remote */
	ulRemoteId = fi_poMediaStream->RemoveRemote(fi_ulRemoteId);

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	if(fi_ulRemoteId != ulRemoteId)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_REMOTE_ID_INVALID;
    }
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ModifyRemote
*                   
*   Description:    Modify a Remote child from a CMediaStream object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::ModifyRemote(
    CMediaStream            * fi_poMediaStream,
    tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
    tOCTMEDIA_FSE_REMOTE    * fi_ptRemote)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tMEDIA_STREAMER_OBJ_CTX * patActiveStreamObj = (cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == fi_poMediaStream->GetMediaStreamType()) ? m_atActiveObj : m_atActiveObj;
    tOCT_INT32                lMsoIdx            = fi_poMediaStream->GetMsoArrayIdx();
	tOCTMEDIA_FSE_REMOTE_ID   ulRemoteId;

    /* sanity check (MSO index is valid?) */
    mMEDIA_DEBUG_ASSERT(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID != lMsoIdx);
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	
    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

	if((eMSO_ACTION_STOP      != fi_poMediaStream->m_eLastRequestAction) &&
	   (eMSO_ACTION_BUFFERING != fi_poMediaStream->m_eLastRequestAction))
    {
		/* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_NOT_STOPPED;
    }

    /* Wait for the MSO to stop */
    {
        tOCT_UINT32 ulTotalSleepTimeMs = 0;

        while((eMSO_PROCESS_STATE_IDLE != fi_poMediaStream->GetMainProcessState()) && !fi_poMediaStream->QueueReqActionIsEmpty())
        {
            MediaOsSleepMs(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS);
            ulTotalSleepTimeMs += cMEDIA_STREAM_ENGINE_WAIT_TIME_MS;

            if(cMEDIA_STREAM_ENGINE_TIME_OUT_MS <= ulTotalSleepTimeMs)
            {
				fi_poMediaStream->GetLog(eLOG_MSO_ERROR_TIMEOUT_ERROR)
					<< "MSO type: Gen | Index: " << fi_poMediaStream->GetMsoArrayIdx()
					<< " | Error MSO is not stopped (at ModifyRemote cmd)" << endl
					<< "MainProcessState = "  
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStream->GetMainProcessState()) << endl
					<< "FileIoProcessState = "
					<< mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(fi_poMediaStream->GetFileIoProcessState()) << endl;
				fi_poMediaStream->ReleaseLog(eLOG_MSO_ERROR_TIMEOUT_ERROR);

                /* Release Mutex */
				MediaOsReleaseLock(m_hActiveMsoMutex);

                throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STOP_TIMEOUT_ERROR;
            }
        }
    }

    /* Modify Remote */
	ulRemoteId = fi_poMediaStream->ModifyRemote(fi_ulRemoteId, fi_ptRemote);

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	if(fi_ulRemoteId != ulRemoteId)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_REMOTE_ID_INVALID;
    }
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       InfoRemote
*                   
*   Description:    Info on a Remote child from a CMediaStream object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::InfoRemote(
    CMediaStream            * fi_poMediaStream,
    tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
    tOCTMEDIA_FSE_REMOTE    * fo_ptRemote)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tMEDIA_STREAMER_OBJ_CTX * patActiveStreamObj = (cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == fi_poMediaStream->GetMediaStreamType()) ? m_atActiveObj : m_atActiveObj;
    tOCT_INT32                lMsoIdx            = fi_poMediaStream->GetMsoArrayIdx();
	tOCTMEDIA_FSE_REMOTE_ID   ulRemoteId;

    /* sanity check (MSO index is valid?) */
    mMEDIA_DEBUG_ASSERT(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID != lMsoIdx);
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);
	
    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Remote Info */
	ulRemoteId = fi_poMediaStream->InfoRemote(fi_ulRemoteId, fo_ptRemote);

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

	if(fi_ulRemoteId != ulRemoteId)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_REMOTE_ID_INVALID;
    }
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       UpdateDecoderInfo
*                   
*   Description:    Info on a Remote child from a CMediaStream object.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::RefreshRemoteFlowControl(
    CMediaStreamPlayer											* fi_poMediaStreamPlayer,
    tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD	* fi_ptStreamFrameDecodedEvtCmd )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tMEDIA_STREAMER_OBJ_CTX * patActiveStreamObj = (cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == fi_poMediaStreamPlayer->GetMediaStreamType()) ? m_atActiveObj : m_atActiveObj;
    tOCT_INT32                lMsoIdx            = fi_poMediaStreamPlayer->GetMsoArrayIdx();

    /* sanity check (MSO index is valid?) */
    mMEDIA_DEBUG_ASSERT(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID != lMsoIdx);
    if(cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID == lMsoIdx)
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Acquire Mutex */
    MediaOsWaitLock(m_hActiveMsoMutex, cMEDIA_OS_WAIT_FOREVER);

    /* sanity check (MSO is active?) */
    mMEDIA_DEBUG_ASSERT(TRUE == patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive);
    if(!patActiveStreamObj[lMsoIdx].bMediaStreamerObjIsActive)
    {
        /* Release Mutex */
		MediaOsReleaseLock(m_hActiveMsoMutex);

		throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    /* Give the frame decoded information */
	fi_poMediaStreamPlayer->UpdateFrameDecodedEvt(	fi_ptStreamFrameDecodedEvtCmd->ulRemoteId, 
													fi_ptStreamFrameDecodedEvtCmd->ulDecodedRtpTimestamp );

    /* Release Mutex */
    MediaOsReleaseLock(m_hActiveMsoMutex);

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
tOCT_UINT32 CMediaStreamEngine::ProcessFileIO( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_UINT32 ulRc = cOCTMEDIA_FSE_RC_OK;
    tOCT_UINT32          i                   = 0;
    tOCT_UINT32          ulMaxNbOfMso        = GetMaxNumMSO();
	bool                 bMsoInTransitState  = false;


	do
	{
        
		/* Loop for each Media Streamer Object (MSO) */
        CMediaStream * poMediaObj = NULL;

		bMsoInTransitState  = false;



		for( i=0; i < ulMaxNbOfMso; i++ )
		{
			if(m_eFileIoThreadState != eMEDIA_THREAD_STATE_RUN)
				break;

            ulRc = MediaOsWaitLock( m_atActiveObj[i].hMediaStreamerObjLock , cMEDIA_MSO_LOCK_TIMEOUT );
			if( ulRc != cOCTMEDIA_FSE_RC_OK )
			{
				mMEDIA_DEBUG_ASSERT( 0 );
				continue;
			}
			
			if( m_atActiveObj[i].bMediaStreamerObjIsActive )
			{
                mMEDIA_DEBUG_ASSERT(     
                    mOCTMEDIA_IS_CLEAR( m_atActiveObj[i].ulMediaStreamerObjThreadInactiveMask, 
                                        cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK ) );

                MediaOsReleaseLock( m_atActiveObj[i].hMediaStreamerObjLock );

                poMediaObj = m_atActiveObj[i].poMediaObj;
				/* Process */
				poMediaObj->ProcessFileIO();

                bMsoInTransitState |= poMediaObj->IsFileIoInTransitionState();

			} else {

                mOCTMEDIA_SET_BIT(  m_atActiveObj[i].ulMediaStreamerObjThreadInactiveMask, 
                                    cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK );

                MediaOsReleaseLock( m_atActiveObj[i].hMediaStreamerObjLock );
            
            }
		}
	}
	while( bMsoInTransitState );

    return cOCTMEDIA_FSE_RC_OK;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessPacketIO
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/            
tOCT_UINT32 CMediaStreamEngine::ProcessPacketIO( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_UINT32 ulRc = cOCTMEDIA_FSE_RC_OK;
    tOCT_UINT32 ulNbActiveMso;
    tOCT_UINT32 ulMsoIdx            = 0;
    tOCT_UINT32 ulMaxNbOfMso        = GetMaxNumMSO();
    bool        bMsoNeedsProcessing = false;
	bool        bSignalFileIoThread = false;
	bool        bMsoInTransitState  = false;
	bool	    bCmdQueueNotEmpty   = false;
	bool	    bCurrentMsoNeedsToSignalFileIO;

	do  /* Loop while a MSO is in transition state*/
	{
		do  /* Loop while a MSO need processing or the cmd Queue is not empty */
		{
			/* Initialize the Packet IO process state */
			bMsoInTransitState  = false;
			bSignalFileIoThread = false;
			bCmdQueueNotEmpty   = false;
			bMsoNeedsProcessing = false;
			ulNbActiveMso       = 0;

			/* Loop for each Media Streamer Object (MSO) */
			CMediaStream * poMediaObj = NULL;

			for(ulMsoIdx = 0; ulMsoIdx < ulMaxNbOfMso; ulMsoIdx++)
    		{

				if(eMEDIA_THREAD_STATE_RUN != m_ePacketThreadState)
				{
					break;
				}

                ulRc = MediaOsWaitLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock, cMEDIA_MSO_LOCK_TIMEOUT );
				if( ulRc != cOCTMEDIA_FSE_RC_OK )
				{
					mMEDIA_DEBUG_ASSERT( 0 );
					continue;
				}

				if(m_atActiveObj[ulMsoIdx].bMediaStreamerObjIsActive)
				{
                    mMEDIA_DEBUG_ASSERT(     
                        mOCTMEDIA_IS_CLEAR(  m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask, 
                                            cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK ) );

                    ulRc = MediaOsReleaseLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
                    mMEDIA_DEBUG_ASSERT( ulRc == cOCTMEDIA_FSE_RC_OK );

					ulNbActiveMso++;
					poMediaObj = m_atActiveObj[ulMsoIdx].poMediaObj;
					
					/* Process */
					poMediaObj->ProcessPacketIO();

					/*  Verify that this MSO needs that the FileIo Thread be signaled */
					bCurrentMsoNeedsToSignalFileIO	= poMediaObj->IsFileIoSignalRequired();
					bSignalFileIoThread				|= bCurrentMsoNeedsToSignalFileIO;

					/* Verify if all our output tack buffers are full. 
					 * If so, we can sleep until the Streamer Thread signals the need for more data
					 * If this MSO needs to signal File IO, we consider that it doesn't to be processed.
					 */
					bMsoNeedsProcessing |= (poMediaObj->IsMsoNeedsProcessing() && !bCurrentMsoNeedsToSignalFileIO);
 			            
	   				/* If the MSO is in a transitory state, there is no need to sleep, 
					 * we should complete the transition to a stable state 
					 */
					bMsoInTransitState |=  poMediaObj->IsPacketIoInTransitionState();

					/* If the command queue IS NOT empty THEN we need to continue */
					bCmdQueueNotEmpty |= !poMediaObj->QueueReqActionIsEmpty();

				} 
				else 
				{

					mOCTMEDIA_SET_BIT(  m_atActiveObj[ulMsoIdx].ulMediaStreamerObjThreadInactiveMask, 
										cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK );
                    
                    MediaOsReleaseLock( m_atActiveObj[ulMsoIdx].hMediaStreamerObjLock );
				}
			}

			if(bSignalFileIoThread)
			{
				Log(eLOG_ENGINE_FILE_IO_THREAD_SIGNAL, " Packet   | Signal FileIoThread | (Nb active MSO %d), bMsoNeedsProcessing=%d, bMsoInTransitState=%d, bCmdQueueNotEmpty=%d ", 
														ulNbActiveMso,
														bMsoNeedsProcessing, 
														bMsoInTransitState, 
														bCmdQueueNotEmpty);
				
				m_ulFileIoProcessSignalTimeMs = MediaOsGetTimeMs();
				
				MediaOsSetSyncSignal(m_hFileIoProcessSignal);
			}

		} while(bMsoNeedsProcessing || bCmdQueueNotEmpty); /* Loop again if we need to process a MSO */


		/* If we are in transit state, let's wait 1 ms to give time to other thread to complete the transition */
		if (bMsoInTransitState)
		{
			MediaOsSleepMs(1);
		}

	} while(bMsoInTransitState);  /* Loop again if we need to complete a state transition */


    return cOCTMEDIA_FSE_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessStreamerIO
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/            
tOCT_UINT32 CMediaStreamEngine::ProcessStreamerIO( void )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

    tOCT_UINT32		     ulRc					      = cOCTVC1_RC_OK;
    tOCT_UINT32          i                            = 0;
    tOCT_UINT32          j                            = 0;
	tOCT_UINT32          ulCurrentTimeMs              = MediaOsGetTimeMs();  
    tOCT_UINT32          ulMaxNbOfMso                 = GetMaxNumMSO();
	tOCT_UINT32          ulNextSendSystemTimeMsForMso = 0;
	tOCT_UINT32          ulNextSendSystemTimeMs       = ulCurrentTimeMs + cMAX_STREAMER_THREAD_SLEEP_TIME_MS;
	tOCT_UINT32          ulMaxNextSendTimeMs          = ulCurrentTimeMs + cMAX_STREAMER_THREAD_SLEEP_TIME_MS;
	bool                 bInputBufferAlmostEmpty      = false;
	bool                 bSignalPacketThread          = false;
	tOCT_UINT32          ulMaxAllowedProc			  = cMSO_NORMAL_MAX_PROCESSING_TIME_MS;
    eMSO_PROCESS_STATE   ePacketProcessState; 


    for( i=0; i < ulMaxNbOfMso; i++ )
    {
		if(m_eStreamerThreadState != eMEDIA_THREAD_STATE_RUN)
			break;


        ulRc  = MediaOsWaitLock( m_atActiveObj[i].hMediaStreamerObjLock, cMEDIA_MSO_LOCK_TIMEOUT );
		if( ulRc != cOCTMEDIA_FSE_RC_OK )
		{
			mMEDIA_DEBUG_ASSERT( 0 );
			continue;
		}

        if( m_atActiveObj[i].bMediaStreamerObjIsActive )
        {
            mMEDIA_DEBUG_ASSERT(     
                mOCTMEDIA_IS_CLEAR( m_atActiveObj[i].ulMediaStreamerObjThreadInactiveMask, 
                                    cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK ) );

            MediaOsReleaseLock( m_atActiveObj[i].hMediaStreamerObjLock );

            CMediaStreamPlayer                 *    poMediaPlayerObj;
            tOCTMEDIA_FSE_STREAMER_TYPE_ENUM        ulStreamType;

            ulStreamType = m_atActiveObj[i].poMediaObj->GetMediaStreamType();
            if( ulStreamType != cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER )
            {
                continue;
            }

            poMediaPlayerObj = reinterpret_cast<CMediaStreamPlayer*>(m_atActiveObj[i].poMediaObj);

			/* Process */
			ulCurrentTimeMs              = MediaOsGetTimeMs();  
			
			if( ulCurrentTimeMs > ulMaxNextSendTimeMs )
				ulMaxAllowedProc = cMSO_PREEMPT_MAX_PROCESSING_TIME_MS;

			ulNextSendSystemTimeMsForMso = poMediaPlayerObj->ProcessStreamerIO( ulCurrentTimeMs, ulMaxAllowedProc  );

			ulNextSendSystemTimeMs = MIN(ulNextSendSystemTimeMsForMso, ulNextSendSystemTimeMs);

			/* Verify if a track buffer is almost empty */
			bInputBufferAlmostEmpty = poMediaPlayerObj->m_oVideoTrackBuffer.IsBufferLevelBelowMinLevel();
			for( j=0; j < cOCTMEDIA_FSE_AUDIO_MAX_TRACK; j++)
			{
				bInputBufferAlmostEmpty |= poMediaPlayerObj->m_aoAudioTrackBuffer[j].IsBufferLevelBelowMinLevel();
			}

			/* Get the states of the threads */
			ePacketProcessState     = poMediaPlayerObj->m_ePacketProcessState;

			/* Signal the Packet Thread if a track buffer is almost empty AND Packet is not Idle */
			bSignalPacketThread |= ( (ePacketProcessState != eMSO_PROCESS_STATE_IDLE) && bInputBufferAlmostEmpty );
            if( ePacketProcessState == eMSO_PROCESS_STATE_SEARCH_EOF )
            {
                if( poMediaPlayerObj->m_poVideoPacketizer )
                    bSignalPacketThread |= (poMediaPlayerObj->m_poVideoPacketizer->VerifyBufferingSpace() == cOCTMEDIA_FSE_RC_OK );

                poMediaPlayerObj->Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
		            "MSO type: Player | Index: %03d | Parse and Packetize | Video track buffer Level %d/%d",
                    poMediaPlayerObj->GetMsoArrayIdx(),
		            poMediaPlayerObj->m_oVideoTrackBuffer.GetLevelInBytes(),
		            poMediaPlayerObj->m_oVideoTrackBuffer.GetSizeInBytes() );
            }

        } else {

            mOCTMEDIA_SET_BIT(  m_atActiveObj[i].ulMediaStreamerObjThreadInactiveMask, 
                                cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK );

            MediaOsReleaseLock( m_atActiveObj[i].hMediaStreamerObjLock );

        }
    }

	if(bSignalPacketThread)
	{
		Log(eLOG_ENGINE_PACKET_IO_THREAD_SIGNAL, " Streamer |  Signal PacketThread");

		m_ulPacketProcessSignalTimeMs = MediaOsGetTimeMs();
		
		MediaOsSetSyncSignal(m_hPacketProcessSignal);
	}

    return ulNextSendSystemTimeMs;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessCapturePkt
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/            
tOCT_UINT32 CMediaStreamEngine::ProcessCapturePkt( tOCT_UINT32 f_ulMaximumEndTime )
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );

	tOCT_UINT32		ulRc					= cOCTVC1_RC_OK;
    tOCT_UINT32		ulNbPktSaved			= 0;
	bool bIsPacketIoSignalRequired 			= false;
    bool bInstancePacketSaved               = cOCT_TRUE;
  
    /*Receiver working buffer */
	tOCT_UINT8		abyPktPayload[1500];
    tOCTVOCNET_PKT_DATA_D_HEADER		*	pVocnetPktDataDHeader;

    tOCTVC1_PKT_API_INST_RECV_PARMS  tRecvParms;
	mOCTVC1_PKT_API_INST_RECV_PARMS_DEF( &tRecvParms );
    
    tRecvParms.PktRcvMask         = cOCTVC1_PKT_API_RCV_MASK_DATA;
	tRecvParms.pPayload           = abyPktPayload;
	tRecvParms.ulMaxPayloadLength = 1500;
    tRecvParms.ulTimeoutMs        = cMAX_CAPTURE_THREAD_SLEEP_TIME_MS - 1;

    CMediaStreamEngine   *        hFseInstance  = NULL;
    CMediaStreamRecorder * pMediaStreamRecorder = NULL;
	tOCT_UINT32                       ulEngineId;
	tOCT_UINT32                       ulMsoIndex;
    tOCT_UINT32                       ulPktPort;
    tOCT_UINT32                       ulFifoId;
	tOCT_BOOL32                       bDone     = cOCT_FALSE;

    while(!bDone)
    {
        if( m_eCaptureThreadState != eMEDIA_THREAD_STATE_RUN ) 
            break;

        if( bInstancePacketSaved == cOCT_FALSE )
        {
            bInstancePacketSaved = cOCT_TRUE;
            //! \todo Increment engine drop packet count
        }

        if( MediaOsGetTimeMs() > f_ulMaximumEndTime )
            break;

	    ulRc = OctVc1PktApiInstRecv( m_hPktApiInst, &tRecvParms );
	    if( ulRc == cOCTVC1_PKT_API_RC_TIMEOUT )
	    {
    	    break;
	    }
        
		if( ulRc )
        {
            Log(eLOG_MSO_ERROR_CAPTURE_ERROR, " Capture | OctVc1PktApiInstRecv error (Rc = 0x%08X)\n", ulRc );
            mMEDIA_DEBUG_ASSERT( 0 );
			continue;
        }

		if( tRecvParms.RcvPktType != cOCTVC1_PKT_API_PKT_TYPE_ENUM_DATA )
		{
            Log(eLOG_MSO_ERROR_CAPTURE_ERROR, " Capture | Wrong packet type received\n", ulRc );
            mMEDIA_DEBUG_ASSERT( 0 );
			continue;
		}

		if( tRecvParms.ulRcvPayloadLength < sizeof( tOCTVOCNET_PKT_DATA_D_HEADER ) )
		{
            Log(eLOG_MSO_ERROR_CAPTURE_ERROR, " Capture | Malformed packets received\n", ulRc );
            mMEDIA_DEBUG_ASSERT( 0 );
			continue;
		}

		pVocnetPktDataDHeader	= ( tOCTVOCNET_PKT_DATA_D_HEADER * ) &abyPktPayload[0];


        if( pVocnetPktDataDHeader->VocNetHeader.hLogicalObj.aulHandle[0] != mOCTVC1_SWAP32_IF_LE( cMEDIA_STREAM_ENGINE_MAGIC_HANDLE) )
            continue;

        ulEngineId           = mOCTVC1_SWAP32_IF_LE( pVocnetPktDataDHeader->VocNetHeader.hLogicalObj.aulHandle[1] );
        ulMsoIndex			 = mOCTVC1_SWAP32_IF_LE( pVocnetPktDataDHeader->VocNetHeader.hLogicalObj.aulHandle[2] );
        ulPktPort            = mOCTVC1_SWAP32_IF_LE( pVocnetPktDataDHeader->VocNetHeader.ulLogicalObjPktPort);
        ulFifoId             = mOCTVC1_SWAP32_IF_LE( pVocnetPktDataDHeader->VocNetHeader.ulDestFifoId       );
        
		bInstancePacketSaved = cOCT_FALSE;
		hFseInstance		 = this;
		pMediaStreamRecorder = ( CMediaStreamRecorder* )hFseInstance->GetMsoHandle( ulMsoIndex );
		
		/* Is the packet for the engine ?*/
        if( ulEngineId != hFseInstance->m_ulEngineSignature )
            continue;

        /* Is the Mso handle is Ok ? */
        if( hFseInstance->IsMsoHandleActiveInThisEngine( pMediaStreamRecorder ) != TRUE )
        {
            continue;
        }

        if( pMediaStreamRecorder->m_ulMagicNum         != cMEDIA_STREAM_OBJECT_MAGIC_NUMBER )
        {
            hFseInstance->SetCaptureThreadAsInactive( pMediaStreamRecorder->GetMsoArrayIdx() );
            continue;
        }
        
        /* Is the Mso a recorder object ? */
        if( pMediaStreamRecorder->GetMediaStreamType() != cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER )
        {
			pMediaStreamRecorder->IncrementUnusedRxPktDropCnt();
            hFseInstance->SetCaptureThreadAsInactive( pMediaStreamRecorder->GetMsoArrayIdx() );
            continue;
        }

        /* mso is not processing packets */
        if( pMediaStreamRecorder->GetMainProcessState() != eMSO_PROCESS_STATE_READ_WRITE )
        {
			pMediaStreamRecorder->IncrementUnusedRxPktDropCnt();
            hFseInstance->SetCaptureThreadAsInactive( pMediaStreamRecorder->GetMsoArrayIdx() );
            continue;
        }

        mMEDIA_DEBUG_ASSERT( ulFifoId >= cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO );
        mMEDIA_DEBUG_ASSERT( ulFifoId <= cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO );
        mMEDIA_DEBUG_ASSERT( ulPktPort == 0 );

		{
            bInstancePacketSaved = cOCT_TRUE;
            ulRc = pMediaStreamRecorder->SavePkt(  ( tOCT_UINT8* ) tRecvParms.pPayload, 
                                                    tRecvParms.ulRcvPayloadLength,  
                                                    ulFifoId, 
                                                    ulPktPort  );
            if( ulRc == cOCTMEDIA_FSE_RC_OK )
            {
                ulNbPktSaved++;
			}
			//! \todo This might not be a good solution: To be review algo when fifo are full

        } 

        /* The verify if track buffers are full */
        if( ulRc != cOCTMEDIA_FSE_RC_OK )
        {
			/* Update statistics */
			if( ulFifoId == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO )
				pMediaStreamRecorder->IncrementAudioRxFifoFullPktDropCnt();

			if( ulFifoId == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO )
				pMediaStreamRecorder->IncrementVideoRxFifoFullPktDropCnt();

            Log(eLOG_ENGINE_CAPTURE_THREAD_STATUS, " Capture | Packet drop | ENGINE: 0x%08X MSO Index: %03d", this, pMediaStreamRecorder->GetMsoArrayIdx() );
        }
	
        /* Signal packet thread only is packets have been received */        
		bIsPacketIoSignalRequired |= pMediaStreamRecorder->IsPacketIoSignalRequired();
 

        hFseInstance->SetCaptureThreadAsInactive( pMediaStreamRecorder->GetMsoArrayIdx() );
    } /* END while(1) */        

    if( bIsPacketIoSignalRequired )
	{
        Log(eLOG_ENGINE_PACKET_IO_THREAD_SIGNAL, " Capture |  Signal PacketThread");
        m_ulPacketProcessSignalTimeMs = MediaOsGetTimeMs();
        MediaOsSetSyncSignal(m_hPacketProcessSignal);
    }

     return ulNbPktSaved;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       PostEvent
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMediaStreamEngine::PostEvent( tOCTMEDIA_EVENT_HEADER * f_pHdrEvent )
{
    /* Save the event into buffer */
	mMEDIA_DEBUG( tOCT_UINT32 ulWriteSize; )

    if( m_EventBuffer.GetFreeSizeInBytes() < f_pHdrEvent->ulLength )
    {
        m_ulEventDropCnt++;
        return (tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK;
    }   

    mMEDIA_DEBUG( ulWriteSize = )m_EventBuffer.WriteAndCommit((tOCT_UINT8*)f_pHdrEvent, f_pHdrEvent->ulLength );
    mMEDIA_DEBUG_ASSERT( f_pHdrEvent->ulLength == ulWriteSize );

    return cOCTMEDIA_FSE_RC_OK;
    
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ProcessEvents
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/            
tOCT_UINT32 CMediaStreamEngine::ProcessEvents( void )
{
    tOCT_UINT32          ulNbEventsProcessed          = 0;
    
    tOCT_SEGMENT_DESCRIPTOR MemDescriptor;
    tOCTMEDIA_FSE_EVT       EventContainer;

    while( m_EventBuffer.GetLevelInBytes() != 0 )
    {
		if(m_eEventThreadState != eMEDIA_THREAD_STATE_RUN)
			break;


        /*Read the EVENT header*/    
        m_EventBuffer.GetDataSegmentDescriptor( &MemDescriptor, sizeof(tOCTMEDIA_EVENT_HEADER) );

        /*No event available*/
        if( MemDescriptor.ulSize == 0 )
            break;
   
        if(MemDescriptor.ulSize < sizeof(tOCTMEDIA_EVENT_HEADER))
        {
            /* Wrap around management */
            tOCT_UINT32 ulFirstChunk  = MemDescriptor.ulSize;
            tOCT_UINT32 ulSecondChunk = sizeof(tOCTMEDIA_EVENT_HEADER) - MemDescriptor.ulSize;

            mMEDIA_DEBUG_ASSERT( ulSecondChunk + ulFirstChunk == sizeof(tOCTMEDIA_EVENT_HEADER) );
            
            /* A complete header is contained into buffer. */
            memcpy((tOCT_UINT8 *)&EventContainer, 
                   MemDescriptor.pbyBuffer, 
                   ulFirstChunk);

            m_EventBuffer.UpdateReadPtr(ulFirstChunk);
            
            m_EventBuffer.GetDataSegmentDescriptor(&MemDescriptor, ulSecondChunk);        

            memcpy(((tOCT_UINT8 *)&EventContainer) + ulFirstChunk, 
                   MemDescriptor.pbyBuffer, 
                   ulSecondChunk);

            m_EventBuffer.UpdateReadPtr(ulSecondChunk);

        }
        else 
        {
            /* A complete header is contained contiguously into buffer. */
            memcpy( &EventContainer, MemDescriptor.pbyBuffer, sizeof(tOCTMEDIA_EVENT_HEADER) );
        
            m_EventBuffer.UpdateReadPtr(sizeof(tOCTMEDIA_EVENT_HEADER));
        }

        
        /*Read the rest of the EVENT*/  
        tOCT_UINT32 ulSizeEventPayload   = EventContainer.HeaderEvt.ulLength - sizeof(tOCTMEDIA_EVENT_HEADER);
        tOCT_UINT8 * pbyEventPayload = ((tOCT_UINT8*)&EventContainer) + sizeof(tOCTMEDIA_EVENT_HEADER);

        m_EventBuffer.GetDataSegmentDescriptor( &MemDescriptor, ulSizeEventPayload );
        
        mMEDIA_DEBUG_ASSERT( MemDescriptor.ulSize != 0 );

        if(MemDescriptor.ulSize < ulSizeEventPayload )
        {
            /* wrap around management */
            tOCT_UINT32 ulFirstChunk  = MemDescriptor.ulSize;
            tOCT_UINT32 ulSecondChunk = ulSizeEventPayload - MemDescriptor.ulSize;

            mMEDIA_DEBUG_ASSERT( ulSecondChunk + ulFirstChunk == ulSizeEventPayload );
            
            /* A complete header is contained into buffer. */
            memcpy(pbyEventPayload, 
                   MemDescriptor.pbyBuffer, 
                   ulFirstChunk);

            m_EventBuffer.UpdateReadPtr(ulFirstChunk);
            
            m_EventBuffer.GetDataSegmentDescriptor(&MemDescriptor, ulSecondChunk);        

            memcpy( pbyEventPayload + ulFirstChunk, 
                   MemDescriptor.pbyBuffer, 
                   ulSecondChunk);

            m_EventBuffer.UpdateReadPtr(ulSecondChunk);

        }
        else 
        {
            /* A complete header is contained contiguously into buffer. */
            memcpy( pbyEventPayload, MemDescriptor.pbyBuffer, ulSizeEventPayload );
        
            m_EventBuffer.UpdateReadPtr(ulSizeEventPayload);
        }

		/* Call the user function */          
        if( m_pfnOctMediaFseEvent )
            m_pfnOctMediaFseEvent( (tOCTMEDIA_FSE_HANDLE)this, m_pEngineUserContext, &EventContainer.HeaderEvt );
    }

    return ulNbEventsProcessed;
}


/*###########################################################################*\
                      THREAD METHODS
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       FileIoThread
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::FileIoThread( PVOID f_pArg )
{	
	tOCT_UINT32          uiWakeUpTimeMs = MediaOsGetTimeMs();
	tOCT_UINT32          uiEndTimeMs    = MediaOsGetTimeMs();
	tOCT_UINT32          uiTimeSleptMs;	
	CMediaStreamEngine * pEngine       = (CMediaStreamEngine*)f_pArg;

	pEngine->m_eFileIoThreadState = eMEDIA_THREAD_STATE_RUN;

    while(eMEDIA_THREAD_STATE_RUN == pEngine->m_eFileIoThreadState)
    {
		uiWakeUpTimeMs = MediaOsGetTimeMs();
		uiTimeSleptMs  = uiWakeUpTimeMs - uiEndTimeMs;

		pEngine->Log(eLOG_ENGINE_FILE_IO_THREAD_STATUS,
			" FileIo   | RUN,  slept for       %5dms, signaled %dms ago",
			uiWakeUpTimeMs - uiEndTimeMs,
			uiWakeUpTimeMs - pEngine->m_ulFileIoProcessSignalTimeMs);	

		/* Process */
		pEngine->ProcessFileIO();

		uiEndTimeMs = MediaOsGetTimeMs();

		{
			tOCT_UINT32	uiDutyTimeMs;
			double      dCpuUsage;

			uiDutyTimeMs	= uiEndTimeMs - uiWakeUpTimeMs;
			dCpuUsage		= uiDutyTimeMs ? (double)uiDutyTimeMs/(double)(uiTimeSleptMs+uiDutyTimeMs) : 0;

			pEngine->m_dFileIoCpuUsage =	( (31*pEngine->m_dFileIoCpuUsage)+dCpuUsage )/32;
		}

		pEngine->Log(eLOG_ENGINE_FILE_IO_THREAD_STATUS,
			" FileIo   | WAIT, processed for   %5dms, Cpu Usage: %2.2f %% ",
			uiEndTimeMs-uiWakeUpTimeMs, pEngine->m_dFileIoCpuUsage*100.0);

		/* Wait for the PacketThread to signal the need for data */
		MediaOsWaitSyncSignal(pEngine->m_hFileIoProcessSignal, cMEDIA_OS_WAIT_FOREVER);
    }

    pEngine->m_eFileIoThreadState = eMEDIA_THREAD_STATE_STOP;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       PacketThread
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::PacketThread( PVOID f_pArg )
{	
	tOCT_UINT32          uiWakeUpTimeMs = MediaOsGetTimeMs();
	tOCT_UINT32          uiEndTimeMs    = MediaOsGetTimeMs();
	tOCT_UINT32			 uiTimeSleptMs;
	CMediaStreamEngine * pEngine        = (CMediaStreamEngine *)f_pArg;

	pEngine->m_ePacketThreadState = eMEDIA_THREAD_STATE_RUN;

    while(eMEDIA_THREAD_STATE_RUN == pEngine->m_ePacketThreadState)
    {
		uiWakeUpTimeMs  = MediaOsGetTimeMs(); 
		uiTimeSleptMs	= uiWakeUpTimeMs - uiEndTimeMs;

		pEngine->Log(eLOG_ENGINE_PACKET_IO_THREAD_STATUS,
			" Packet   | RUN,  slept for       %5dms, signaled %dms ago",
			uiWakeUpTimeMs - uiEndTimeMs,
			uiWakeUpTimeMs - pEngine->m_ulPacketProcessSignalTimeMs);

		/* Process */
        pEngine->ProcessPacketIO();

		uiEndTimeMs = MediaOsGetTimeMs();

		{
			tOCT_UINT32	uiDutyTimeMs;
			double      dCpuUsage;

			uiDutyTimeMs	= uiEndTimeMs - uiWakeUpTimeMs;
			dCpuUsage		= uiDutyTimeMs ? (double)uiDutyTimeMs/(double)(uiTimeSleptMs+uiDutyTimeMs) : 0;

			pEngine->m_dPacketizerCpuUsage =	( (31*pEngine->m_dPacketizerCpuUsage)+dCpuUsage )/32;
		}

		pEngine->Log(eLOG_ENGINE_PACKET_IO_THREAD_STATUS,
			" Packet   | WAIT, processed for   %5dms, Cpu Usage: %2.2f %% ",
			uiEndTimeMs - uiWakeUpTimeMs, pEngine->m_dPacketizerCpuUsage * 100.0);

		/* Wait for the StreamerThread to signal the need for new packets */
		MediaOsWaitSyncSignal(pEngine->m_hPacketProcessSignal, cMEDIA_OS_WAIT_FOREVER);
    }

    pEngine->m_ePacketThreadState = eMEDIA_THREAD_STATE_STOP;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       StreamerThread
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::StreamerThread( PVOID f_pArg )
{
	tOCT_INT32   iSleepTimeBeforeNextPeriodMs	= 0;
	tOCT_INT32   iSleepTimeMs          	 		= 0;
	tOCT_INT32   uiTimeSleptMs         	 		= 0;
	tOCT_UINT32  ulNextSendSystemTimeMs 		= 0;
	tOCT_UINT32  uiWakeUpTimeMs         		= MediaOsGetTimeMs();
	tOCT_UINT32  uiEndTimeMs            		= MediaOsGetTimeMs();
	
    CMediaStreamEngine * pEngine        		= (CMediaStreamEngine*)f_pArg;
	pEngine->m_eStreamerThreadState     		= eMEDIA_THREAD_STATE_RUN;

    while(eMEDIA_THREAD_STATE_RUN == pEngine->m_eStreamerThreadState)
    {
		uiWakeUpTimeMs = MediaOsGetTimeMs();
		uiTimeSleptMs  = uiWakeUpTimeMs - uiEndTimeMs;

		pEngine->Log(eLOG_ENGINE_STREAMER_THREAD_STATUS,
			" Streamer   | RUN,  slept for       %5dms",
			uiWakeUpTimeMs - uiEndTimeMs);

		/* Process */
        ulNextSendSystemTimeMs = pEngine->ProcessStreamerIO();

		/* Verify how long to wait before next send */
		uiEndTimeMs  = MediaOsGetTimeMs();
		iSleepTimeMs = ulNextSendSystemTimeMs - uiEndTimeMs;

		/* Sleep period must be at least cMEDIA_STREAMER_THREAD_PROCESSING_PERIOD_MS */
		iSleepTimeBeforeNextPeriodMs = cMEDIA_STREAMER_THREAD_PROCESSING_PERIOD_MS - (uiEndTimeMs-uiWakeUpTimeMs);
		iSleepTimeMs = MAX(iSleepTimeMs,iSleepTimeBeforeNextPeriodMs);	

		/* Make sure it's not a negaitve sleep time. */
		iSleepTimeMs = MAX(iSleepTimeMs, 0);

		{
			tOCT_UINT32	uiDutyTimeMs;
			double      dCpuUsage;

			uiDutyTimeMs	= uiEndTimeMs - uiWakeUpTimeMs;
			dCpuUsage		= uiDutyTimeMs ? (double)uiDutyTimeMs/(double)(uiTimeSleptMs+uiDutyTimeMs) : 0;

			pEngine->m_dStreamerCpuUsage =	( (31*pEngine->m_dStreamerCpuUsage)+dCpuUsage )/32;
		}

		pEngine->Log(eLOG_ENGINE_STREAMER_THREAD_STATUS,
			" Streamer | WAIT, processed for %5dms, waiting for %dms, Cpu Usage: %2.2f %% ",
			uiEndTimeMs-uiWakeUpTimeMs,                         
			iSleepTimeMs, pEngine->m_dStreamerCpuUsage * 100.0);

		/* Wait for iSleepTimeMs or For a process signal */
		MediaOsWaitSyncSignal(pEngine->m_hStreamerProcessSignal, iSleepTimeMs);
    }

    pEngine->m_eStreamerThreadState = eMEDIA_THREAD_STATE_STOP;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CaptureThread
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::CaptureThread( PVOID f_pArg )
{
	tOCT_INT32   iSleepTimeMs           = 0;
	tOCT_UINT32  ulNextCaptureTimeMs 	= 0;
	tOCT_UINT32  uiWakeUpTimeMs         = MediaOsGetTimeMs();
	tOCT_UINT32  uiEndTimeMs            = MediaOsGetTimeMs();
    tOCT_UINT32  ulNbPkts;
    CMediaStreamEngine * pEngine        = (CMediaStreamEngine*)f_pArg;
	pEngine->m_eCaptureThreadState     = eMEDIA_THREAD_STATE_RUN;

    
    tOCTVC1_PKT_API_INST_STATS_PARMS PktApiStat;
    mOCTVC1_PKT_API_INST_STATS_PARMS_DEF( &PktApiStat );
    PktApiStat.fClear = cOCT_TRUE;    
    OctVc1PktApiInstStats( pEngine->GetPktApiInst(), &PktApiStat );

    while(eMEDIA_THREAD_STATE_RUN == pEngine->m_eCaptureThreadState)
    {
		uiWakeUpTimeMs = MediaOsGetTimeMs();

#ifdef cOCTMEDIA_VERIFY_DROP_PKT

        PktApiStat.fClear = cOCT_TRUE;    
        OctVc1PktApiInstStats( pEngine->GetPktApiInst(), &PktApiStat );        

        if( PktApiStat.ulTotalPktDropCnt )
        {
            pEngine->Log(   eLOG_ENGINE_CAPTURE_THREAD_STATUS,
                            " Capture | Pkt api TotalPktDropCnt= %d", PktApiStat.ulTotalPktDropCnt );
        }

        mMEDIA_DEBUG_ASSERT( PktApiStat.ulTotalPktDropDataCnt == 0 );

#endif
        
        /* Process */
        ulNextCaptureTimeMs     = uiWakeUpTimeMs + cMAX_CAPTURE_THREAD_SLEEP_TIME_MS;

        ulNbPkts = pEngine->ProcessCapturePkt( ulNextCaptureTimeMs );
        uiEndTimeMs             = MediaOsGetTimeMs();
        if( ulNbPkts )
            pEngine->Log(   eLOG_ENGINE_CAPTURE_THREAD_STATUS,
                            " Capture | Process %d Packets", 
                            ulNbPkts );

        /* Verify how long to wait before next send */
        
		iSleepTimeMs            = ulNextCaptureTimeMs - uiEndTimeMs;
		iSleepTimeMs            = MAX(iSleepTimeMs, 0);


		pEngine->Log(eLOG_ENGINE_CAPTURE_THREAD_STATUS,
			" Capture | WAIT, processed for %5dms, waiting for %dms",
			uiEndTimeMs - uiWakeUpTimeMs, 
			iSleepTimeMs);

		mMEDIA_DEBUG_ASSERT( iSleepTimeMs >= 0 );
		/* Wait for iSleepTimeMs or For a process signal */
		MediaOsWaitSyncSignal(pEngine->m_hCaptureProcessSignal, iSleepTimeMs);

		pEngine->Log(eLOG_ENGINE_CAPTURE_THREAD_STATUS,
			" Capture | WAKE-UP",
			uiEndTimeMs-uiWakeUpTimeMs,                         
			iSleepTimeMs);
    }

    pEngine->m_eCaptureThreadState = eMEDIA_THREAD_STATE_STOP;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       EventThread
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMediaStreamEngine::EventThread( PVOID f_pArg )
{

	tOCT_INT32   iSleepTimeMs           = 0;
	tOCT_UINT32  ulNextCaptureTimeMs 	= 0;
	tOCT_UINT32  uiWakeUpTimeMs         = MediaOsGetTimeMs();
	tOCT_UINT32  uiEndTimeMs            = MediaOsGetTimeMs();
    tOCT_UINT32  ulNbEvts;
    CMediaStreamEngine * pEngine        = (CMediaStreamEngine*)f_pArg;
	pEngine->m_eEventThreadState     = eMEDIA_THREAD_STATE_RUN;

    while( eMEDIA_THREAD_STATE_RUN == pEngine->m_eEventThreadState )
    {
		uiWakeUpTimeMs = MediaOsGetTimeMs();

        /* Process */
        ulNextCaptureTimeMs     = uiWakeUpTimeMs + cMAX_EVENT_THREAD_SLEEP_TIME_MS;

        ulNbEvts = pEngine->ProcessEvents( );

        uiEndTimeMs             = MediaOsGetTimeMs();
        if( ulNbEvts )
            pEngine->Log(   eLOG_ENGINE_EVENT_THREAD_STATUS,
                            " Event | Process %d event(s)", 
                            ulNbEvts );

        /* Verify how long to wait before next send */
        
		iSleepTimeMs            = ulNextCaptureTimeMs - uiEndTimeMs;
		iSleepTimeMs            = MAX(iSleepTimeMs, 0);


		pEngine->Log(eLOG_ENGINE_CAPTURE_THREAD_STATUS,
			" Event | WAIT, processed for %5dms, waiting for %dms",
			uiEndTimeMs - uiWakeUpTimeMs, 
			iSleepTimeMs);

		mMEDIA_DEBUG_ASSERT( iSleepTimeMs >= 0 );
		/* Wait for iSleepTimeMs or For a process signal */
		MediaOsWaitSyncSignal(pEngine->m_hCaptureProcessSignal, iSleepTimeMs);

		pEngine->Log(eLOG_ENGINE_CAPTURE_THREAD_STATUS,
			" Event | WAKE-UP",
			uiEndTimeMs-uiWakeUpTimeMs,                         
			iSleepTimeMs);
    }
    pEngine->m_eEventThreadState = eMEDIA_THREAD_STATE_STOP;

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetLog
*                   
*   Description:    Add a log message.
*
*   Return:         std::ostream
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
std::ostream& CMediaStreamEngine::GetLog(tLOG_TYPE fi_eLogType)
{
    mMEDIA_DEBUG_ASSERT( m_ulMagicNum == cMEDIA_STREAM_ENGINE_MAGIC_NUMBER );
	return (CLogService::GetLog(fi_eLogType)<< " Engine Threads  |");
}

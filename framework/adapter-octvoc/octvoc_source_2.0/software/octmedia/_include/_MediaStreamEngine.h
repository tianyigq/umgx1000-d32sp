/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamEngine.h

Copyright (c) 2013 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.00.02-B6-PR (2013/08/14)

$Revision: 30448 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_ENGINE_H__
#define __OCTMEDIA_FSE_LIB_ENGINE_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPlayer.h"
#include "../_include/_MediaStreamRecorder.h"
#include "../include/octmedia_fse_function.h"
#include "../porting/MediaOs.h"


/********************************  DEFINES  **********************************/

#define cMEDIA_STREAM_ENGINE_MAGIC_NUMBER			0x00C7A51C
#define cMEDIA_STREAM_ENGINE_MAGIC_HANDLE			0x12345678
#define cMEDIA_STREAMER_THREAD_PROCESSING_PERIOD_MS	20

#define cMEDIA_STREAM_ENGINE_WAIT_TIME_MS			20
#define cMEDIA_STREAM_ENGINE_STOP_NB_TRY      	    250
#define cMEDIA_STREAM_ENGINE_END_OF_FRAME_NB_TRY    50
#define cMEDIA_STREAM_ENGINE_TIME_OUT_MS			(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS * cMEDIA_STREAM_ENGINE_STOP_NB_TRY)
#define cMEDIA_STREAM_ENGINE_WAIT_TIME_EOF  		(cMEDIA_STREAM_ENGINE_WAIT_TIME_MS * cMEDIA_STREAM_ENGINE_END_OF_FRAME_NB_TRY)


#define cMEDIA_MSO_LOCK_TIMEOUT 200
#define cMEDIA_CIRULAR_BUFFER_WITH_LOCK


#ifdef OCTMEDIA_OPT_ASSERT
#define cOCTMEDIA_VERIFY_SEQUENCE
#define cOCTMEDIA_VERIFY_DROP_PKT
//#define cOCTMEDIA_VERIFY_JITTER
#endif

/*********************************  MACRO  ***********************************/

/* Check if the Magic Number is valid. */
#define mFSE_MAGIC_NUMBER_IS_VALID(__poMediaFseInst) \
    (cMEDIA_STREAM_ENGINE_MAGIC_NUMBER == __poMediaFseInst->m_ulMagicNum)


//set a bit (1) in a variable
#define mOCTMEDIA_SET_BIT( octet , _mask )			( (octet)  |=  ( _mask ) )
///clear a bit (0) in a variable
#define mOCTMEDIA_CLEAR_BIT( _octet , _mask )		( (_octet) &= ~( _mask ) )

///Return 1 if the given bit is set (1) in given variable, else return 0
#define mOCTMEDIA_IS_SET( __octet , __mask )		( ( (__octet) & (__mask) ) != 0 )
///Return 1 if the given bit is clear (0) in given variable, else return 0
#define mOCTMEDIA_IS_CLEAR( __octet_ , __mask_ )	( ( (__octet_) & (__mask_) ) == 0 )


#define cOCTMEDIA_MSO_ALL_THREAD_ACTIVE                     0
#define cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK           (1 << 0)
#define cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK         (1 << 1)
#define cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK         (1 << 2)
#define cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK          (1 << 3)
#define cOCTMEDIA_MSO_ALL_THREAD_INACTIVE                   ( cOCTMEDIA_MSO_FILEIO_THREAD_INACTIVE_MASK |   \
                                                              cOCTMEDIA_MSO_PACKETIO_THREAD_INACTIVE_MASK | \
                                                              cOCTMEDIA_MSO_STREAMER_THREAD_INACTIVE_MASK | \
                                                              cOCTMEDIA_MSO_CAPTURE_THREAD_INACTIVE_MASK )

namespace Octasic
{
	namespace Media
	{
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           eMEDIA_THREAD_STATE

            Description:    


        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef enum
        {
            eMEDIA_THREAD_STATE_INIT = 1,
            eMEDIA_THREAD_STATE_RUN,
            eMEDIA_THREAD_STATE_STOP_REQUEST,
            eMEDIA_THREAD_STATE_STOP

        } eMEDIA_THREAD_STATE;


        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tMEDIA_STREAMER_OBJ_CTX
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct _MEDIA_STREAMER_OBJ_CTX_
        {
            tOCT_BOOL32    bMediaStreamerObjIsActive;
            
            /*Threads does acknowledge there inactive condition so we can delete the MSO
             without problems */
            tOCT_UINT32    ulMediaStreamerObjThreadInactiveMask;

            tMEDIA_OS_LOCK hMediaStreamerObjLock;
            
            CMediaStream * poMediaObj;

        } tMEDIA_STREAMER_OBJ_CTX, *tPMEDIA_STREAMER_OBJ_CTX, **tPPMEDIA_STREAMER_OBJ_CTX;

		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           cMAX_STREAMER_THREAD_SLEEP_TIME_MS
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		static const int cMAX_STREAMER_THREAD_SLEEP_TIME_MS = 20;
		
		static const int cMSO_NORMAL_MAX_PROCESSING_TIME_MS  = 10;
		static const int cMSO_PREEMPT_MAX_PROCESSING_TIME_MS = 2;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           cMAX_CAPTURE_THREAD_SLEEP_TIME_MS
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		static const int cMAX_CAPTURE_THREAD_SLEEP_TIME_MS = 10;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           cMAX_EVENT_THREAD_SLEEP_TIME_MS
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		static const int cMAX_EVENT_THREAD_SLEEP_TIME_MS = 100;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMediaStreamEngine
                            
            Description:    This is the primary point of interaction between the
                            application layer and the media File Stream Engine (FSE) library.
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMediaStreamEngine : public CLogService
        {
        public:
            //! Create a new instance of the CMediaStreamEngine class
            CMediaStreamEngine(
                const tPOCTMEDIA_FSE_INST_CREATE_PARMS    fi_OctmediaFseInit );

            //! Destroys a MediaFileEngine object.
            ~CMediaStreamEngine();

            tOCT_UINT32               m_ulMagicNum;                         // Magic number (used to check if the object exists)

			tOCT_UINT32               m_ulEngineSignature;					// Engine identifier

            /*-------------------------------------------------------------------------------------
	            ENGINE INFO
            -------------------------------------------------------------------------------------*/
            //! Get Packet API instance
            tPOCTVC1_PKT_API_INST GetPktApiInst() { return m_hPktApiInst; }

            //! Get the maximum number of Media Stream Object (MSO) allowed in the Engine
            tOCT_UINT32 GetMaxNumMSO() { return m_ulMaxNumMSO; }

            /*-------------------------------------------------------------------------------------
	            ENGINE STATS
            -------------------------------------------------------------------------------------*/
         
            //! Get all Engine stats
            void GetEngineStats( tPOCTMEDIA_FSE_STATS_PARMS  f_pMediaFseStats );


            /*-------------------------------------------------------------------------------------
	            PLAYER
            -------------------------------------------------------------------------------------*/
            //! Open a CMediaFilePlayer object.
            CMediaStreamPlayer* OpenMediaStreamPlayer(tOCTMEDIA_FSE_PLAYER * fi_ptPlayerCfg);

            //! Close a CMediaFilePlayer object.
            void CloseMediaStreamPlayer(CMediaStreamPlayer * fi_poMediaStreamPlayer);

            //! Modify a CMediaFilePlayer object.
            void ModifyMediaStreamPlayer(
                CMediaStreamPlayer                  * fi_poMediaStreamPlayer,
                tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD * fi_ptStreamModifyCmd);

            //! Info on a CMediaFilePlayer object.
            void InfoMediaStreamPlayer(
                CMediaStreamPlayer                * fi_poMediaStreamPlayer,
                tOCTMEDIA_FSE_MSG_PLAYER_INFO_RSP * fo_ptStreamInfoRsp);

            //! Request an action on a CMediaFilePlayer object.
            void ReqActionStreamPlayer(
                CMediaStreamPlayer * fi_poMediaStreamPlayer,
                eMSO_ACTIONS         fi_eRequestedAction);

            //! Request an action on a CMediaFileRecorderobject.
            void ReqActionStreamRecorder(
                CMediaStreamRecorder * fi_poMediaStreamRecorder,
                eMSO_ACTIONS           fi_eRequestedAction);

            /*-------------------------------------------------------------------------------------
	            RECORDER
            -------------------------------------------------------------------------------------*/
            //! Open a CMediaStreamRecorder object.
            CMediaStreamRecorder* OpenMediaStreamRecorder(tOCTMEDIA_FSE_RECORDER * fi_ptRecorderCfg);

            //! Modify a CMediaFileRecoder object.
            void ModifyMediaStreamRecorder(
                CMediaStreamRecorder                  * fi_poMediaStreamRecorder,
                tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD * fi_ptStreamModifyCmd);

            //! Info on a CMediaFileRecorder object.
            void InfoMediaStreamRecorder(
                CMediaStreamRecorder                * fi_poMediaStreamRecorder,
                tOCTMEDIA_FSE_MSG_RECORDER_INFO_RSP * fo_ptStreamInfoRsp);

            
            //! Close a CMediaFileRecorder object.
            void CloseMediaStreamRecorder(CMediaStreamRecorder * fi_poMediaStreamRecorder);

            //! Verify that the MSO handle belongs to this MSO
            bool IsOutputFileAlreadyUsedInThisEngine( tOCTMEDIA_FSE_FILE * f_poMediaFile );

            //! Get MSO handle for a given idx
            CMediaStream * GetMsoHandle( tOCT_UINT32 f_ulMsoIdx  );

			//! Verify that the MSO handle belongs to this MSO
            bool IsMsoHandleActiveInThisEngine( CMediaStream * f_poMediaObj );

            //! Indicate that MSO of specified Idx is not used by capture thread
            void SetCaptureThreadAsInactive( tOCT_INT32 f_lMsoIdx );



            /*-------------------------------------------------------------------------------------
	            REMOTE CHILD
            -------------------------------------------------------------------------------------*/
            //! Add a Remote child to a CMediaStream object.
            void AddRemote(
                CMediaStream            * fi_poMediaStream,
                tOCTMEDIA_FSE_REMOTE    * fi_ptRemote,
                tOCTMEDIA_FSE_REMOTE_ID * fo_ulRemoteId);

            //! Remove a Remote child from a CMediaStream object.
            void RemoveRemote(
                CMediaStream            * fi_poMediaStream,
                tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId);

            //! Modify a Remote child from a CMediaStream object.
            void ModifyRemote(
                CMediaStream            * fi_poMediaStream,
                tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
                tOCTMEDIA_FSE_REMOTE    * fi_ptRemote);

            //! Info on a Remote child from a CMediaStream object.
            void InfoRemote(
                CMediaStream            * fi_poMediaStream,
                tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
                tOCTMEDIA_FSE_REMOTE    * fo_ptRemote);

		    //! Refresh last frame decoded information.
            void RefreshRemoteFlowControl(
                CMediaStreamPlayer											* fi_poMediaStream,
				tOCTMEDIA_FSE_REMOTE_ID   									  fi_ulRemoteId,
                tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD	* fi_ptStreamFrameDecodedEvtCmd );
						
			/*-------------------------------------------------------------------------------------
	            LOGGING
            -------------------------------------------------------------------------------------*/
			//! Add a log message.
			virtual std::ostream& GetLog(tLOG_TYPE fi_eLogType);

            /*-------------------------------------------------------------------------------------
	            THREADS PROCESSING
            -------------------------------------------------------------------------------------*/
            //! Do the processing of the input I/O files
            tOCT_UINT32 ProcessFileIO( void );

            //! Packetize or Depacketize data
            tOCT_UINT32 ProcessPacketIO( void );

            //! Read and write packets from ethernet interface
            tOCT_UINT32 ProcessStreamerIO( void );

              //! Read and write packets from ethernet interface
            tOCT_UINT32 ProcessCapturePkt( tOCT_UINT32 f_ulExpendedEndTime );

            //! Read and write packets from ethernet interface
            tOCT_UINT32 ProcessEvents( void );

            //! Post an event, return 0 if the event was posted correctly else return -1
            tOCT_UINT32 PostEvent( tOCTMEDIA_EVENT_HEADER * f_pHdrEvent );

            eMEDIA_THREAD_STATE       m_eFileIoThreadState;
            eMEDIA_THREAD_STATE       m_ePacketThreadState;
            eMEDIA_THREAD_STATE       m_eStreamerThreadState;
            eMEDIA_THREAD_STATE       m_eCaptureThreadState;
            eMEDIA_THREAD_STATE       m_eEventThreadState;

			/* Cpu Usage */
			double					  m_dFileIoCpuUsage;
			double					  m_dPacketizerCpuUsage;
			double					  m_dStreamerCpuUsage;

        private:
            tOCT_UINT32               m_ulMsoMemSize;                       // Maximum memory size of a Media Stream Object (MSO)

            /* initialization member */
            tPOCTVC1_PKT_API_INST     m_hPktApiInst;                        // Packet API instance
            tOCT_UINT32               m_ulMaxNumMSO;                        // Maximum number of Media Stream Object (MSO)

            /* memory allocation */
            char                    * m_achMediaStreamObj;                  // Array of Media Stream Object (MSO)

            /* Active object */
            tMEDIA_STREAMER_OBJ_CTX * m_atActiveObj;                        // Array of active Media Stream Player (MSP) object
            tMEDIA_OS_LOCK            m_hActiveMsoMutex;                    // Mutex for the active Media Stream Object (MSO) list

			/* Processing Signals */
			tMEDIA_OS_SYNC_SIG        m_hFileIoProcessSignal;
			tMEDIA_OS_SYNC_SIG        m_hPacketProcessSignal;
			tMEDIA_OS_SYNC_SIG        m_hStreamerProcessSignal;
            tMEDIA_OS_SYNC_SIG        m_hCaptureProcessSignal;
            tMEDIA_OS_SYNC_SIG        m_hEventProcessSignal;

			tOCT_UINT32               m_ulFileIoProcessSignalTimeMs;
			tOCT_UINT32               m_ulPacketProcessSignalTimeMs;

            /* Threads ID */
            tOCT_UINT32               m_ulFileIoThreadId;
            tOCT_UINT32               m_ulPacketThreadId;
            tOCT_UINT32               m_ulStreamerThreadId;
            tOCT_UINT32               m_ulCaptureThreadId;		
            tOCT_UINT32               m_ulEventThreadId;		

            /* Thread for File Io */           
            static void FileIoThread( void * );
            /* Thread for Packet Io*/
            static void PacketThread( void * );
            /* Thread for streamer */
            static void StreamerThread( void * );
            /* Thread for pkt capture */
            static void CaptureThread( void * );
            /* Thread for Events */
            static void EventThread( void * );

			/* Log Mechanism */
			CLockableOStream          m_LogOutput;							// Log output's handle (m_LogFile OR std::cout)
			std::ofstream             m_LogFile;							// Log file

            /*Event Mechanism*/
            CEventBuffer              m_EventBuffer;
            tPFN_OCTMEDIA_FSE_EVENT   m_pfnOctMediaFseEvent;
            tVOID_PTR	              m_pEngineUserContext;						
            tOCT_UINT32               m_ulEventDropCnt;

        }; /* CMediaStreamEngine */

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_ENGINE_H__ */

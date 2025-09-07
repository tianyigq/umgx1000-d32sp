/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStream.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_H__
#define __OCTMEDIA_FSE_LIB_MSO_H__

#ifdef WIN32
// Disable warning C4291: no matching operator delete found; memory will not be freed if
// initialization throws an exception
#pragma warning ( disable : 4291 )
#pragma warning ( disable : 4312 )
#pragma warning ( disable : 4311 )
#pragma warning ( disable : 4786 )

#endif /* WIN32 */


/*****************************  INCLUDE FILES  *******************************/

#include <stdio.h>
#include <string.h>
#include <stddef.h>
#include <queue>
#include "../_include/_LogService.h"
#include "../_include/_MediaStreamRemote.h"
#include "../_include/_MediaStreamFileParser.h"
#include "../_include/_MediaStreamPacket.h"
#include "../include/fse/octmedia_fse_api.h"


using namespace std;


/********************************  DEFINES  **********************************/

#define cMEDIA_STREAM_OBJECT_MAGIC_NUMBER           0x0C7A51CF
#define cMEDIA_STREAM_OBJECT_ARRAY_IDX_INVALID      (-1)
#define cMEDIA_STREAM_OBJECT_MAX_QUEUE_ACTION       5

#define cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY			90000
#define cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY			8000


#define cMEDIA_STREAM_ASYNCHRONOUS_MAX_NB_PACKETS  600
#define cMEDIA_STREAM_ASYNCHRONOUS_MAX_NB_FRAMES   20
#define cMEDIA_STREAM_ETH_MAX_PACKET_SIZE		   1514

/*********************************  MACRO  ***********************************/

/* Check if the Magic Number is valid. */
#define mMSO_MAGIC_NUMBER_IS_VALID(__poMediaStream) \
    (cMEDIA_STREAM_OBJECT_MAGIC_NUMBER == (__poMediaStream)->m_ulMagicNum)


#define mOCTMEDIA_FSE_LIB_MSO_STATE2STRING(_f_eState)		octmedia_fse_lib_mso_state2string(_f_eState)
#define mOCTMEDIA_FSE_LIB_MSO_ACTION2STRING(_f_eAction)		octmedia_fse_lib_mso_action2string(_f_eAction)

/*********************************  PROTOTYPES  ***********************************/
const char * octmedia_fse_lib_mso_state2string(tOCT_UINT32 _f_eState);

const char * octmedia_fse_lib_mso_action2string(tOCT_UINT32 _f_eAction);


namespace Octasic
{
	namespace Media
	{
        /*************************************  ENUM **************************************/

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           eMSO_THREAD_STATE

            Description:    

        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef enum
        {
            eMSO_PROCESS_STATE_NONE					= 0,
            eMSO_PROCESS_STATE_IDLE					= 1,
            eMSO_PROCESS_STATE_INIT 				= 2,
            eMSO_PROCESS_STATE_OPEN					= 3,
            eMSO_PROCESS_STATE_READ_WRITE			= 4,
            eMSO_PROCESS_STATE_SEARCH_EOF			= 5,
            eMSO_PROCESS_STATE_SIGNAL_IO_THREAD		= 6,
            eMSO_PROCESS_STATE_WAIT_IO_THREAD		= 7,
            eMSO_PROCESS_STATE_FLUSH				= 8,
            eMSO_PROCESS_STATE_FILE_COMPLETED		= 9,
            eMSO_PROCESS_STATE_UPDATE_FILE_HEADER   = 10,
            eMSO_PROCESS_STATE_AUTO_STOP			= 11,
            eMSO_PROCESS_STATE_ERROR				= 12

        } eMSO_PROCESS_STATE;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           eMSO_STATE

            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		typedef enum
        {
            eMSO_ACTION_NONE	        = 0,
            eMSO_ACTION_BUFFERING       = 1,
            eMSO_ACTION_PLAY	        = 2,
            eMSO_ACTION_STOP	        = 3,
            eMSO_ACTION_PAUSE	        = 4,
            eMSO_ACTION_RECORD_INIT 	= 5,
            eMSO_ACTION_RECORD          = 6

        } eMSO_ACTIONS; // eMSO_STATES

    
        typedef union {
            tOCTMEDIA_EVENT_HEADER								HeaderEvt;
            tOCTMEDIA_FSE_MSG_PLAYER_FILE_COMPLETED_EVT			FileCompletedEvt;
			tOCTMEDIA_FSE_MSG_PLAYER_FILE_FLUSH_COMPLETED_EVT	FileFlushCompletedEvt;
            tOCTMEDIA_FSE_MSG_PLAYER_ERROR_EVT					ErrorEvt;
            /*
            ... add all event here
            */
        }tOCTMEDIA_FSE_EVT;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMediaStreamEngine
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMediaStreamEngine;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMediaStream
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		class CMediaStream : public CLogService
        {
            friend class CMediaStreamEngine;

        public:
            //! Destructor
            virtual ~CMediaStream();
            
            /*-------------------------------------------------------------------------------------
	            THREADS PROCESSING
            -------------------------------------------------------------------------------------*/
            //! Read/Write from/to HD 
            virtual tOCT_UINT32 ProcessFileIO( void )           = 0;

            //! Read/Write from/to file fifo
            virtual tOCT_UINT32 ProcessPacketIO( void )          = 0;

            //! Process any posted events
            tOCT_UINT32 ProcessEvents( void );

            //! Return TRUE is the MSO needs processing time
            virtual bool IsMsoNeedsProcessing()                 = 0;

            //! Return TRUE is File IO thread is in transitions state
            virtual bool IsFileIoInTransitionState()            = 0;

            //! Return TRUE is Packet IO thread is in transitions state
            virtual bool IsPacketIoInTransitionState()          = 0;

            //! Return TRUE is the player/recorder needs file IO processing 
            virtual bool IsFileIoSignalRequired()               = 0;

            /*-------------------------------------------------------------------------------------
	            CONTAINERS AND PACKETS
            -------------------------------------------------------------------------------------*/
			//! Detach packetizer.
            void DetachPacketizer(void);

			//! Detach parser.
            void DetachParser(void);

			//! Detach parser and packetizer.
            void DetachParserAndPacketizer(void);

            /*-------------------------------------------------------------------------------------
	            ACTION QUEUE
            -------------------------------------------------------------------------------------*/
            //! 1 indicates that the queue of requestion action is empty
            tOCT_BOOL32 QueueReqActionIsEmpty();

            //! 1 indicates that the queue of requestion action is full
            tOCT_BOOL32 QueueReqActionIsFull();

			//! return the number of requestion action in queue 
            tOCT_UINT32  QueueReqActionSize();

			//! Enter a requestion action is queue
            tOCT_UINT32  QueueReqActionPush( eMSO_ACTIONS f_eMsoAction);

			//! Retrieve requestion action of queue
            eMSO_ACTIONS QueueReqActionGet();


            /*-------------------------------------------------------------------------------------
	            MSO MODIFY
            -------------------------------------------------------------------------------------*/
            //! Set the media streamer type.
            void SetMediaStreamType(tOCTMEDIA_FSE_STREAMER_TYPE_ENUM fi_ulStreamType) { m_ulStreamType = fi_ulStreamType; }

            //! Set MSO's File Stream Engine (FSE) instance owner
            void SetMsoMediaInstanceOwner(tOCTMEDIA_FSE_HANDLE fi_hMediaFseInst) { m_hMediaFseInst = fi_hMediaFseInst; }

            //! Set Media Streamer Object (MSO) array index
            void SetMsoArrayIdx(tOCT_INT32 fi_lMsoArrayIdx) { m_lMsoArrayIdx = fi_lMsoArrayIdx; }

            /*-------------------------------------------------------------------------------------
	            MSO INFO
            -------------------------------------------------------------------------------------*/
            //! Get the media streamer type.
            tOCTMEDIA_FSE_STREAMER_TYPE_ENUM GetMediaStreamType() { return m_ulStreamType; }

            //! Get MSO's File Stream Engine (FSE) instance owner
            tOCTMEDIA_FSE_HANDLE GetMsoMediaInstanceOwner() { return m_hMediaFseInst; }

            //! Get Media Streamer Object (MSO) array index
            tOCT_INT32 GetMsoArrayIdx() { return m_lMsoArrayIdx; }

            //! Get Main process state 
            eMSO_PROCESS_STATE GetMainProcessState() { return m_ePacketProcessState; }

			//! Get Main process state 
            eMSO_PROCESS_STATE GetFileIoProcessState() { return m_eFileIoProcessState; }

			eMSO_PROCESS_STATE m_eLastPacketProcessState;
			eMSO_PROCESS_STATE m_eLastFileIoProcessState;


			/*-------------------------------------------------------------------------------------
	            MSO STATS
            -------------------------------------------------------------------------------------*/
            //! Get the Media Streamer Object (MSO)'s statistics.
			void GetStatistics(
				tOCT_BOOL32                            fi_bResetStatsFlag,
				tOCTMEDIA_FSE_MSG_STREAMER_STATS_RSP * fo_ptMsoStats);

            /*-------------------------------------------------------------------------------------
	            REMOTE CHILD
            -------------------------------------------------------------------------------------*/
            //! Add a Remote child.
            virtual tOCTMEDIA_FSE_REMOTE_ID AddRemote(tOCTMEDIA_FSE_REMOTE * fi_ptRemote);

            //! Remove a Remote child.
            tOCTMEDIA_FSE_REMOTE_ID RemoveRemote(tOCTMEDIA_FSE_REMOTE_ID fi_ulRemoteId);

            //! Modify a Remote child.
            tOCTMEDIA_FSE_REMOTE_ID ModifyRemote(
                tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
                tOCTMEDIA_FSE_REMOTE    * fi_ptRemote);

            //! Info on a Remote child.
            tOCTMEDIA_FSE_REMOTE_ID InfoRemote(
                tOCTMEDIA_FSE_REMOTE_ID   fi_ulRemoteId,
                tOCTMEDIA_FSE_REMOTE    * fo_ptRemote);

            //! Get a Remote child.
            CMediaStreamRemote* GetRemote(
                tOCTMEDIA_FSE_TRACK_TYPE_ENUM fi_eTrackType,
                tOCT_UINT32                   fi_ulRemoteIdx = 0);

			//! Initialize all Remote childs with the log service.
			void InitAllRemoteWithLogService();

			//! Return the number of valid Remote
			tOCT_UINT32 GetNbValidRemote();
            /*-------------------------------------------------------------------------------------
	            OPERATOR OVERLOAD
            -------------------------------------------------------------------------------------*/
            //! Operator new overload
            void* operator new(size_t, void* hMemLoc) { return hMemLoc; }
            

            tOCT_UINT32                        m_ulMagicNum;					// Magic number (used to check if the object exists)

        protected:
            //! Initializes a new instance of the MediaFile class
            CMediaStream();
       
            /*-------------------------------------------------------------------------------------
	            EVENT
            -------------------------------------------------------------------------------------*/

            void PostErrorEvent( tOCT_UINT32 f_ulErrorCode );

            /*-------------------------------------------------------------------------------------
	            ACTION AND COMMAND MANAGEMENT
            -------------------------------------------------------------------------------------*/

            /* Actions */
            eMSO_ACTIONS                       m_eLastRequestAction;			// Last requested action
  			
            /* Command management */
            eMSO_ACTIONS                       m_eRequestedAction;				// Requested command by the user
            eMSO_ACTIONS                       m_eActualAction;					// Actual requested command achieved by the the MSO's thread T2
                      
            /* Threads State */
            eMSO_PROCESS_STATE                 m_eFileIoProcessState;
            eMSO_PROCESS_STATE                 m_ePacketProcessState;

			/* Child Remote */
            CMediaStreamRemote                 m_aoRemote[cOCTMEDIA_FSE_AUDIO_MAX_REMOTE + cOCTMEDIA_FSE_VIDEO_MAX_REMOTE];

            /* Parsing/Packetization */
            CMsoFileParser                   * m_poFileParser;
            CMsoPacket                       * m_poAudioPacketizer;
            CMsoPacket                       * m_poVideoPacketizer;
            tOCT_BOOL32                        m_bSampleComplete;               // The sample being processed is finished,( a sample is a given moment of time, for video it is a frame for audio it is sample size  ) 

			/* Statistics */
			tOCT_UINT32                        m_ulAudioTxPktCnt;				// Number of audio packets sent by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulAudioTxPktDropCnt;			// 
			tOCT_UINT32                        m_ulAudioRxPktCnt;				// Number of audio packets received by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulAudioRxFifoFullPktDropCnt;	// Number of audio packets droped by the Media Streamer Object (MSO) because the receiving FIFO was full.
			tOCT_UINT32                        m_ulInvalidAudioRxPktSeqNumCnt;	// Number of audio packets with invalid sequence number received by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulVideoTxPktCnt;				// Number of video packets sent by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulVideoTxPktDropCnt;			// 
			tOCT_UINT32                        m_ulVideoTxFrmCnt;				// Number of video frames sent by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulVideoRxPktCnt;				// Number of video packets received by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulVideoRxFrmCnt;				// Number of video frames received by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulVideoRxFifoFullPktDropCnt;	// Number of video packets droped by the Media Streamer Object (MSO) because the receiving FIFO was full.
			tOCT_UINT32                        m_ulInvalidVideoRxPktSeqNumCnt;	// Number of video packets with invalid sequence number received by the Media Streamer Object (MSO).
			tOCT_UINT32                        m_ulUnusedRxPktDropCnt;			// Number of unused received packets droped by the Media Streamer Object (MSO), i.e. these packets are using an unwanted packet type.
			tOCT_UINT32						   m_ulMaxAudioJitterMs;			// Maximum jitter introduced in the video data stream by Media Streamer.
			tOCT_UINT32						   m_ulMaxVideoJitterMs;			// Maximum jitter introduced in the video data stream by Media Streamer.
			tOCT_UINT32                        m_ulTxLoopedInPlaylistCnt;		// Number of time a Media Streamer Object (MSO) looped in a playlist.
			tOCT_UINT32                        m_ulTxPlayedFileCnt;				// Number of file a Media Streamer Object (MSO) played from a playlist.
            tOCT_UINT32                        m_ulEventDropCnt;				// Number of file a Media Streamer Object (MSO) played from a playlist.


            tVOID_PTR	                       m_pMsoUserContext;
            tOCT_UINT32                        m_ulUserEventId;
            tOCTMEDIA_FSE_EVENT_MASK           m_ulEventMask;			        // Enabled event mask

        private:
            tOCTMEDIA_FSE_STREAMER_TYPE_ENUM   m_ulStreamType;					// Media Stream type
            tOCTMEDIA_FSE_HANDLE               m_hMediaFseInst;					// File Stream Engine (FSE) handle
            tOCT_INT32                         m_lMsoArrayIdx;					// Media Streamer Object (MSO) array index

            tMEDIA_OS_LOCK                     m_hRequestQLock;                 // OS lock to protect access of the quueue
            queue<eMSO_ACTIONS>				   m_oQueueRequestAction;			// Queue of request actions (filled by the user via the API)

        
        }; /* class CMediaStream */

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_H__ */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamPlayer.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSP_H__
#define __OCTMEDIA_FSE_LIB_MSP_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_FileIoBuffer.h"
#include "../_include/_TrackBuffer.h"
#include "../_include/_MediaStream.h"


/********************************  DEFINES  **********************************/

#define cMEDIA_MIN_HEADER_SIZE              10000
#define cMEDIA_PLAYLIST_FILE_IDX_INVALID    -1


namespace Octasic
{
	namespace Media
	{
        class CMediaStreamEngine;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMediaStreamPlayer
                            
            Description:    Provides methods to perform playback operations on
                            media files.
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMediaStreamPlayer : public CMediaStream
        {
            friend class CMediaStreamEngine;

        public:
            //! Destroys a MediaFilePlayer object.
            virtual ~CMediaStreamPlayer();

			//! Auto-stop IS reached?
			tOCT_BOOL32 AutoStopIsReached() { return m_bAutoStopIsReached; }

			//! Initialize every buffer with the log service.
			void InitAllBufferWithLogService();

            /*-------------------------------------------------------------------------------------
	            PLAYER MODIFY
            -------------------------------------------------------------------------------------*/

            // Set player config
            void SetPlayerConfig( tOCTMEDIA_FSE_PLAYER * fi_ptPlayerCfg );

            //! Reset playlist's file index
            void ResetPlaylistFileIdx() { m_lPlaylistFileIdx = 0; }

			void UpdateFrameDecodedEvt(	tOCT_UINT32 fi_ulRemoteId, 
										tOCT_UINT32 fi_ulRtpTimestamp );
            /*-------------------------------------------------------------------------------------
	            PLAYER INFO
            -------------------------------------------------------------------------------------*/
            //! Get Player config
            void GetPlayerConfig( tOCTMEDIA_FSE_PLAYER * fi_ptPlayerCfg );

            //! Get Loop File.
            tOCT_BOOL32 GetLoopFile() { return m_bLoopFile; }

            //! Get media file playlist.
            void GetMediaPlaylist(tOCTMEDIA_FSE_PLAYLIST * fo_ptMediaPlayList);

			//! Get Main process state 
            eMSO_PROCESS_STATE GetStreamerProcessState() { return m_eStreamerProcessState; }

           /*-------------------------------------------------------------------------------------
                PLAYER EVENTS
            -------------------------------------------------------------------------------------*/

            void PostFileCompletedEvent( void );

            void PostFileFlushCompletedEvent( void );

            /*-------------------------------------------------------------------------------------
	            THREADS PROCESSING
            -------------------------------------------------------------------------------------*/
            //! Read from HD and fill File input fifo
            tOCT_UINT32 ProcessFileIO( void );

            //! Read from file fifo and fill the track fifos
            tOCT_UINT32 ProcessPacketIO( void );

            //! Return TRUE is the MSO needs processing time
            bool IsMsoNeedsProcessing( void );

            //! Read from track fifos and send to network
            tOCT_UINT32 ProcessStreamerIO(tOCT_UINT32 f_ulSystemTimeMs, tOCT_UINT32 f_ulReduceProcTime );

            //! Return TRUE is File IO thread is in transitions state
            bool IsFileIoInTransitionState( void );

            //! Return TRUE is Packet IO thread is in transitions state
            bool IsPacketIoInTransitionState( void );

            //! Return TRUE is the player/recorder needs file IO processing 
            bool IsFileIoSignalRequired( void );

        protected:
            //! Initializes a new instance of the CMediaFilePlayer class
            CMediaStreamPlayer();
            
            /* Threads State */
            eMSO_PROCESS_STATE       m_eStreamerProcessState;

        private:
			/*-------------------------------------------------------------------------------------
	            PACKETIZATION
            -------------------------------------------------------------------------------------*/
			//! Parse and packetize.
            void ParseAndPacketize( tOCT_BOOL32 fi_bVerifiyLevel );

			//! Attach parser and packetizer.
            tOCT_UINT32 AttachParserAndPacketizer(void);

			/* Player configuration */
            tOCT_BOOL32              m_bLoopFile;               // 1 indicates to loop in the media file playlist
			tOCT_BOOL32              m_bAsynchronousMode;       // 1 indicates that asynchronous mode is used
            tOCTMEDIA_FSE_PLAYLIST   m_tMediaPlaylist;          // List of media files to play in the Media Stream Player (MSP) object
            tOCT_INT32               m_lPlaylistFileIdx;        // Playlist's file index

            /* Buffers */
            CFileIoBuffer            m_oFileIoBuffer;
            CPlayAudioTrackBuffer    m_aoAudioTrackBuffer[cOCTMEDIA_FSE_AUDIO_MAX_TRACK];
            tOCT_BOOL32              m_abAudioEndOfFileSignalReceived[cOCTMEDIA_FSE_AUDIO_MAX_TRACK];
            CPlayVideoTrackBuffer    m_oVideoTrackBuffer;
            tOCT_BOOL32              m_bVideoEndOfFileSignalReceived;
            tOCT_BOOL32		         m_bIsEnoughBufferingSpace;
                 
		    /* Timeline management */
            tOCT_UINT32              m_ulReferenceTimeMs;
            tOCT_UINT32              m_ulStartTimeMs;
            tOCT_UINT32              m_ulDeltaTimeMs;
            tOCT_BOOL32              m_bHasStarted;
            tOCT_BOOL32              m_bIsStopped;				// 1 indicates that the player is (or has been) stopped.
            tOCT_BOOL32              m_bUpdateDeltaTime;

            
			/* Command management */
            tOCT_BOOL32              m_bFlushFileIoBuffer;      // 1 indicates to flush the File IO buffer (Note: only T2 can set to 1, AND only T1 can set to 0)
			tOCT_BOOL32              m_bAutoStopIsReached;		// 1 indicates that the MSO's thread T1 has reach an auto-stop
			tOCT_BOOL32              m_bFlushStreamerIoBuffer;  // 1 indicates to flush the Streamer IO buffer (Note: only T2 can set to 1, AND only T3 can set to 0)
            tOCT_BOOL32              m_bVideoIsPresentInStream;	// 1 indicates that video is present in the current stream
			tOCT_BOOL32              m_bResyncAsynchronousAtStop; // 1 indicates that streamer is in synchronous mode to stop properly.
            
            //! \todo See if it is possible to use the VideoPacketizer pointer to know if video is present!!

            /* Synchronization */
            tOCT_UINT32              m_ulResyncSystemTimeMs;

			/* DEBUG */
			tOCT_INT32               m_iMaxDiff;
			tOCT_INT32               m_iMinDiff;
			tOCT_INT32               m_iTotDiff;
			tOCT_INT32               m_iDiffCnt;
			tOCT_INT32               m_iTotCnt;

			tOCT_BOOL32              m_bIsFirstPktOfSequence;	// 1 indicates the presence of the first packet of a sequence (used for debug info)
			tOCT_BOOL32              m_bIsTempBufferEmpty;

			/* Remote Jitter bufffer management ( Asynchronous mode )*/
			tFLOW_CONTROL_CTX		 m_tStreamerFlowCtrl;
			queue<tFRAME_INFO>		 m_oQueueFrameSent;
			tMEDIA_OS_LOCK           m_hFrameSentQLock;                 // OS lock to protect access of the quueue
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSP_H__ */

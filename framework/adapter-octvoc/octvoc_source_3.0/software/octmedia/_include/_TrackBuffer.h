/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _TrackBuffer.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Track buffering utility

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_TRACK_BUFFER_H__
#define __OCTMEDIA_FSE_LIB_TRACK_BUFFER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStream.h"
#include "../_include/_LogService.h"
#include "../_include/_CircBuffer.h"
#include "../_include/_MediaStreamRemote.h"
#include "../../include/vocallo/pkt_api/octvc1_pkt_api.h"
#include "../include/fse/octmedia_fse_api.h"


/********************************  DEFINES  **********************************/

namespace Octasic
{
	namespace Media
	{
        class CMediaStream;

		static const tOCT_UINT32   cMEDIA_PLAY_AUDIO_TRACK_BUFFER                   = cOCTMEDIA_FSE_AUDIO_TRACK_BUFFER_SIZE;
		static const float         cMEDIA_PLAY_AUDIO_TRACK_BUFFER_MAX_LEVEL_PERCENT = 0.85f;
		static const float         cMEDIA_PLAY_AUDIO_TRACK_BUFFER_MIN_LEVEL_PERCENT = 0.15f;

		static const tOCT_UINT32   cMEDIA_REC_AUDIO_TRACK_BUFFER                    = 24000;
        static const float         cMEDIA_REC_AUDIO_TRACK_BUFFER_MAX_LEVEL_PERCENT  = 0.50f;
		static const float         cMEDIA_REC_AUDIO_TRACK_BUFFER_MIN_LEVEL_PERCENT  = 0.15f;

		static const tOCT_UINT32   cMEDIA_VIDEO_TRACK_BUFFER                   = cOCTMEDIA_FSE_VIDEO_TRACK_BUFFER_SIZE;
		static const float         cMEDIA_VIDEO_TRACK_BUFFER_MAX_LEVEL_PERCENT = 0.85f;
		static const float         cMEDIA_VIDEO_TRACK_BUFFER_MIN_LEVEL_PERCENT = 0.15f;


		typedef struct
		{
			tOCT_UINT32					ulRtpTimestamp;
			tOCT_UINT32					ulSizeInBytes;

		} tFRAME_INFO;

		typedef struct
		{
			tFRAME_INFO					CurrentFrameInfo;
			tOCT_UINT32					ulNbBytesInRemoteBuffer;
			tOCT_UINT32					ulNbFramesInRemoteBuffer;
			tOCT_UINT32					ulNbPacketsInRemoteBuffer;
			tOCT_UINT32					ulVideoRemoteBufferSizeInBytes;

		} tFLOW_CONTROL_CTX;

        /**
        * @class CTrackBuffer
        * @brief Provides methods to manage track buffer
        */
		class CTrackBuffer: public CCircBuffer, public CLogService
		{
		public:
            //! Constructor
            CTrackBuffer(
                const tOCT_UINT32   f_ulBufferSizeBytes,
                tOCT_UINT8        * f_pbyBuffer, 
				const float         f_flMaxLevelInPercent, 
				const float         f_flMinLevelInPercent,
                tOCT_UINT32         f_ulClockFrequency);

            //! Destructor
            ~CTrackBuffer(void);

			//! Flush data pointers 
            virtual void Flush( void );

            //! Read the tTRACK_FIFO_HEADER, return the packet size to follow. 
            tOCT_UINT32 ReadTrackHeader( tOCT_BOOL32 * fEndOfFile = NULL );
 
            //! Read a packet
            tOCT_UINT32 ReadPacket( void );

            //! Send a packet
            tOCT_UINT32 SendPacket(CMediaStreamRemote * fi_pMediaRemote,
                                   tOCT_UINT32          fi_ulDeltaTimestampMs,
								   tFLOW_CONTROL_CTX  * fo_pFrameInfo );

            void GetPacket( tOCT_SEGMENT_DESCRIPTOR * f_tMemoryDescriptor );

            //! Release the packet being processed
            tOCT_UINT32 ReleasePacket( void );
            
            //! Get track time of m_tTrackHeader
            tOCT_UINT32 GetTrackTimeMs(void);
            
            //! Is resync flag set in m_tTrackHeader?
            tOCT_BOOL32 IsResyncFlag(void);

            //! Reset the resync flag to 0 in m_tTrackHeader
			void ResetResyncFlag(void);

            //! Get offset in ms of current track header to resync flag time
            tOCT_UINT32 GetTrackResyncOffsetMs(void);

			//! Get marker flag
			tOCT_BOOL32 GetMarkerFlag(void) { return m_tTrackHeader.bMarkerFlag; }
			
			//! Is New sequence 
			tOCT_UINT16 IsNewSequence(void) { return(m_usNewSequenceFlag);}
			
			//! Set New Sequence Flag State
			void SetNewSequenceFlag(tOCT_UINT16 fi_FlagState) {m_usNewSequenceFlag = fi_FlagState;}
			/*-------------------------------------------------------------------------------------
	            MODIFY
            -------------------------------------------------------------------------------------*/
			//! Set parent Media Stream Object (MSO)
			void SetParentMso(CMediaStream * fi_poParentMso);

            //! Set the last sequence
            void SetSequence( tOCT_UINT16  f_usSequence ) { m_usReceivedPktSequence = f_usSequence; }
            //! Get the last sequence
            tOCT_UINT16 GetSequence( void ) { return m_usReceivedPktSequence; }

        protected:
            tTRACK_FIFO_HEADER        m_tTrackHeader;
            tOCT_BOOL32               m_bTrackHeaderFound;
            tOCT_UINT32               m_ulResyncTimeMs;
            tOCT_UINT32               m_ulClockFrequency;
            tOCT_UINT16               m_usLastSentSequence;
            tOCT_UINT16               m_usReceivedPktSequence;
            tOCT_UINT16				  m_usNewSequenceFlag;
            
			//! Buffer for wrap around
            tOCT_UINT32	              m_ulBufferSize;
            tOCT_UINT8                m_abyPacketBuffer[1600];
            
            tOCT_SEGMENT_DESCRIPTOR   m_tMemoryDescriptor;

			CMediaStream            * m_poParentMso;			// Parent Media Streamer Object (MSO).
		};

        /*-------------------------------------------------------------------------------------
            PLAYER BUFFERS
        -------------------------------------------------------------------------------------*/

		/**
        * @class CPlayAudioTrackBuffer
        * @brief Provides memory for a CTrackBuffer
        */
        class CPlayAudioTrackBuffer: public CTrackBuffer
		{
		public:
			CPlayAudioTrackBuffer() : 
			  CTrackBuffer(
				  cMEDIA_PLAY_AUDIO_TRACK_BUFFER, 
				  m_abyAudioBufferMemory,
				  cMEDIA_PLAY_AUDIO_TRACK_BUFFER_MAX_LEVEL_PERCENT,
				  cMEDIA_PLAY_AUDIO_TRACK_BUFFER_MIN_LEVEL_PERCENT, 
                  cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY ) {};
				
			tOCT_UINT8   m_abyAudioBufferMemory[cMEDIA_PLAY_AUDIO_TRACK_BUFFER];
		};

		/**
        * @class CPlayVideoTrackBuffer
        * @brief Provides memory for a CTrackBuffer
        */
        class CPlayVideoTrackBuffer: public CTrackBuffer
		{
		public:
			CPlayVideoTrackBuffer() : 
			  CTrackBuffer(
				  cMEDIA_VIDEO_TRACK_BUFFER, 
				  m_abyVideoBufferMemory,
				  cMEDIA_VIDEO_TRACK_BUFFER_MAX_LEVEL_PERCENT,
				  cMEDIA_VIDEO_TRACK_BUFFER_MIN_LEVEL_PERCENT, 
                  cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY ) {};
				
			tOCT_UINT8   m_abyVideoBufferMemory[cMEDIA_VIDEO_TRACK_BUFFER];
		};

        /*-------------------------------------------------------------------------------------
            RECORD BUFFERS
        -------------------------------------------------------------------------------------*/

      	/**
        * @class CRecAudioTrackBuffer
        * @brief Provides memory for a CTrackBuffer
        */
        class CRecAudioTrackBuffer: public CTrackBuffer
		{
		public:
			CRecAudioTrackBuffer() : 
			  CTrackBuffer(
				  cMEDIA_REC_AUDIO_TRACK_BUFFER, 
				  m_abyAudioBufferMemory,
				  cMEDIA_REC_AUDIO_TRACK_BUFFER_MAX_LEVEL_PERCENT,
				  cMEDIA_REC_AUDIO_TRACK_BUFFER_MIN_LEVEL_PERCENT, 
                  cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY ) {};
				
			tOCT_UINT8   m_abyAudioBufferMemory[cMEDIA_REC_AUDIO_TRACK_BUFFER];
		};

		/**
        * @class CRecVideoTrackBuffer
        * @brief Provides memory for a CTrackBuffer
        */
        class CRecVideoTrackBuffer: public CTrackBuffer
		{
		public:
			CRecVideoTrackBuffer() : 
			  CTrackBuffer(
				  cMEDIA_VIDEO_TRACK_BUFFER, 
				  m_abyVideoBufferMemory,
				  cMEDIA_VIDEO_TRACK_BUFFER_MAX_LEVEL_PERCENT,
				  cMEDIA_VIDEO_TRACK_BUFFER_MIN_LEVEL_PERCENT, 
                  cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY ) {};
				
			tOCT_UINT8   m_abyVideoBufferMemory[cMEDIA_VIDEO_TRACK_BUFFER];
		};


	} /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_TRACK_BUFFER_H__ */

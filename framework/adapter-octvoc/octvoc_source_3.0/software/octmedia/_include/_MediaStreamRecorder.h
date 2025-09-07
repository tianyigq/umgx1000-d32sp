/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamRecorder.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSR_H__
#define __OCTMEDIA_FSE_LIB_MSR_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStream.h"


namespace Octasic
{
	namespace Media
	{
        class CMediaStreamEngine;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMediaStreamRecorder
                            
            Description:    Provides methods to perform record operations on
                            media files.
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMediaStreamRecorder : public CMediaStream
        {
            friend class CMediaStreamEngine;

        public:
            //! Destroys a MediaFilePlayer object.
            virtual ~CMediaStreamRecorder();

            /*-------------------------------------------------------------------------------------
	            RECORDER MODIFY
            -------------------------------------------------------------------------------------*/
            //! Set media file to record
            void SetMediaFile(tOCTMEDIA_FSE_RECORDFILE * fi_tMediaFile);

			//! Update stats
			void IncrementUnusedRxPktDropCnt( void )		{ m_ulUnusedRxPktDropCnt++; }
			void IncrementAudioRxFifoFullPktDropCnt( void ) { m_ulAudioRxFifoFullPktDropCnt++; }
			void IncrementVideoRxFifoFullPktDropCnt( void ) { m_ulVideoRxFifoFullPktDropCnt++; }

            /*-------------------------------------------------------------------------------------
	            RECORDER INFO
            -------------------------------------------------------------------------------------*/
            //! Get media file to record
            void GetMediaFile(tOCTMEDIA_FSE_RECORDFILE * fo_tMediaFile);

            /*-------------------------------------------------------------------------------------
	            THREADS PROCESSING
            -------------------------------------------------------------------------------------*/
            //! Write to HD and empty File buffer
            tOCT_UINT32 ProcessFileIO( void );

            //! Read from track buffer and fill the file buffer
            tOCT_UINT32 ProcessPacketIO( void );

            //! Return TRUE is the MSO needs processing time
            bool IsMsoNeedsProcessing( void );

            //! Return TRUE is File IO thread is in transitions state
            bool IsFileIoInTransitionState( void );

            //! Return TRUE is Packet IO thread is in transitions state
            bool IsPacketIoInTransitionState( void );

            //! Return TRUE is the player/recorder needs file IO processing 
            bool IsFileIoSignalRequired( void );

            //! Return TRUE is the player/recorder needs file IO processing 
            bool IsPacketIoSignalRequired( void );

        protected:
            //! Initializes a new instance of the CMediaFileRecorder class
            CMediaStreamRecorder();

        private:

            tOCT_UINT32 AttachParserAndPacketizer( void );

            //! Detach parser and packetizer.
            void DetachParserAndPacketizer(void);

            tOCT_UINT32 SavePkt(    tOCT_UINT8 * f_abyBuffer, 
                                    tOCT_UINT32 f_ulBufferSize,  
                                    tOCTMEDIA_FSE_TRACK_TYPE_ENUM   f_ulTrackType,
                                    tOCTMEDIA_FSE_TRACK_ID          f_ulTrackId     );

            void DepacketizeAndWriteContainer( tOCT_BOOL32 f_bForceEndOfFrame = FALSE );

            //! This is programming a FilIo signaling the next time IsFileIoSignalRequired() is call 
            bool                    m_bFileIoNeedSignaling;     

            //! Media file to record from the Media Stream Recorder (MSR) object.
            tOCTMEDIA_FSE_RECORDFILE      m_tRecordFile;               

            CMsoPacket       *            m_poPacketizerInUse;
            tMEDIA_TYPE                   m_eDataTypeBeingProcessed;

            /* Buffers */
            CFileIoBuffer           m_oFileIoBuffer;
            CRecAudioTrackBuffer    m_aoAudioTrackBuffer[cOCTMEDIA_FSE_AUDIO_MAX_TRACK];
            CRecVideoTrackBuffer    m_oVideoTrackBuffer;

			tOCT_UINT32				m_ulEofStartTimeout;
			tOCT_UINT32				m_ulNbRunDuringTimeout;
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSR_H__ */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamPacket.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_LogService.h"
#include "../_include/_MediaStreamFileParser.h"

using namespace std;

namespace Octasic
{
	namespace Media
	{
        class CTrackBuffer;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoPacket
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoPacket : public CLogService
        {
        public:
            /* Constructor */
            CMsoPacket(
                CTrackBuffer * f_poTrackBuffer, 
                tOCT_BOOL32    f_bResyncChannel);

            /* Destructor */
            virtual ~CMsoPacket(void);

			//! Set parent Media Stream Object (MSO)
			void SetParentMso(CMediaStream * fi_poParentMso) { m_poParentMso = fi_poParentMso; }

            /*-------------------------------------------------------------------------------------
	            INTERFACE
            -------------------------------------------------------------------------------------*/
            //! Get RTP in-band packetization header size
            virtual tOCT_UINT32 GetRtpInbandPacketizationHeaderSize() { return 0; }
            
            //! SetPacketization Parameters
            virtual void SetPacketizationParam(tMEDIA_STREAMER_CONFIG * f_pStreamConfig);

            tOCT_BOOL32 IsPacketOlderThen( CMsoPacket * f_pOlderThenPkt );

            virtual void SignalEndOfFile( void );

            /*-------------------------------------------------------------------------------------
	            PACKETIZATION
            -------------------------------------------------------------------------------------*/
            //! Write packets returns the number of bytes consumed 
            virtual tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                tOCT_BOOL32               f_bChunkComplete = TRUE ) = 0;

            //! Write data left into buffer 
            virtual tOCT_UINT32 EmptyInputBuffers( void ); 

			//! Return if a complete sample have been processed (sample => data for one instant in time)
			virtual tOCT_BOOL32 IsSampleCompleted( void ) { return m_fCompleteSampleAtLastWrite; }

            //! Return if a new sample is been processed (new instant in time )
			virtual tOCT_BOOL32 IsSampleStarting( void ) { return m_fStartingNewSample; }

            //! Verify buffering space is available for a new packet
            virtual tOCT_UINT32 VerifyBufferingSpace(tOCT_BOOL32 fi_bVerifyMaxLevel = TRUE);

            //! Set Timestamp and sending time offset
			virtual void SetTimeStampOffset(tOCT_UINT32 fi_DeltaTimeMs, tOCT_BOOL32 fi_bMsoIsStopped);
			
            
            /*-------------------------------------------------------------------------------------
	            DEPACKETIZATION
            -------------------------------------------------------------------------------------*/
            //! Read the next available packet in the buffer. Return the size of the packet that fallow
            virtual tOCT_UINT32 ReadTrackHeader( void );

            //! Read the next available packet in the buffer. Return the number of bytes read
            virtual tOCT_UINT32 ReadPacket( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor );

            //! Free memory of the previously read pkt
            virtual tOCT_UINT32 ReleasePacket( void );    

            virtual tOCT_UINT32 GetPayloadType( void ) { return m_ulPayloadType; }
        protected:
            //! The timestamp for the next packet
	        tOCT_UINT32			m_ulTimestamp;

            //! This value is always between 0 and 1 and contains the fractionnal timestamp increments not sent
            double              m_dPrecisionLoss;
	        
            //! Audio -> Sampling rate, Video -> Frame per seconds (Fps)
	        tOCT_UINT32			m_ulSamplingRate;
	        //! This is used to increment timestamp
	        tOCT_UINT32			m_ulClockFrequency;
	        //! The size of a single sample of data. This is set to zero if the samples can vary in size.
	        tOCT_UINT32			m_ulSampleSize;

	        //! The payload type 
	        tOCT_UINT32     	m_ulPayloadType;		
	        //! The wanted packet size
	        tOCT_UINT32			m_ulMaxPacketSize;
	        //! Put the marker bit at the end of each sampling chunk (needed for Video media )
	        tOCT_UINT32 		m_fMarkTimestampChanges;

			//! Indicates that the last WritePackets() call, wrote a complete sample (data for one instant in time)
			tOCT_BOOL32         m_fCompleteSampleAtLastWrite;
            tOCT_BOOL32         m_fPreviousValue_CompleteSampleAtLastWrite;
            //! Indicates that a new sample is been processed (new instant in time )
            tOCT_BOOL32         m_fStartingNewSample;
            tOCT_BOOL32         m_fPreviousValue_StartingNewSample;
            
            //! This structure is the packetization/depackization working track header 
            tTRACK_FIFO_HEADER  m_tTrackHeaderPktIf;

            /* Container packet to write or to read */
            CTrackBuffer      * m_poTrackBuffer;

            /* write temporary buffer for incomplete packets*/
            tOCT_UINT32	        m_ulBufferSize;		
            tOCT_UINT8          m_abyPacketBuffer[1600];

			CMediaStream      * m_poParentMso;			// Parent Media Streamer Object (MSO).
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_FILE_H__ */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPacketAudio.cpp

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

#include "../_include/_MediaStreamPacketAudio.h"
#include "../_include/_MediaStreamEngine.h"

#include "../../include/vocallo/octvocnet_pkt.h"

using namespace Octasic::Media;


/******************************  DEBUG INFO  *********************************/


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoAudioPacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoAudioPacket::CMsoAudioPacket(	CTrackBuffer * f_poTrackBuffer, 
									tOCT_UINT32 f_ulPayloadType ) :
	CMsoPacket(f_poTrackBuffer, TRUE )
{ 
	mMEDIA_DEBUG_ASSERT( f_ulPayloadType == cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ALAW || 
						 f_ulPayloadType == cOCTMEDIA_FSE_FILE_TYPE_ENUM_RAW_ULAW );

    m_ulPayloadType         = f_ulPayloadType;		
    m_ulMaxPacketSize       = 160;
    m_ulSampleSize          = 1;
    m_fMarkTimestampChanges = FALSE;

    m_ulBufferSize          = 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      WritePackets
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoAudioPacket::WritePackets(
	tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
    tOCT_BOOL32               f_bChunkComplete) 
{ 
	tOCT_UINT32			           ulProcessedData, ulWriteLength;
    tOCTVOCNET_PKT_DATA_D_HEADER   VocnetDataPktDHeader;
    tOCT_UINT32			           ulActualPktPayloadSize;
	tOCT_UINT32                    ulNbSamples       = (tOCT_UINT32)(m_ulMaxPacketSize / m_ulSampleSize);
    tOCT_UINT32                    ulDataLeftToWrite    = f_pMemDescriptor->ulSize;
    tOCT_UINT32                    ulTotalNbDataToWrite = f_pMemDescriptor->ulSize;
    tOCT_UINT8                   * pbyDataToWrite       = f_pMemDescriptor->pbyBuffer;
    tOCT_UINT8                   * pbyTrackHdr          = (tOCT_UINT8 *)&m_tTrackHeaderPktIf;

	
	mOCTMEDIA_UNREFERENCED_PARAMETER(f_bChunkComplete);

    if(m_ulMaxPacketSize % m_ulSampleSize)
	{
	    return 0;	// Lost of precision 
	}  

	m_fCompleteSampleAtLastWrite = cOCT_FALSE;

    ulProcessedData	= 0;
    while(0 != ulDataLeftToWrite)
    { 
		/* Prepare vocallo data pkt header */
	    memset(&VocnetDataPktDHeader, 0xCD, sizeof(tOCTVOCNET_PKT_DATA_D_HEADER));
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[0] = 0xAAAAAAAA;
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[1] = 0xBBBBBBBB;
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[2] = 0xCCCCCCCC;
	    VocnetDataPktDHeader.ul_Rtp_PktType_Pad_Offset			   = m_ulPayloadType << 22;
        mMEDIA_DEBUG_ASSERT( m_ulPayloadType != cOCTMEDIA_INVALID_PAYLOAD_TYPE );
	    VocnetDataPktDHeader.aulRtp[0]							   = 0xFFFF;
	    VocnetDataPktDHeader.aulRtp[1]							   = m_ulTimestamp;
        VocnetDataPktDHeader.aulRtp[2]							   = 0;

        /* Verify that we have enough data to write a complete packet */
        if((ulDataLeftToWrite + m_ulBufferSize) < m_ulMaxPacketSize)
        {
            /* Append data into buffer */
            memcpy(&m_abyPacketBuffer[m_ulBufferSize],
                   pbyDataToWrite,
                   ulDataLeftToWrite);

            m_ulBufferSize += ulDataLeftToWrite;

            return ulTotalNbDataToWrite;
        }
		else
        {
            ulActualPktPayloadSize = m_ulMaxPacketSize;
        }

        /* There is not enough space into output buffers*/
        if( VerifyBufferingSpace() != cOCTMEDIA_FSE_RC_OK )
        {
            mMEDIA_DEBUG_ASSERT( (ulTotalNbDataToWrite - ulDataLeftToWrite) == ulProcessedData );
            return (ulTotalNbDataToWrite - ulDataLeftToWrite);
        }

        m_ulTimestamp += ulNbSamples;
        m_tTrackHeaderPktIf.usSequence++;
	    m_tTrackHeaderPktIf.ulTimestampUs += (tOCT_UINT32)( 1.0 / m_ulSamplingRate * 1000 * 1000 * ulNbSamples);

	    while(m_tTrackHeaderPktIf.ulTimestampUs >= (1000 * 1000))
	    {
	        m_tTrackHeaderPktIf.ulTimestampUs -= (1000 * 1000);
		    m_tTrackHeaderPktIf.ulTimestampS++;
	    }

        m_tTrackHeaderPktIf.ulSize  = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
        m_tTrackHeaderPktIf.ulSize += ulActualPktPayloadSize;

        mMEDIA_DEBUG_ASSERT(0 != m_tTrackHeaderPktIf.ulSize);

        /* Write tTRACK_FIFO_HEADER */
		{
			ulWriteLength = m_poTrackBuffer->WriteAndCommit(pbyTrackHdr, sizeof(tTRACK_FIFO_HEADER));
			mMEDIA_DEBUG_ASSERT(ulWriteLength == sizeof(tTRACK_FIFO_HEADER));
		}

		/* Reset resyn flag */
        if(m_tTrackHeaderPktIf.bResyncFlag)
		{
            m_tTrackHeaderPktIf.bResyncFlag = FALSE;
		}
    
        /*  Write D Pkt header */
        ulWriteLength = m_poTrackBuffer->WriteAndCommit((tOCT_UINT8 *)&VocnetDataPktDHeader, sizeof(tOCTVOCNET_PKT_DATA_D_HEADER));
        mMEDIA_DEBUG_ASSERT(ulWriteLength == sizeof(tOCTVOCNET_PKT_DATA_D_HEADER));
		
		/* Empty temporary buffer */
        if(m_ulBufferSize)
        {
            ulWriteLength = m_poTrackBuffer->WriteAndCommit(&m_abyPacketBuffer[0], m_ulBufferSize);
            mMEDIA_DEBUG_ASSERT(ulWriteLength == m_ulBufferSize );
       
            ulActualPktPayloadSize -= m_ulBufferSize;
            mMEDIA_DEBUG_ASSERT((m_ulBufferSize + ulActualPktPayloadSize) == m_ulMaxPacketSize);
            m_ulBufferSize = 0;
        }

        /*  Write payload */
        ulWriteLength = m_poTrackBuffer->WriteAndCommit(pbyDataToWrite, ulActualPktPayloadSize );
        ulProcessedData += ulWriteLength;
        mMEDIA_DEBUG_ASSERT(ulWriteLength == ulActualPktPayloadSize );

		/* For an Audio Packet, one packet == one sample */
        m_fCompleteSampleAtLastWrite = cOCT_TRUE;
   

        pbyDataToWrite    += ulActualPktPayloadSize;
        ulDataLeftToWrite -= ulActualPktPayloadSize;

		/* Save data that cannot be written in a packet, into voice temp a buffer */
        if(ulDataLeftToWrite < m_ulMaxPacketSize)
        {
			/* We need to send complete packets:
			 * Write data into buffer for next call
			 */
			memcpy(&m_abyPacketBuffer[0],
				   pbyDataToWrite,
				   ulDataLeftToWrite);

			m_ulBufferSize    = ulDataLeftToWrite;
			ulDataLeftToWrite = 0;
        }

    } /* END while(0 != ulDataLeftToWrite) */

    return ulTotalNbDataToWrite - ulDataLeftToWrite; 
}

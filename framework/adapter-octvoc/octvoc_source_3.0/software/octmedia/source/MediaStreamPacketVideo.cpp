/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPacketVideo.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 38277 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacketVideo.h"
#include "../../include/vocallo/octvocnet_pkt.h"
#include "../_include/_MediaStreamEngine.h"
#include "../../include/vocallo/octvc1_macro.h"

using namespace Octasic::Media;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoVideoPacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoVideoPacket::CMsoVideoPacket(CTrackBuffer * f_poTrackBuffer ) : 
	CMsoPacket(f_poTrackBuffer, TRUE )
{
    m_ulPayloadType         = cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429;		
    m_ulMaxPacketSize       = 1400;
    m_fMarkTimestampChanges = TRUE;

    m_ulSamplingRate        = 15;
    m_ulClockFrequency      = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY;
    m_ulSampleSize          = 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CMsoVideoPacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoVideoPacket::~CMsoVideoPacket() 
{ return; }


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:    WritePackets   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoVideoPacket::WritePackets(
	tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
    tOCT_BOOL32               f_bChunkComplete)
{
	tOCTVOCNET_PKT_DATA_D_HEADER		  VocnetDataPktDHeader;
    tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER	  VideoRfc2429Header;
    tOCT_UINT16                        	* pVideoRfc2429;
    tOCT_UINT32			                  ulActualPktPayloadSize;
    tOCT_BOOL32			                  bMarker              = FALSE;
    tOCT_UINT32                           ulDataLeftToWrite    = f_pMemDescriptor->ulSize;
    tOCT_UINT32                           ulTotalNbDataToWrite = f_pMemDescriptor->ulSize;
    tOCT_UINT8                          * pbyDataToWrite       = f_pMemDescriptor->pbyBuffer;
    tOCT_UINT8                          * pbyTrackHdr          = (tOCT_UINT8 *)&m_tTrackHeaderPktIf;

    mMEDIA_DEBUG_ASSERT(0 != m_ulSamplingRate);

    if( m_fCompleteSampleAtLastWrite )
    {
	    m_fCompleteSampleAtLastWrite = cOCT_FALSE;
        m_fStartingNewSample         = cOCT_TRUE; 
    } else {
        m_fStartingNewSample         = cOCT_FALSE;
    }
    
    while(0 != ulDataLeftToWrite)
    {	
        /* Set Video data */
	    memset(&VocnetDataPktDHeader, 0xAB, sizeof(tOCTVOCNET_PKT_DATA_D_HEADER) );
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[0] = 0xAAAAAAAA;
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[1] = 0xBBBBBBBB;
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[2] = 0xCCCCCCCC;

        VocnetDataPktDHeader.ul_Rtp_PktType_Pad_Offset			   = m_ulPayloadType << 22;
	    VocnetDataPktDHeader.aulRtp[0]							   = 0xFFFF;
	    VocnetDataPktDHeader.aulRtp[1]							   = m_ulTimestamp;
        VocnetDataPktDHeader.aulRtp[2]							   = 0;


		/* Set H.263 RFC 2429 header */
        memset(&VideoRfc2429Header, 0, sizeof(tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER) );
		VideoRfc2429Header.usPictureHeaderLengthBytes		= 0;
		VideoRfc2429Header.usEndPaddingLengthBits			= 0;	
		VideoRfc2429Header.usVideoRedundancyCodingPresent	= 0;
		VideoRfc2429Header.usNeedPayloadPrefix				= 0;
		VideoRfc2429Header.usReserved						= 0;	
		pVideoRfc2429                                       = (tOCT_UINT16 *)(&VideoRfc2429Header);
		
		/* Swap H.263 RFC 2429 header */
		*pVideoRfc2429 = mOCTVC1_SWAP16_IF_LE(*pVideoRfc2429);

        if((ulDataLeftToWrite + m_ulBufferSize) <= m_ulMaxPacketSize)
        {
            ulActualPktPayloadSize = ulDataLeftToWrite + m_ulBufferSize;

            if(f_bChunkComplete)
            {
                VocnetDataPktDHeader.aulRtp[0] |= (1 << 23);
                bMarker                         = TRUE;
				
				/* For a Video Packet, complete sample == a packet with a marker bit */
				m_fCompleteSampleAtLastWrite = cOCT_TRUE;
            }
            else 
            {
                memcpy(&m_abyPacketBuffer[0], 
                       pbyDataToWrite, 
                       ulDataLeftToWrite);

                m_ulBufferSize = ulDataLeftToWrite;

                return ulTotalNbDataToWrite;   
            }
        }
		else
        {
            ulActualPktPayloadSize = m_ulMaxPacketSize;
		}
        
        /* Verify that there is not enough space into output buffers*/
        if( VerifyBufferingSpace() != cOCTVC1_RC_OK )
        {
            return (ulTotalNbDataToWrite - ulDataLeftToWrite);
        }

        /* Update the track info prior to write it into track buffer */
        m_tTrackHeaderPktIf.ulSize  = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
        
        if( m_ulPayloadType == cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429 )
            m_tTrackHeaderPktIf.ulSize += sizeof( tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER);

        m_tTrackHeaderPktIf.ulSize += ulActualPktPayloadSize;

        /* Write tTRACK_FIFO_HEADER */
		{
			/* set marker flag */
			m_tTrackHeaderPktIf.bMarkerFlag = bMarker;

			/* write in video track buffer */
			m_poTrackBuffer->WriteAndCommit(pbyTrackHdr, sizeof(tTRACK_FIFO_HEADER));

			/* reset resynch flag? */
			if(m_tTrackHeaderPktIf.bResyncFlag)
			{
				m_tTrackHeaderPktIf.bResyncFlag = FALSE;
			}
		}

        /*  Write D Pkt header */
        m_poTrackBuffer->WriteAndCommit((tOCT_UINT8 *)&VocnetDataPktDHeader, sizeof( tOCTVOCNET_PKT_DATA_D_HEADER));

        if( m_ulPayloadType == cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429 )
        {
            /*  Write H.263 RFC 2429 header */
            m_poTrackBuffer->WriteAndCommit((tOCT_UINT8*)&VideoRfc2429Header, sizeof( tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER));
        }
        
        if(m_ulBufferSize)
        {
            m_poTrackBuffer->WriteAndCommit(m_abyPacketBuffer, m_ulBufferSize);

            mMEDIA_DEBUG_ASSERT(ulActualPktPayloadSize >= m_ulBufferSize);

            ulActualPktPayloadSize -= m_ulBufferSize;
            m_ulBufferSize          = 0;
        }

        /* Write payload */
        m_poTrackBuffer->WriteAndCommit(pbyDataToWrite, ulActualPktPayloadSize);

        pbyDataToWrite    +=  ulActualPktPayloadSize;
        ulDataLeftToWrite -= ulActualPktPayloadSize;

    } /* END while(0 != ulDataLeftToWrite) */

	/* Is there a marker present? */
    if(bMarker)
    {
        m_ulTimestamp	        	 += (cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY / m_ulSamplingRate);

        m_dPrecisionLoss                    += ((1000.0 * 1000.0) / m_ulSamplingRate);
        m_tTrackHeaderPktIf.ulTimestampUs   += (tOCT_UINT32)m_dPrecisionLoss;
        m_dPrecisionLoss                    -= (tOCT_UINT32)m_dPrecisionLoss;

        while(m_tTrackHeaderPktIf.ulTimestampUs >= (1000 * 1000))
        {
            m_tTrackHeaderPktIf.ulTimestampUs -= (1000 * 1000);
            m_tTrackHeaderPktIf.ulTimestampS++;
        }

    } 

    return (ulTotalNbDataToWrite - ulDataLeftToWrite); 
}

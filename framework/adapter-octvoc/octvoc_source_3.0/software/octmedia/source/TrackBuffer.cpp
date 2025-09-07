/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           TrackBuffer.cpp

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

#include "../_include/_TrackBuffer.h"
#include "../_include/_MediaStreamEngine.h"
#include "../../include/vocallo/octvc1_macro.h"

using namespace Octasic::Media;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CTrackBuffer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CTrackBuffer::CTrackBuffer( 
	const tOCT_UINT32   f_ulBufferSizeBytes, 
	tOCT_UINT8        * f_pbyBuffer, 
	const float         f_flMaxLevelInPercent, 
	const float         f_flMinLevelInPercent,
    tOCT_UINT32         f_ulClockFrequency ) : 
		CCircBuffer( f_ulBufferSizeBytes, f_pbyBuffer, f_flMaxLevelInPercent, f_flMinLevelInPercent),
        m_bTrackHeaderFound( FALSE ),
		m_ulResyncTimeMs(0),
        m_ulClockFrequency(f_ulClockFrequency),
        m_usLastSentSequence(0),
        m_usReceivedPktSequence(0xFFFF),
        m_ulBufferSize(0),
		m_poParentMso(NULL)
{
    m_tTrackHeader.bMarkerFlag = 1;
    return;   
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CTrackBuffer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CTrackBuffer::~CTrackBuffer() 
{
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Flush
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CTrackBuffer::Flush(void)
{
	CCircBuffer::Flush();

	memset(&m_tTrackHeader, 0, sizeof(tTRACK_FIFO_HEADER));

	m_bTrackHeaderFound = FALSE;
	m_ulBufferSize      = 0;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ReadTrackHeader   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CTrackBuffer::ReadTrackHeader( tOCT_BOOL32 * f_pfEndOfFile )
{
    tOCT_SEGMENT_DESCRIPTOR   tSegDesc;
    tTRACK_FIFO_HEADER      * ptTrackHeader;

    if(m_bTrackHeaderFound)
	{
		mMEDIA_DEBUG_ASSERT( m_tTrackHeader.ulSize != 0 );
		if( m_tTrackHeader.ulSize == 0 )
			m_bTrackHeaderFound = FALSE;
        return m_tTrackHeader.ulSize;
	}

    /* No more packets into buffer */
    GetDataSegmentDescriptor(&tSegDesc, sizeof(tTRACK_FIFO_HEADER));
    if(0 == tSegDesc.ulSize)
	{
        return 0;
	}

    /* Track header found */
    if(tSegDesc.ulSize < sizeof(tTRACK_FIFO_HEADER))
    {
        tOCT_UINT32 ulFirstChunk  = tSegDesc.ulSize;
        tOCT_UINT32 ulSecondChunk = sizeof(tTRACK_FIFO_HEADER) - tSegDesc.ulSize;
        
        /* A complete header is contained into buffer. */
        memcpy((tOCT_UINT8 *)&m_tTrackHeader, 
               tSegDesc.pbyBuffer, 
               ulFirstChunk);

        UpdateReadPtr(ulFirstChunk);
        
        GetDataSegmentDescriptor(&tSegDesc, ulSecondChunk);        

        memcpy(((tOCT_UINT8 *)&m_tTrackHeader) + ulFirstChunk, 
               tSegDesc.pbyBuffer, 
               ulSecondChunk);

        UpdateReadPtr(ulSecondChunk);

    }
    else 
    {
        /* A complete header is contained contiguously into buffer. */
        ptTrackHeader = (tTRACK_FIFO_HEADER *)tSegDesc.pbyBuffer;

        m_tTrackHeader = *ptTrackHeader;
     
        UpdateReadPtr(sizeof(tTRACK_FIFO_HEADER));
    }

    if( m_tTrackHeader.ulMagicHeader == mOCT_MAGIC_TAG('E', 'N', 'D', 'F') )
    {
        if( f_pfEndOfFile )
            *f_pfEndOfFile = TRUE;

        return 0;

    }

    if( f_pfEndOfFile )
        *f_pfEndOfFile = FALSE;

    mMEDIA_DEBUG_ASSERT(m_tTrackHeader.ulMagicHeader == mOCT_MAGIC_TAG('T','R','A','C'));

    m_bTrackHeaderFound = TRUE;
    
    if(IsResyncFlag())
    {
        m_ulResyncTimeMs = GetTrackTimeMs();
    }
    return m_tTrackHeader.ulSize;
}
 
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ReadPacket   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CTrackBuffer::ReadPacket()
{
    mMEDIA_DEBUG_ASSERT(m_bTrackHeaderFound == TRUE);
    mMEDIA_DEBUG_ASSERT(m_tTrackHeader.ulSize != 0);
    mMEDIA_DEBUG_ASSERT(m_tTrackHeader.ulMagicHeader == mOCT_MAGIC_TAG('T','R','A','C'));

    if( m_bTrackHeaderFound == FALSE )
        return 0;

    if( m_ulBufferSize )
    {

        mMEDIA_DEBUG_ASSERT( m_tMemoryDescriptor.ulSize == m_ulBufferSize);
        mMEDIA_DEBUG_ASSERT( m_tMemoryDescriptor.pbyBuffer == m_abyPacketBuffer);
        return m_tMemoryDescriptor.ulSize;
        
    }

    /* GetDataSegmentDescriptor will return 0 if not true */
	GetDataSegmentDescriptor( &m_tMemoryDescriptor, m_tTrackHeader.ulSize );
    if(0 == m_tMemoryDescriptor.ulSize)
	{
        return m_tMemoryDescriptor.ulSize;
	}

    /* Packet found */
    if(m_tMemoryDescriptor.ulSize < m_tTrackHeader.ulSize)
    {
        /*We read wrap around, and save the packet into temporary buffer */
        tOCT_UINT32 ulFirstChunk = m_tMemoryDescriptor.ulSize;
        tOCT_UINT32 ulSecondChunk = m_tTrackHeader.ulSize - m_tMemoryDescriptor.ulSize;

        mMEDIA_DEBUG_ASSERT( ulFirstChunk + ulSecondChunk == m_tTrackHeader.ulSize );

        /* A complete header is contained into buffer. */
        memcpy(&m_abyPacketBuffer[0], 
               m_tMemoryDescriptor.pbyBuffer, 
               ulFirstChunk);

        UpdateReadPtr(ulFirstChunk);
        
        GetDataSegmentDescriptor(&m_tMemoryDescriptor, ulSecondChunk);

        memcpy(&m_abyPacketBuffer[ulFirstChunk], 
               m_tMemoryDescriptor.pbyBuffer, 
               ulSecondChunk);

        UpdateReadPtr(ulSecondChunk);

        m_tMemoryDescriptor.pbyBuffer = &m_abyPacketBuffer[0];
        m_tMemoryDescriptor.ulSize    = m_tTrackHeader.ulSize;
        m_ulBufferSize                = m_tTrackHeader.ulSize;
    }
	else
	{
        m_tMemoryDescriptor.ulSize = m_tTrackHeader.ulSize;
    }
   
    mMEDIA_DEBUG_ASSERT(0 != m_tTrackHeader.ulSize);

    return m_tMemoryDescriptor.ulSize;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetPaylaod
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CTrackBuffer::GetPacket( tOCT_SEGMENT_DESCRIPTOR   * f_tMemoryDescriptor )
{
    *f_tMemoryDescriptor = m_tMemoryDescriptor;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ReleasePacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CTrackBuffer::ReleasePacket( void )
{
    m_bTrackHeaderFound = FALSE;
    if(m_tMemoryDescriptor.pbyBuffer != m_abyPacketBuffer)
	{
        UpdateReadPtr(m_tTrackHeader.ulSize);
    } else {
        m_ulBufferSize                  = 0;
    }

    m_tMemoryDescriptor.ulSize      = 0;
    m_tMemoryDescriptor.pbyBuffer   = NULL;

    return cOCTMEDIA_FSE_RC_OK; 
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SendPacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CTrackBuffer::SendPacket( CMediaStreamRemote * fi_pMediaRemote,
                                      tOCT_UINT32          fi_ulDeltaTimestampMs,
									  tFLOW_CONTROL_CTX  * fo_pFlowControl )
{
    tOCT_UINT32	                      ulResult = cOCTMEDIA_FSE_RC_OK;
	tOCT_UINT32						  ulSendRetryCount = 1000;
    tOCTVOCNET_PKT_DATA_D_HEADER	* pVocnetDataPktDHeader;
    tOCTVC1_PKT_API_DATA_SEND_PARMS	  DataPktSend;

    if(NULL == fi_pMediaRemote)
    {
        /* Just drop the packet! No remote!!! */
        ReleasePacket();
        return ulResult;
    }

    /* Calculate the delta Timestamp to add for this buffer */
    tOCT_UINT32 ulRtpTimestamp = (tOCT_UINT32)(fi_ulDeltaTimestampMs * (m_ulClockFrequency/1000.0) );
    if( m_ulClockFrequency == cMEDIA_STREAM_AUDIO_CLOCK_FREQUENCY )
    {
        ulRtpTimestamp += 160;
        ulRtpTimestamp -= (ulRtpTimestamp % 160 );

    } else {

        ulRtpTimestamp += (m_ulClockFrequency/30);
        ulRtpTimestamp -= (ulRtpTimestamp % (m_ulClockFrequency/30) );
    }


	//Sequence will wrap around within the 16 bit container 
    m_usLastSentSequence++; 

	/* Set data packet to send */
    DataPktSend.ulFormat = cOCTVOCNET_PKT_FORMAT_D;
    DataPktSend.ulLength = m_tTrackHeader.ulSize;
    DataPktSend.pData	 = &m_tMemoryDescriptor.pbyBuffer[0];

	/* Set VOCNET packet D header */
    pVocnetDataPktDHeader                                        = (tOCTVOCNET_PKT_DATA_D_HEADER *)DataPktSend.pData;
    
    ulRtpTimestamp += pVocnetDataPktDHeader->aulRtp[1];

	pVocnetDataPktDHeader->ulReserved							 = mOCTVC1_SWAP32_IF_LE(0);
    pVocnetDataPktDHeader->VocNetHeader.hLogicalObj              = fi_pMediaRemote->m_hTerm;
    pVocnetDataPktDHeader->ul_Rtp_PktType_Pad_Offset             = mOCTVC1_SWAP32_IF_LE(pVocnetDataPktDHeader->ul_Rtp_PktType_Pad_Offset);
    pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[0] = mOCTVC1_SWAP32_IF_LE(pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[0]);
    pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[1] = mOCTVC1_SWAP32_IF_LE(pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[1]);
    pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[2] = mOCTVC1_SWAP32_IF_LE(pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[2]);
    pVocnetDataPktDHeader->VocNetHeader.ulDestFifoId             = mOCTVC1_SWAP32_IF_LE(fi_pMediaRemote->m_ulDestFifoId);

	if( fi_pMediaRemote->GetTrackId() & 0x80000000 ){
		pVocnetDataPktDHeader->VocNetHeader.ulLogicalObjPktPort      = mOCTVC1_SWAP32_IF_LE(fi_pMediaRemote->GetTrackId()& 0x7FFFFFF );
	} else {
		pVocnetDataPktDHeader->VocNetHeader.ulLogicalObjPktPort      = mOCTVC1_SWAP32_IF_LE(0);
	}

    pVocnetDataPktDHeader->aulRtp[0] &= 0xFFFF0000; //Keep the informations 
    pVocnetDataPktDHeader->aulRtp[0] += m_usLastSentSequence;
    pVocnetDataPktDHeader->aulRtp[0]                             = mOCTVC1_SWAP32_IF_LE( pVocnetDataPktDHeader->aulRtp[0] );
    pVocnetDataPktDHeader->aulRtp[1]                             = mOCTVC1_SWAP32_IF_LE( ulRtpTimestamp );

    /* Send the packet */
    do {
		ulResult = OctVc1PktApiCnctDataSend((tPOCTVC1_PKT_API_CNCT)fi_pMediaRemote->m_hPktApiCnct, &DataPktSend);

		if (ulResult != 0)
		{
			/* Socket is full. Let's wait a bit before sending more data */
			MediaOsSleepMs(1);
			ulSendRetryCount--;
		}
    } while (ulResult == cOCTVC1_PKT_API_RC_TRANSPORT_ERROR && ulSendRetryCount > 0);

	if( fo_pFlowControl != NULL && ulResult == cOCTVC1_PKT_API_RC_OK )
	{
		fo_pFlowControl->CurrentFrameInfo.ulRtpTimestamp = ulRtpTimestamp;
	}

    /* Release sent packet*/
    ReleasePacket();

    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetTrackTimeMs   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CTrackBuffer::GetTrackTimeMs(void)
{
    tOCT_UINT32 ulTrackTimeMs = 0;

    if(m_bTrackHeaderFound)
    {
        ulTrackTimeMs = m_tTrackHeader.ulTimestampS * 1000 + m_tTrackHeader.ulTimestampUs / 1000;
    }
    else
    {
        mMEDIA_DEBUG_ASSERT(0);
    }

    return ulTrackTimeMs;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsResyncFlagSet   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_BOOL32 CTrackBuffer::IsResyncFlag()
{
    tOCT_BOOL32 bResyncFlag = FALSE;

    if(m_bTrackHeaderFound)
    {
        bResyncFlag = m_tTrackHeader.bResyncFlag;
    }
    else
    {
        mMEDIA_DEBUG_ASSERT(0);
    }

    return bResyncFlag;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ResetResyncFlag   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CTrackBuffer::ResetResyncFlag()
{
    if(m_bTrackHeaderFound)
    {
		if(TRUE == m_tTrackHeader.bResyncFlag)
		{
			m_tTrackHeader.bResyncFlag = FALSE;
		}
		else
		{
			mMEDIA_DEBUG_ASSERT(0);
		}
    }
    else
    {
        mMEDIA_DEBUG_ASSERT(0);
    }
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetTrackResyncOffsetMs   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CTrackBuffer::GetTrackResyncOffsetMs()
{
    tOCT_UINT32 ulOffsetMs;
    tOCT_UINT32 ulTrackTimeMs = GetTrackTimeMs();

    ulOffsetMs = ulTrackTimeMs - m_ulResyncTimeMs;

    return ulOffsetMs;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetParentMso   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CTrackBuffer::SetParentMso(CMediaStream * fi_poParentMso){

    m_poParentMso = fi_poParentMso; 
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPacket.cpp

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

#include "../_include/_MediaStreamPacket.h"
#include "../_include/_MediaStreamEngine.h"

#include "../../include/vocallo/octvocnet_pkt.h"
#include "../../include/vocallo/octvc1_macro.h"

using namespace Octasic::Media;

tOCT_UINT32 g_ulNbOpenPacketizer = 0;
/*--------------------------------------------------------------------------*\
	tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER
\*--------------------------------------------------------------------------*/
typedef struct {

	tOCT_UINT16 usEndPaddingLengthBits:3;			//PEBIT
	tOCT_UINT16 usPictureHeaderLengthBytes:6;		//PLEN
	tOCT_UINT16 usVideoRedundancyCodingPresent:1;	//V, VRC
	tOCT_UINT16 usNeedPayloadPrefix:1;				//P, picture segment packet
	tOCT_UINT16 usReserved:5;						//RR, 5 bits reserved;
	
}tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoPacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacket::CMsoPacket(CTrackBuffer * f_poTrackBuffer, tOCT_BOOL32 f_bResyncChannel) 
{ 
    m_poTrackBuffer              = f_poTrackBuffer; 

    m_dPrecisionLoss             = 0;

	m_tTrackHeaderPktIf.ulMagicHeader = mOCT_MAGIC_TAG('T','R','A','C');

    m_tTrackHeaderPktIf.usSequence           = 0;
    m_tTrackHeaderPktIf.ulTimestampS         = 0;
    m_tTrackHeaderPktIf.ulTimestampUs        = 0;
    m_tTrackHeaderPktIf.bMarkerFlag          = 0;
    m_tTrackHeaderPktIf.bResyncFlag          = f_bResyncChannel;
    m_tTrackHeaderPktIf.ulSize               = 0;
    m_ulTimestamp                            = 0;

    m_ulPayloadType				        = cOCTVOCNET_PKT_D_TYPE_ENUM_TONE;
    m_ulMaxPacketSize			        = 0;
    m_ulSampleSize				        = 1;
    m_fMarkTimestampChanges		        = FALSE;

	m_fCompleteSampleAtLastWrite                 = cOCT_TRUE;
    m_fStartingNewSample                         = cOCT_TRUE;
    m_fPreviousValue_CompleteSampleAtLastWrite   = cOCT_TRUE;
    m_fPreviousValue_StartingNewSample           = cOCT_TRUE;

    m_ulBufferSize				        = 0;

    g_ulNbOpenPacketizer++;
    return;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Destructor
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacket::~CMsoPacket(void)
{
    g_ulNbOpenPacketizer--;
    return;
}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      SetPacketizationParam
*                   
*   Description:    
*
*   Return:        return cOCTMEDIA_FSE_RC_OK if the flush occured correctly 
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacket::EmptyInputBuffers( void )
{
    tOCT_UINT8  byFillingByte = 0;
	tOCT_UINT32 ulBufferSize  = m_ulBufferSize;

    if( m_ulBufferSize == 0 )
        return cOCTMEDIA_FSE_RC_OK;

    switch( m_ulPayloadType )
    {
        case cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW:
        case cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW_VBD:
        case cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW:
        case cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW_VBD:
	        /* Complete the packet by holding the last byte */
            byFillingByte = m_abyPacketBuffer[m_ulBufferSize - 1];
            memset( &m_abyPacketBuffer[m_ulBufferSize-1], 
                    byFillingByte, 
                    sizeof(m_abyPacketBuffer) - m_ulBufferSize + 1 );        
            break;
        default:
            mMEDIA_DEBUG_ASSERT(0);
            m_ulBufferSize = 0;
            return cOCTMEDIA_FSE_RC_OK;
            //Just drop the data
    }

    tOCT_SEGMENT_DESCRIPTOR MemDescriptor;
    tOCT_UINT32 ulWriteSize  = 0;

    MemDescriptor.pbyBuffer  = &m_abyPacketBuffer[0];
    MemDescriptor.ulSize     = m_ulMaxPacketSize;

	/* Temporary buffer is passed through MemDescriptor 
	   Tell the WritePackets method that it is empty
    */
    m_ulBufferSize           = 0;

    /* Write a complete packet with filling */
    ulWriteSize = WritePackets( &MemDescriptor );
    
    if( ulWriteSize == MemDescriptor.ulSize ) 
	{
	    return cOCTMEDIA_FSE_RC_OK; //Flush was done properly
	}

	/* If write packet fails, but back the original buffer size */
	m_ulBufferSize = ulBufferSize;
    return ((tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK);     //Flush was not executed

}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      SetPacketizationParam
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacket::SetPacketizationParam(tMEDIA_STREAMER_CONFIG * f_pStreamConfig)
{
    m_ulSamplingRate   = f_pStreamConfig->ulRate;
    m_ulClockFrequency = f_pStreamConfig->ulClockFrequency;
    m_ulSampleSize     = f_pStreamConfig->ulSampleSize;
    m_ulPayloadType    = f_pStreamConfig->ulPayloadType;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      IsPacketOlderThen
*                   
*   Description:    
*
*   Return:         returns TRUE If the f_pOlderThenPkt parameter has been received after   
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_BOOL32 CMsoPacket::IsPacketOlderThen( CMsoPacket * f_pOlderThenPkt )
{

    tOCT_UINT32 ulPktTime    = m_poTrackBuffer->GetTrackTimeMs();
    tOCT_UINT32 ulPktTimeOld = f_pOlderThenPkt->m_poTrackBuffer->GetTrackTimeMs();

    if( ulPktTime < ulPktTimeOld )
        return cOCT_TRUE;

    return cOCT_FALSE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      SignalEndOfFile
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacket::SignalEndOfFile( void )
{
    tOCT_UINT32 ulWriteSize;
    tTRACK_FIFO_HEADER tTrackHeader; 
    tTrackHeader.ulMagicHeader  = mOCT_MAGIC_TAG('E', 'N', 'D', 'F'); //End of file 
    tTrackHeader.ulSize        = 0;
    tTrackHeader.usSequence    = 0;
    
    tTrackHeader.bSequenceJmp  = FALSE;
    tTrackHeader.bResyncFlag   = FALSE;
    tTrackHeader.bMarkerFlag   = TRUE;

    tTrackHeader.ulTimestampS  = 0;
    tTrackHeader.ulTimestampUs = 0;

    /* write in video track buffer */
    ulWriteSize = m_poTrackBuffer->WriteAndCommit((tOCT_UINT8*)&tTrackHeader, sizeof(tTRACK_FIFO_HEADER));

    mMEDIA_DEBUG_ASSERT( ulWriteSize == sizeof(tTRACK_FIFO_HEADER) );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      VerifyBufferingSpace
*                   
*   Description:    
*
*   Return:         Return cOCTMEDIA_FSE_RC_OK if there is enough space for an ethernet packet
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacket::VerifyBufferingSpace( tOCT_BOOL32 fi_bVerifyLevel)
{
    tOCT_UINT32 ulPacketSize      = 0;
	tOCT_UINT32 ulFreeSizeInBytes = m_poTrackBuffer->GetFreeSizeInBytes();
    
    ulPacketSize += m_ulMaxPacketSize;
    ulPacketSize += sizeof(tTRACK_FIFO_HEADER);
    ulPacketSize += sizeof(tOCTVOCNET_PKT_DATA_D_HEADER);
    ulPacketSize += GetRtpInbandPacketizationHeaderSize();

    if(ulFreeSizeInBytes < ulPacketSize )
        return ((tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK);
	

	if(cOCT_TRUE == fi_bVerifyLevel)
	{
		if((m_poTrackBuffer->IsBufferLevelAboveMaxLevel()))
			return ((tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK);
	}

    return cOCTMEDIA_FSE_RC_OK;
    
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       SetTimeStampOffset
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacket::SetTimeStampOffset(tOCT_UINT32 fi_DeltaTimeMs, tOCT_BOOL32 fi_bMsoIsStopped) 
{
    tOCT_UINT32 ulTimestamp = fi_DeltaTimeMs * (m_ulClockFrequency/1000);
    
    /* Do not change time if the new time is in the past 
	 * (except after a STOP command since all track buffer are flushed) */
    if((m_ulTimestamp > ulTimestamp) && !fi_bMsoIsStopped)
	{
        return;
	}

    m_ulTimestamp                = ulTimestamp;
    m_tTrackHeaderPktIf.ulTimestampS  = 0;
    m_tTrackHeaderPktIf.ulTimestampUs = fi_DeltaTimeMs * 1000;

    while(m_tTrackHeaderPktIf.ulTimestampUs >= (1000 * 1000))
    {
        m_tTrackHeaderPktIf.ulTimestampUs -= (1000 * 1000);
	    m_tTrackHeaderPktIf.ulTimestampS++;
    }     
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      ReadTrackHeader
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacket::ReadTrackHeader( void ) 
{ 
    /* Resynch start and end of frame values. 
     * Those are return in method IsSampleCompleted() and IsSampleStarting()
     */
    m_fCompleteSampleAtLastWrite = m_fPreviousValue_CompleteSampleAtLastWrite;
    m_fStartingNewSample         = m_fPreviousValue_StartingNewSample;
     
    /*  Read the track header from the TrackBuffer. This returns 0 if no packet available
     */
    return m_poTrackBuffer->ReadTrackHeader();
   
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      ReadPacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacket::ReadPacket( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor ) 
{ 
     
    /* Save the previous state of start/end frames */
    m_fPreviousValue_CompleteSampleAtLastWrite    = m_fCompleteSampleAtLastWrite;
    m_fPreviousValue_StartingNewSample            = m_fStartingNewSample;

    /* Read the packet from the trackheader, 
     * If memory is not contiguous, the data is put into a temporary buffer 
     */
    tOCT_UINT32 ulNbBytesRead = m_poTrackBuffer->ReadPacket();
    if( ulNbBytesRead == 0 )
        return 0; //No packets available 

    /* This is returning a CONTIGUOUS memory descriptor that points the packet payload
     */
    m_poTrackBuffer->GetPacket( f_pMemDescriptor );

    /* Anylyze the packet */
    tOCTVOCNET_PKT_DATA_D_HEADER		*	pVocnetPktDataDHeader;
    pVocnetPktDataDHeader	        = ( tOCTVOCNET_PKT_DATA_D_HEADER * ) f_pMemDescriptor->pbyBuffer;

    if( pVocnetPktDataDHeader->VocNetHeader.hLogicalObj.aulHandle[0] != mOCTVC1_SWAP32_IF_LE(cMEDIA_STREAM_ENGINE_MAGIC_HANDLE) )
    {
        mMEDIA_DEBUG_ASSERT(0);
        return f_pMemDescriptor->ulSize; //Internal corruption just drop
    }


    /*Get the payload type */
    m_ulPayloadType    = mOCTVC1_SWAP32_IF_LE( pVocnetPktDataDHeader->ul_Rtp_PktType_Pad_Offset );
    m_ulPayloadType  >>= 22;
    m_ulPayloadType   &= 0x1FF;
		
	if( m_fCompleteSampleAtLastWrite )
    {
        /* If last packet was terminating a sample ( sample: is all data for a given time  ) 
         * then this sample is the beginning of a new of one
         */
	    m_fCompleteSampleAtLastWrite = cOCT_FALSE;
        m_fStartingNewSample         = cOCT_TRUE; 

    } else {

        m_fStartingNewSample         = cOCT_FALSE;
    }

    /*Retrieve the marker bit. The end of a sample is marked  */
    tOCT_UINT32 ulRtp_0 = mOCTVC1_SWAP32_IF_LE(pVocnetPktDataDHeader->aulRtp[0]);
    m_fCompleteSampleAtLastWrite    = ( (ulRtp_0 & (1 << 23)) != 0 );
    

    /* We give only the payload */
    tOCT_UINT32 ulHeaderSize = ( sizeof( tOCTVOCNET_PKT_DATA_D_HEADER ) );
    f_pMemDescriptor->pbyBuffer  += ulHeaderSize;
    f_pMemDescriptor->ulSize     -= ulHeaderSize;
   
    
    /*Data specific processing if necessary */
    switch( m_ulPayloadType )
    {
    
    case cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429:
			{
                tOCT_UINT16 * pUint16			= (tOCT_UINT16 *)f_pMemDescriptor->pbyBuffer;
			    tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER * pVideoRfc2429 = (tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER *)f_pMemDescriptor->pbyBuffer;
				*pUint16		= mOCTVC1_SWAP16_IF_LE( *pUint16 );
				if( pVideoRfc2429->usNeedPayloadPrefix )
				{
					/* The header is erased and used to append the two bytes of Zero */
					*pUint16		= 0x0000;
					pVideoRfc2429	= NULL; 
				}
				else
				{
                    /* We just skip the header that we don't need*/
					f_pMemDescriptor->pbyBuffer	+= sizeof(tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER);
					f_pMemDescriptor->ulSize	-= sizeof(tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER);
				}
			}
        break;
    case cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_U_LAW:
    case cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW:
        m_fCompleteSampleAtLastWrite = TRUE;
        break;
	case cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV:
    case cOCTVOCNET_PKT_D_TYPE_ENUM_MPEG4_RTP_RFC3016:
	case cOCTVOCNET_PKT_D_TYPE_ENUM_H264_RTP_RFC3984:
        break;
    default:
        mMEDIA_DEBUG_ASSERT(0);
    }

    return ulNbBytesRead;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      ReleasePacket
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacket::ReleasePacket( void ) 
{
    /* Commit the */
    m_fPreviousValue_CompleteSampleAtLastWrite    = m_fCompleteSampleAtLastWrite;
    m_fPreviousValue_StartingNewSample            = m_fStartingNewSample;
    /* Free memory and make it available for more packets
     */
    return m_poTrackBuffer->ReleasePacket();
}
    
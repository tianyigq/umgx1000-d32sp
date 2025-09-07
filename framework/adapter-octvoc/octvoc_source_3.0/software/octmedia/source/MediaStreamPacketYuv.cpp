/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPacketYuv.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Class

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 14959 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacketYuv.h"
#include "../../include/vocallo/octvocnet_pkt.h"
#include "../_include/_MediaStreamEngine.h"
#include "../../include/octcodec/octcodec_yuv_extended.h"
#include "../../include/octcodec/octcodec_yuv_extended_swap.h"

using namespace Octasic::Media;

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoPacketYuv
*                   
*   Description:    Create a CMsoPacketYuv object and initialise its data
*
*   Return:         nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacketYuv::CMsoPacketYuv(CTrackBuffer * f_poTrackBuffer, 
                            tOCT_UINT32 f_ulRate2x,
                            tOCT_UINT32 f_ulHeight,
                            tOCT_UINT32 f_ulWidth ,
							tOCT_BOOL32	f_bIsPlayer): 
	CMsoPacket(f_poTrackBuffer, cOCT_TRUE ),
	m_bPacketStart(cOCT_TRUE)	
{
    //! \todo Support 0.5hz increments 
    mMEDIA_DEBUG_ASSERT( f_ulRate2x % 2 == 0 ); 

	m_ulHeightInMb         				= (f_ulHeight + (cYUV_MB_HEIGHT - 1 )) / cYUV_MB_HEIGHT ;
    m_ulWidthInMb       				= (f_ulWidth  + (cYUV_MB_WIDTH  - 1 )) / cYUV_MB_WIDTH  ;
	m_ulNbMbPerFrame   					= m_ulHeightInMb * m_ulWidthInMb;

	m_ulNbCropLeftPixel					= 0;
	m_ulNbCropRightPixel				= (m_ulWidthInMb * cYUV_MB_WIDTH) - f_ulWidth;
	m_ulNbCropTopPixel					= 0;
	m_ulNbCropBottomPixel				= (m_ulHeightInMb * cYUV_MB_HEIGHT) - f_ulHeight;
	m_ulCurrentMbIdx					= 0;

    m_ulMbHorzIdx     					= 0;
	m_ulMbVertIdx     					= 0;
    m_ulNbMbInLastPacket				= (m_ulNbMbPerFrame % cYUV_RAW_NB_MB_PER_PKT) ? (m_ulNbMbPerFrame % cYUV_RAW_NB_MB_PER_PKT) : cYUV_RAW_NB_MB_PER_PKT ;    
    m_ulYOffset							= 0;
	m_ulCbOffset						= (m_ulWidthInMb * m_ulHeightInMb) * (cYUV_MB_WIDTH * cYUV_MB_HEIGHT);
	m_ulCrOffset						= m_ulCbOffset + ((m_ulWidthInMb * m_ulHeightInMb) * (cYUV_BLOCK_WIDTH * cYUV_BLOCK_HEIGHT));
	m_ulFrameBufferSizeInBytes			= (m_ulWidthInMb * m_ulHeightInMb) * cYUV_MB_SIZE;
    m_ulNbMacroBlockInPacket			= 0;
    m_ulClockFrequency					= cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY;
    m_ulPayloadType						= cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV;
	m_bIsPlayer							= f_bIsPlayer;
	m_ulMaxPacketSize			        = 1400;
	
    /* Initialize temporary buffer, in order to send in macroblock tiled, we need to acquire
	   all the Y and U and 1 full macroblock line of V */
	m_bFrameBufferReady					= cOCT_FALSE;
	if(cOCT_TRUE == f_bIsPlayer)
	{
		m_abyFrameBuffer					= new tOCT_UINT8 [m_ulFrameBufferSizeInBytes]; 
	}
	else
	{
		m_abyFrameBuffer					= NULL;
	}
    m_ulNbDataToProcessInBufferInBytes	= 0;

    // 0.5Hz increments ? 
    m_ulSamplingRate					= f_ulRate2x >> 1;
    
    mMEDIA_DEBUG_ASSERT( (m_ulNbMbInLastPacket <= cYUV_RAW_NB_MB_PER_PKT) && (m_ulNbMbInLastPacket != 0)); 
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CMsoPacketYuv
*                   
*   Description:    destroy a CMsoPacketYuv object, delete all created buffer
*	
*   Return:			nothing         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacketYuv::~CMsoPacketYuv() 
{ 
    if( m_abyFrameBuffer )
	{
        delete [] m_abyFrameBuffer;
	}
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:		ReadPacket
*                   
*   Description:    Not supported
*
*   Return:         0
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacketYuv::ReadPacket( tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor ) 
{ 
	tOCT_UINT32 ulNbBytesRead	= 0;  
	tOCT_UINT32 ulRtp_0			= 0;
	tOCT_UINT32 ulHeaderSize	= 0 ;
	/* Save the previous state of start/end frames */
    m_fPreviousValue_CompleteSampleAtLastWrite    = m_fCompleteSampleAtLastWrite;
    m_fPreviousValue_StartingNewSample            = m_fStartingNewSample;

    /* Read the packet from the trackheader, 
     * If memory is not contiguous, the data is put into a temporary buffer 
     */
    ulNbBytesRead = m_poTrackBuffer->ReadPacket();
    if( ulNbBytesRead == 0 )
	{
        return 0; //No packets available 
	}

    /* This is returning a CONTIGUOUS memory descriptor that points the packet paylaod
     */
    m_poTrackBuffer->GetPacket( f_pMemDescriptor );

    /* Anylyze the packet */
    tOCTVOCNET_PKT_DATA_D_HEADER		*	pVocnetPktDataDHeader;
    pVocnetPktDataDHeader	        = ( tOCTVOCNET_PKT_DATA_D_HEADER * ) f_pMemDescriptor->pbyBuffer;

    if( pVocnetPktDataDHeader->VocNetHeader.hLogicalObj.aulHandle[0] != mOCT_SWAP32_IF_LE(cMEDIA_STREAM_ENGINE_MAGIC_HANDLE) )
    {
        mMEDIA_DEBUG_ASSERT(0);
        return f_pMemDescriptor->ulSize; //Internal corruption just drop
    }


    /*Get the payload type */
    m_ulPayloadType    = mOCT_SWAP32_IF_LE( pVocnetPktDataDHeader->ul_Rtp_PktType_Pad_Offset );
    m_ulPayloadType  >>= 22;
    m_ulPayloadType   &= 0x1FF;
		
	if( m_fCompleteSampleAtLastWrite )
    {
        /* If last packet was terminating a sample ( sample: is all data for a given time  ) 
         * then this sample is the beginning of a new of one
         */
	    m_fCompleteSampleAtLastWrite = cOCT_FALSE;
        m_fStartingNewSample         = cOCT_TRUE; 

    } 
	else 
	{
        m_fStartingNewSample         = cOCT_FALSE;
    }

    /*Retrieve the marker bit. The end of a sample is marked  */
    ulRtp_0 = mOCT_SWAP32_IF_LE(pVocnetPktDataDHeader->aulRtp[0]);
    m_fCompleteSampleAtLastWrite    = ( (ulRtp_0 & (1 << 23)) != 0 );
    

    /* We give only the payload */
    ulHeaderSize = ( sizeof( tOCTVOCNET_PKT_DATA_D_HEADER ) );
    f_pMemDescriptor->pbyBuffer  += ulHeaderSize;
    f_pMemDescriptor->ulSize     -= ulHeaderSize;

	/* If we have a yuv extended header , we must skip it, */
	if(m_ulPayloadType == cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED)
	{
		tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER  tYuvExtendedHeader;
		tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER * pYuvExtendedHeader = &tYuvExtendedHeader;

		memcpy(pYuvExtendedHeader,f_pMemDescriptor->pbyBuffer,sizeof(tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER));
		
		mOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER_SWAP(pYuvExtendedHeader);

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
#if 0 
		{
			tOCT_UINT32 ulVersion    = 0;
			tOCT_UINT32 ulNumMb      = 0;
			tOCT_UINT32 ulFirstMbIdx = 0;
			tOCT_UINT32 ulWidth      = 0;
			tOCT_UINT32 ulLeftCrop   = 0;
			tOCT_UINT32 ulRightCrop  = 0;
			tOCT_UINT32 ulHeight     = 0;
			tOCT_UINT32 ulTopCrop    = 0;
			tOCT_UINT32 ulBottomCrop = 0;

			ulVersion    = mOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_RD       (pYuvExtendedHeader);
			ulNumMb      = mOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_RD        (pYuvExtendedHeader);
			ulFirstMbIdx = mOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_RD  (pYuvExtendedHeader);
			ulWidth      = mOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_RD        (pYuvExtendedHeader);
			ulLeftCrop   = mOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_RD   (pYuvExtendedHeader);
			ulRightCrop  = mOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_RD  (pYuvExtendedHeader);
			ulHeight     = mOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_RD      (pYuvExtendedHeader);
			ulTopCrop    = mOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_RD   (pYuvExtendedHeader);
			ulBottomCrop = mOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_RD(pYuvExtendedHeader);
		}
#endif
#endif
		/* We give only the payload */
		ulHeaderSize = ( sizeof( tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER ) );
		f_pMemDescriptor->pbyBuffer  += ulHeaderSize;
		f_pMemDescriptor->ulSize     -= ulHeaderSize;
	}

    return ulNbBytesRead;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:    WritePackets   
*                   
*   Description: Get data from the file I/O buffer, packetize it and send the
*				 packet to the mediastreamer   
*
*   Return:		        
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacketYuv::WritePackets(
	tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
    tOCT_BOOL32               f_bChunkComplete)
{

	tOCT_UINT32								ulDataLeftToWrite						= f_pMemDescriptor->ulSize;
	tOCT_UINT32								ulTotalNbDataToWrite					= f_pMemDescriptor->ulSize;

	tOCT_BOOL32								bMarker									= cOCT_FALSE;
	tOCT_BOOL32								bSetNewHeader							= cOCT_TRUE;
	tOCT_UINT8							  * pbyDataToWrite							= f_pMemDescriptor->pbyBuffer;
    tOCT_UINT8								abyMacroBlockYuv[cYUV_MB_SIZE]	= {0};
    tOCTVOCNET_PKT_DATA_D_HEADER			VocnetDataPktDHeader;
	tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER	tYuvExtendedHeader;

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
	static tOCT_UINT32				ulTotTime								= 0;
	tOCT_UINT32						ulStartTimeUs							= 0;
	tOCT_UINT32						ulEndTimeUs								= 0;
	ulStartTimeUs = MediaOsGetTimeUs();
#endif

	mOCTMEDIA_UNREFERENCED_PARAMETER(f_bChunkComplete);
    mMEDIA_DEBUG_ASSERT(0 != m_ulSamplingRate);

	{
		/* Update sample variable */
		if( m_fCompleteSampleAtLastWrite )
		{
			m_fCompleteSampleAtLastWrite = cOCT_FALSE;
			m_fStartingNewSample         = cOCT_TRUE; 
		} else 
		{
			m_fStartingNewSample         = cOCT_FALSE;
		}	
    }
    

	/* First fill the dynamic buffer with data from the file IO buffer until you got 1 frame*/
	while( (0 != ulDataLeftToWrite) ||( m_bFrameBufferReady == cOCT_TRUE )	) 
	{
		/* Get data from File IO Buffer to local buffer*/
		/* Process all data in memory descriptor */
		if(m_bFrameBufferReady == cOCT_FALSE)
		{
			
			tOCT_UINT32	  ulCopySize			= 0;
			
			/* Acquire the needed part of the frame to performe 1 macroblock line in mb tiled*/
			ulCopySize = m_ulFrameBufferSizeInBytes - m_ulNbDataToProcessInBufferInBytes;
			
			if( ulCopySize > ulDataLeftToWrite  )
			{
			   ulCopySize = ulDataLeftToWrite;
			}
	    	        
			memcpy( (char*)&m_abyFrameBuffer[m_ulNbDataToProcessInBufferInBytes],
					(char*)pbyDataToWrite,
					ulCopySize  ) ;
	                
			ulDataLeftToWrite       -= ulCopySize;
			m_ulNbDataToProcessInBufferInBytes += ulCopySize;
			pbyDataToWrite          += ulCopySize;

			/* If frame is incomplete wait for next chunk */
			if( m_ulNbDataToProcessInBufferInBytes != m_ulFrameBufferSizeInBytes )
			{
				return (ulTotalNbDataToWrite - ulDataLeftToWrite);
			}
			else
			{
				/* All the frame has been read from the file io buffer*/
				m_bFrameBufferReady = cOCT_TRUE;
				m_ulMbVertIdx = 0;
				m_ulMbHorzIdx = 0;
			}

        }

		/* Sent Data from local buffer to Packet Buffer */
		/* When the frame is ready , packetise it, we should have a full frame in the buffer*/
		
		else
		{	    
			/* if the function quit before the end off loop, we want to restart where we were*/
			for(m_ulMbVertIdx = m_ulMbVertIdx; m_ulMbVertIdx < m_ulHeightInMb; m_ulMbVertIdx ++)
			{
				for(m_ulMbHorzIdx = m_ulMbHorzIdx; m_ulMbHorzIdx < m_ulWidthInMb; m_ulMbHorzIdx ++)
				{
					/* Verify that there is not enough space into output buffers*/
					if( VerifyBufferingSpace( cOCT_FALSE ) != cOCTVC1_RC_OK )
					{
						/*The buffer were you place packet is full stop fulling it*/
						return (ulTotalNbDataToWrite - ulDataLeftToWrite);
					}
					/* Put YUV data in Macroblock tiled before sending*/
					GetOneMacroBlocFromPlanarToMbTiled(
						m_abyFrameBuffer,
						abyMacroBlockYuv,
						m_ulMbHorzIdx,
						m_ulMbVertIdx,
						(m_ulWidthInMb * cYUV_MB_WIDTH));
						
					/* We decrease the number of data inbuffer to be Process*/
					m_ulNbDataToProcessInBufferInBytes -= cYUV_MB_SIZE;	
					
					/* If we are processigne the last packet of the frame pull up a flag*/
					bMarker = ( IsLastPacketOfFrame(m_ulMbHorzIdx,m_ulMbVertIdx) && 
								m_ulNbDataToProcessInBufferInBytes <= cYUV_DATA_SIZE);
					
					/* Create a new packet and send it went it is done*/
					CreateAndSendPacket(
						&VocnetDataPktDHeader,
						&tYuvExtendedHeader,
						abyMacroBlockYuv,
						bMarker,
						bSetNewHeader);
					
					bSetNewHeader = cOCT_FALSE;
					m_ulCurrentMbIdx ++;
				}/* END for(m_ulMbHorzIdx = m_ulMbHorzIdx; m_ulMbHorzIdx < m_ulNbMbPerLine; m_ulMbHorzIdx ++) */
				
				/* Once we finish a line, we need to reststart a new one*/        
				m_ulMbHorzIdx	= 0;
				
			}/* END  (m_ulMbVertIdx = m_ulMbVertIdx; m_ulMbVertIdx < m_ulNbMbPerColl; m_ulMbVertIdx ++)*/
			
			/*If we finish a frame the index must be reset*/
			m_ulMbHorzIdx		= 0;
			m_ulMbVertIdx		= 0;
			m_ulCurrentMbIdx	= 0;
			bSetNewHeader					 = cOCT_TRUE; // new frame , new timestamp, new header

			/* Make sure it is zero*/
			m_ulNbDataToProcessInBufferInBytes = 0;

			/* All the buffer has been sent to mediastreamer*/
			m_bFrameBufferReady = cOCT_FALSE;
			
		}/* END (m_bFrameBufferReady == cOCT_TRUE) */
		
	}/* END (0 != ulDataLeftToWrite) */


#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
	ulEndTimeUs = MediaOsGetTimeUs();
	ulTotTime  += ulEndTimeUs - ulStartTimeUs;
		
    /* Is there a marker present? */
    if(bMarker)
    {

		Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
    		"MSO type: Player | CMsoPacketYuv::WritePackets - YUV Tilling: %.3fms ",
		    ulTotTime/1000.0f);
		ulTotTime = 0;
	} 

	Log(eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY,
    	"MSO type: Player | YUV buffer | Level = %d/%d\n",
	    m_ulNbDataToProcessInBufferInBytes, m_ulBufferSize);
	
#endif   

    return (ulTotalNbDataToWrite - ulDataLeftToWrite);

}
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:      EmptyInputBuffers
*                   
*   Description:    
*
*   Return:        return cMEDIA_API_RC_OK if the flush occured correctly 
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacketYuv::EmptyInputBuffers( void )
{
    tOCT_SEGMENT_DESCRIPTOR MemDescriptor;

    if( m_ulNbDataToProcessInBufferInBytes == 0 )
        return cOCTVC1_RC_OK;

    MemDescriptor.pbyBuffer  = NULL;
    MemDescriptor.ulSize     = 0;

    /* Write a complete packet with filling */
	WritePackets( &MemDescriptor );
    
    if(m_ulNbDataToProcessInBufferInBytes == 0)
        return cOCTVC1_RC_OK;	//Flush was done properly

    return ((tOCT_UINT32)~cOCTMEDIA_FSE_RC_OK);		//The file is not totaly send yet

}
/*###########################################################################*\
                               PRIVATE FUNCTION
\*###########################################################################*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetOneMacroBlocFromPlanarToMbTiled
*                   
*   Description:    this function get data from a planar frame buffer and set 
*					the specified macrobloc in an output buffer. 
*
*   Return:         nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacketYuv::GetOneMacroBlocFromPlanarToMbTiled(
	tOCT_UINT8  * fi_src,	
	tOCT_UINT8  * fio_dst, 
	tOCT_UINT32   fi_MbHorzIndex, 
	tOCT_UINT32   fi_MbVertIndex,
	tOCT_UINT32   fi_FrameWidth)
{
	tOCT_UINT32 iMbTilePos	= 0;
	tOCT_UINT32 iMemoryPos	= 0;
    tOCT_UINT32 iVertIdx	= 0;	
    tOCT_UINT32 iHorzIdx	= 0;
    
	
	mMEDIA_DEBUG_ASSERT( fi_MbHorzIndex < m_ulWidthInMb  );
	mMEDIA_DEBUG_ASSERT( fi_MbVertIndex < m_ulHeightInMb );
	
	/*Get the Luma part of the macrobloc*/
	for( iVertIdx = 0;  iVertIdx < cYUV_MB_HEIGHT ; iVertIdx++ )
	{
		for(iHorzIdx = 0;  iHorzIdx < cYUV_MB_WIDTH ; iHorzIdx++)
		{
			/*Get the position where to get and place the pixel*/
			iMemoryPos = ((fi_MbHorzIndex + (fi_MbVertIndex * fi_FrameWidth)) * cYUV_MB_WIDTH) + (iVertIdx * fi_FrameWidth) + (iHorzIdx);
			iMbTilePos = iHorzIdx + iVertIdx * cYUV_MB_WIDTH;

			fio_dst[cINDEX_Y  + iMbTilePos]= fi_src[iMemoryPos + m_ulYOffset  ];
		}

	}
	/*Get the chroma part of the macrobloc*/
	for( iVertIdx = 0;  iVertIdx < cYUV_BLOCK_HEIGHT ; iVertIdx++ )
	{
		for(iHorzIdx = 0;  iHorzIdx < cYUV_BLOCK_WIDTH ; iHorzIdx++)
		{
			/*Get the position where to get and place the pixel*/
			iMemoryPos = ((fi_MbHorzIndex + (fi_MbVertIndex * fi_FrameWidth>>1)) * cYUV_BLOCK_WIDTH)+ (iVertIdx * fi_FrameWidth>>1) + (iHorzIdx);
			iMbTilePos = iHorzIdx + (iVertIdx*cYUV_BLOCK_WIDTH);

			fio_dst[cINDEX_Cb + iMbTilePos]= fi_src[iMemoryPos + m_ulCbOffset ];
			fio_dst[cINDEX_Cr + iMbTilePos]= fi_src[iMemoryPos + m_ulCrOffset ];
		}

	}
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsLastPacketOfFrame
*                   
*   Description:    verifig if the current macrobloc is one of the last packet
*
*   Return:			cOCT_TRUE	: It is a macrobloc of the last packet
*					cOCT_FALSE	: It is not a macrobloc of the last packet       
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacketYuv::IsLastPacketOfFrame(	
	tOCT_UINT32   fi_ulMbHorzIndex, 
	tOCT_UINT32   fi_ulMbVertIndex
	)
{
	/*Evaluate the current macrobloc*/
	tOCT_UINT32 ulCurMbIdx = fi_ulMbHorzIndex + (fi_ulMbVertIndex * m_ulWidthInMb);
	
	/*If we are doing the 3 last macro block of a frame, we do the last packet of the frame*/
	if((ulCurMbIdx + m_ulNbMbInLastPacket) >= m_ulNbMbPerFrame)
		return cOCT_TRUE;
	else
		return cOCT_FALSE;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CreateAndSendPacket
*                   
*   Description:    Set all the information about the file in a packet and send
*					it when it is completed
*
*   Return:         nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CMsoPacketYuv::CreateAndSendPacket(
	tOCTVOCNET_PKT_DATA_D_HEADER			* pVocnetDataPktDHeader,
	tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER	* pYuvExtendedPktHeader,
	tOCT_UINT8								* fi_pbyMacroBlockYuv,
	tOCT_BOOL32								  fi_bMarker,
	tOCT_BOOL32								  fi_bSetHeader)
{
	/* If needed set packet header information*/
	if(fi_bSetHeader)
	{
		/* Set Pkt header information */
		memset(pVocnetDataPktDHeader, 0x00, sizeof(tOCTVOCNET_PKT_DATA_D_HEADER) );
		pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[0] = 0xAAAAAAAA;
		pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[1] = 0xBBBBBBBB;
		pVocnetDataPktDHeader->VocNetHeader.hLogicalObj.aulHandle[2] = 0xCCCCCCCC;

		pVocnetDataPktDHeader->ul_Rtp_PktType_Pad_Offset			   = m_ulPayloadType << 22;
		pVocnetDataPktDHeader->aulRtp[0]							   = 0x0;
		pVocnetDataPktDHeader->aulRtp[1]							   = m_ulTimestamp;
		pVocnetDataPktDHeader->aulRtp[2]							   = 0;

		/* Prepare Yuv extended header */
		memset(pYuvExtendedPktHeader, 0x00, sizeof(tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER) );
		
		mOCTCODEC_YUV_EXTENDED_CONTROL_VERSION_WR       ( pYuvExtendedPktHeader, 0 );

		mOCTCODEC_YUV_EXTENDED_WIDTH_MB_WIDTH_WR        ( pYuvExtendedPktHeader, this->m_ulWidthInMb			);
		mOCTCODEC_YUV_EXTENDED_WIDTH_RIGHT_CROPPING_WR  ( pYuvExtendedPktHeader, this->m_ulNbCropRightPixel	);
		mOCTCODEC_YUV_EXTENDED_WIDTH_LEFT_CROPPING_WR   ( pYuvExtendedPktHeader, this->m_ulNbCropLeftPixel	);
		
		mOCTCODEC_YUV_EXTENDED_HEIGHT_MB_HEIGHT_WR		 ( pYuvExtendedPktHeader, this->m_ulHeightInMb			); 
		mOCTCODEC_YUV_EXTENDED_HEIGHT_TOP_CROPPING_WR	 ( pYuvExtendedPktHeader, this->m_ulNbCropTopPixel		);
		mOCTCODEC_YUV_EXTENDED_HEIGHT_BOTTOM_CROPPING_WR ( pYuvExtendedPktHeader, this->m_ulNbCropBottomPixel	);
		
		/* Update the track info prior to write it into track buffer */
		m_tTrackHeaderPktIf.ulSize  = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
		m_tTrackHeaderPktIf.ulSize += sizeof( tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER);
		m_tTrackHeaderPktIf.ulSize += cYUV_DATA_SIZE;
    }
	
	/*If a new packet start, write header*/
	if(  m_bPacketStart )
	{
		/* Update First Macroblock in packet*/
		mOCTCODEC_YUV_EXTENDED_CONTROL_FIRST_MB_IDX_WR( pYuvExtendedPktHeader, m_ulCurrentMbIdx		); 
		mOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_WR     ( pYuvExtendedPktHeader, cYUV_RAW_NB_MB_PER_PKT	);

		/*Is this the last packet of the frame ?*/
		if(fi_bMarker)
		{
			/*Set the marker byte*/
			pVocnetDataPktDHeader->aulRtp[0] |= (1 << 23);

			/* For a Video Packet, complete sample == a packet with a marker bit */
			m_fCompleteSampleAtLastWrite	= cOCT_TRUE;

			mOCTCODEC_YUV_EXTENDED_CONTROL_NUM_MB_WR( pYuvExtendedPktHeader, m_ulNbMbInLastPacket );

			/* Update the track info prior to write it into track buffer */
			m_tTrackHeaderPktIf.ulSize  = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
			m_tTrackHeaderPktIf.ulSize += sizeof( tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER);
			m_tTrackHeaderPktIf.ulSize += (m_ulNbMbInLastPacket * cYUV_MB_SIZE);
		}
		else
		{
			/*Clear the marker byte*/
			pVocnetDataPktDHeader->aulRtp[0] &= ~(1 << 23);

			/* For a Video Packet, complete sample == a packet with a marker bit */
			m_fCompleteSampleAtLastWrite	= cOCT_FALSE;
		}

		/* Write tTRACK_FIFO_HEADER */
		{
			/* set marker flag */
			m_tTrackHeaderPktIf.bMarkerFlag = fi_bMarker;

			/* write in video track buffer */
			m_poTrackBuffer->WriteAndCommit((tOCT_UINT8*)&m_tTrackHeaderPktIf, sizeof(tTRACK_FIFO_HEADER));

			/* Reset resynch flag? */
			if(m_tTrackHeaderPktIf.bResyncFlag)
			{
				m_tTrackHeaderPktIf.bResyncFlag = FALSE;
			}

			/*  Write D Pkt header */
			m_poTrackBuffer->WriteAndCommit((tOCT_UINT8 *)pVocnetDataPktDHeader, sizeof( tOCTVOCNET_PKT_DATA_D_HEADER));
			
			/*  Swap and Write Yuv packet Header header */
			{
				tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER  tYuvExtendedHeader;

				memcpy(&tYuvExtendedHeader,pYuvExtendedPktHeader,sizeof(tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER));
		
				mOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER_SWAP(&tYuvExtendedHeader);
				
				m_poTrackBuffer->WriteAndCommit((tOCT_UINT8 *)(&tYuvExtendedHeader), sizeof( tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER));
			}
		}
	}

	/*Write Macrobloc and commit it if it is the end of the packet, update timstamp*/
	m_poTrackBuffer->Write( fi_pbyMacroBlockYuv, cYUV_MB_SIZE);	
	m_ulNbMacroBlockInPacket ++;
	
	if( ( m_ulNbMacroBlockInPacket == cYUV_RAW_NB_MB_PER_PKT) ||
	    ( ( m_ulNbMacroBlockInPacket == m_ulNbMbInLastPacket ) && ( fi_bMarker == cOCT_TRUE)))
	{
		/*Packet ready, commit it*/
		m_poTrackBuffer->CommitWritePtr( m_ulNbMacroBlockInPacket * cYUV_MB_SIZE );
		
		/*Next Macroblock will be te first of a packet*/
		m_bPacketStart = cOCT_TRUE;
		
		/* Is there a marker present? When the frame has been fully packetised, update timestamp */
		if(fi_bMarker)
		{
		
			/* End of image increase timestamp for next image*/
			m_ulTimestamp	        	        += (cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY / m_ulSamplingRate);

			/* To avoid drifting, keep presision lost */
			m_dPrecisionLoss                    += ((1000.0 * 1000.0) / m_ulSamplingRate);
			m_tTrackHeaderPktIf.ulTimestampUs   += (tOCT_UINT32)m_dPrecisionLoss;
			m_dPrecisionLoss                    -= (tOCT_UINT32)m_dPrecisionLoss;

			/* Increase pkt inferface track header */
			while(m_tTrackHeaderPktIf.ulTimestampUs >= (1000 * 1000))
			{
				m_tTrackHeaderPktIf.ulTimestampUs -= (1000 * 1000);
				m_tTrackHeaderPktIf.ulTimestampS++;
			}
		} 
		
		m_ulNbMacroBlockInPacket = 0;

	}
	else
	{
		/*if it is not the last macrobloc of the packet, next packet it is not a packet start*/
		m_bPacketStart = cOCT_FALSE;
	}
}

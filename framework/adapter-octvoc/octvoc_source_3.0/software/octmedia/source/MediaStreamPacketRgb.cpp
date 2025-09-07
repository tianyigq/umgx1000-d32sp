/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           MediaStreamPacketRgb.cpp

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

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacketRgb.h"
#include "../../include/vocallo/octvocnet_pkt.h"
#include "../_include/_MediaStreamEngine.h"

using namespace Octasic::Media;


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMsoPacketRgb
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacketRgb::CMsoPacketRgb(   CTrackBuffer * f_poTrackBuffer, 
                                tOCT_UINT32 f_ulRate2x,
                                tOCT_UINT32 f_ulHeight,
                                tOCT_UINT32 f_ulWidth ) : 
	CMsoPacket(f_poTrackBuffer, TRUE ),
    m_fPacketStart(true),
    m_fPacketEnd(false),
    m_fGetMacroBlock (true),
    m_eSaveState( eRGB_MB_SAVE_COMPLETE_MB )
{
    //! \todo Support any size of RGB
    mMEDIA_DEBUG_ASSERT( (f_ulWidth % 16) == 0 );
    mMEDIA_DEBUG_ASSERT( (f_ulHeight % 16) == 0 );
    //! \todo Support 0.5hz increments 
    mMEDIA_DEBUG_ASSERT( f_ulRate2x % 2 == 0 );

    m_ulHeight          = f_ulHeight;
    m_ulWidth           = f_ulWidth;
    m_ulNbMbPerLine     = (m_ulWidth >> 4) + ((m_ulWidth % 16) != 0); 
    m_ulMbIdx           = 0;
    
    m_ulMaxPacketSize   = RGB_MACROBLOCK_SIZE;
    m_ulClockFrequency  = cMEDIA_STREAM_VIDEO_CLOCK_FREQUENCY;
    m_ulPayloadType     = cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_RGB;
    m_IsMultipleOf3Mb	= (0 == ((m_ulWidth >> 4)*(m_ulHeight >> 4))%3);
    /* Initialize temporary buffer */
    m_ulMBLineBufferSizeBytes   = 16 * m_ulWidth * 3;
    m_abyMacroblockLine         = new tOCT_UINT8 [m_ulMBLineBufferSizeBytes]; 
    m_ulNbDataInBufferBytes     = 0;
	m_ulDataSizeInPacketInBits	= 0;
    // 0.5Hz increments ? 
    m_ulSamplingRate    = f_ulRate2x << 1;

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CMsoPacketRgb
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CMsoPacketRgb::~CMsoPacketRgb() 
{ 
    if( m_abyMacroblockLine )
        delete [] m_abyMacroblockLine;
    
    return;

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:    WritePackets   
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CMsoPacketRgb::WritePackets(
	tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
    tOCT_BOOL32               f_bChunkComplete)
{
    tOCTVOCNET_PKT_DATA_D_HEADER		 VocnetDataPktDHeader;
    tOCT_UINT8                           MacroBlockRgb[3][16][16];
    tOCT_UINT8                      *    pMacroBlocDataSource   = NULL;
    tOCT_UINT32                          ulSizeMacroBlockToSave = 0;
   
    tOCT_BOOL32			                 bMarker              = FALSE;
    tOCT_UINT32                          ulDataLeftToWrite    = f_pMemDescriptor->ulSize;
    tOCT_UINT32                          ulTotalNbDataToWrite = f_pMemDescriptor->ulSize;
    tOCT_UINT32                          ulCopySize           = 0;
    tOCT_UINT8                          * pbyDataToWrite      = f_pMemDescriptor->pbyBuffer;
	tOCT_BOOL32							 bIncompleteMb		  = cOCT_TRUE;

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
	static tOCT_UINT32 ulTotTime = 0;
	tOCT_UINT32 ulStartTimeUs, ulEndTimeUs;
	ulStartTimeUs = MediaOsGetTimeUs();
#endif

    mMEDIA_DEBUG_ASSERT(0 != m_ulSamplingRate);

    if( m_fCompleteSampleAtLastWrite )
    {
	    m_fCompleteSampleAtLastWrite = cOCT_FALSE;
        m_fStartingNewSample         = cOCT_TRUE; 
    } else {
        m_fStartingNewSample         = cOCT_FALSE;
    }

    /* Process all data in memory descriptor */
    while(0 != ulDataLeftToWrite)
    {	
        /* Acquire one macroblock line */
        ulCopySize = m_ulMBLineBufferSizeBytes - m_ulNbDataInBufferBytes;
        if( ulCopySize > ulDataLeftToWrite  )
        {
           ulCopySize = ulDataLeftToWrite;
        }

        memcpy( (char*)&m_abyMacroblockLine[m_ulNbDataInBufferBytes],
                (char*)pbyDataToWrite,
                ulCopySize  ) ;

        ulDataLeftToWrite       -= ulCopySize;
        m_ulNbDataInBufferBytes += ulCopySize;
		pbyDataToWrite          += ulCopySize;
     

        /* If macroblack line is incomplete wait for next chunk */
        if( m_ulNbDataInBufferBytes != m_ulMBLineBufferSizeBytes )
        {
			Log(eLOG_MSO_ERROR_RGB_DEBUG,
				"MSO type: Player | RGB | Incomplete MB line = %d/%d (ulDataLeftToWrite = %d) ",
				m_ulNbDataInBufferBytes, 
				m_ulMBLineBufferSizeBytes, 
				ulDataLeftToWrite );

            return (ulTotalNbDataToWrite - ulDataLeftToWrite);
        }
      
        
        /* Set Pkt header information */
	    memset(&VocnetDataPktDHeader, 0xAB, sizeof(tOCTVOCNET_PKT_DATA_D_HEADER) );
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[0] = 0xAAAAAAAA;
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[1] = 0xBBBBBBBB;
        VocnetDataPktDHeader.VocNetHeader.hLogicalObj.aulHandle[2] = 0xCCCCCCCC;

        VocnetDataPktDHeader.ul_Rtp_PktType_Pad_Offset			   = m_ulPayloadType << 22;
	    VocnetDataPktDHeader.aulRtp[0]							   = 0x0;
	    VocnetDataPktDHeader.aulRtp[1]							   = m_ulTimestamp;
        VocnetDataPktDHeader.aulRtp[2]							   = 0;

        /* Update the track info prior to write it into track buffer */
        m_tTrackHeaderPktIf.ulSize  = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
        m_tTrackHeaderPktIf.ulSize += RGB_DATA_SIZE;

        /* Put RGB data Macroblock tiled before sending data */
        tOCT_UINT32 iMbTileIdx;
        tOCT_UINT32 iVertIdx;
        tOCT_UINT32 iHorzIdx;
        while( m_ulMbIdx < m_ulNbMbPerLine || cOCT_TRUE == bIncompleteMb)
        {
             /* Verify that there is not enough space into output buffers*/
            if( VerifyBufferingSpace( cOCT_FALSE ) != cOCTVC1_RC_OK )
            {
				Log(eLOG_MSO_ERROR_RGB_DEBUG,
    				"MSO type: Player | RGB | ulTotalNbDataToWrite - ulDataLeftToWrite = %d - %d = %d ",
					ulTotalNbDataToWrite , 
					ulDataLeftToWrite, 
					ulTotalNbDataToWrite - ulDataLeftToWrite );

				if( m_fGetMacroBlock == cOCT_FALSE )
				{
					m_fGetMacroBlock = cOCT_TRUE;
					m_ulMbIdx--;
				}

				return (ulTotalNbDataToWrite - ulDataLeftToWrite);
            }

            if( m_fGetMacroBlock  )
            {
				Log(eLOG_MSO_ERROR_RGB_DEBUG,
    				"MSO type: Player | RGB | Getting MB %d in MB lines buffer", m_ulMbIdx );
  
                for(  iVertIdx = 0;  iVertIdx < 16 ; iVertIdx++ )
                {
                    for(  iHorzIdx = 0;  iHorzIdx < 16 ; iHorzIdx++ )
                    {
                        iMbTileIdx = iVertIdx * m_ulWidth * 3 + m_ulMbIdx*16*3 + iHorzIdx*3;
                       
                        MacroBlockRgb[cINDEX_R][iVertIdx][iHorzIdx] = m_abyMacroblockLine[iMbTileIdx + cINDEX_R ];
                        MacroBlockRgb[cINDEX_G][iVertIdx][iHorzIdx] = m_abyMacroblockLine[iMbTileIdx + cINDEX_G ];
                        MacroBlockRgb[cINDEX_B][iVertIdx][iHorzIdx] = m_abyMacroblockLine[iMbTileIdx + cINDEX_B ];
                    }
                }
                 m_ulMbIdx++;
            }

            if(  m_fPacketStart )
            {
				tOCT_BOOL32	bIsLastPart;
				Log(eLOG_MSO_ERROR_RGB_DEBUG,
					"MSO type: Player | RGB | Writing PKT header ( TS: 0x%08X )", VocnetDataPktDHeader.aulRtp[1] );

				bIsLastPart =  (cOCT_TRUE == m_IsMultipleOf3Mb) ? ((m_ulMbIdx+1) >= m_ulNbMbPerLine) : ((m_ulMbIdx) >= m_ulNbMbPerLine);

                /*Is this the last packet */
                if( (f_bChunkComplete	== cOCT_TRUE	) &&
                    (ulDataLeftToWrite	== 0			) &&
                    (bIsLastPart		== cOCT_TRUE	))
                {
					unsigned long ulLastPartSize	 = (eRGB_MB_SAVE_COMPLETE_MB == m_eSaveState)? RGB_MACROBLOCK_SIZE : RGB_MACROBLOCK_SIZE >> 1;
					VocnetDataPktDHeader.aulRtp[0]  |= (1 << 23);
                    bMarker                          = cOCT_TRUE;

                    /* For a Video Packet, complete sample == a packet with a marker bit */
				    m_fCompleteSampleAtLastWrite	 = cOCT_TRUE;

					/* Update the track info prior to write it into track buffer */
					m_tTrackHeaderPktIf.ulSize		 = sizeof( tOCTVOCNET_PKT_DATA_D_HEADER);
					if(cOCT_TRUE == m_IsMultipleOf3Mb)
					{
						m_tTrackHeaderPktIf.ulSize		+= RGB_DATA_SIZE;
					}
					else
					{
						m_tTrackHeaderPktIf.ulSize		+= (m_ulDataSizeInPacketInBits + ulLastPartSize);
					}

                }                

                /* Write the  tTRACK_FIFO_HEADER */
	            {
		            /* set marker flag */
		            m_tTrackHeaderPktIf.bMarkerFlag = bMarker;

		            /* write in video track buffer */
		            m_poTrackBuffer->WriteAndCommit((tOCT_UINT8*)&m_tTrackHeaderPktIf, sizeof(tTRACK_FIFO_HEADER));

		            /* Reset resynch flag? */
		            if(m_tTrackHeaderPktIf.bResyncFlag)
		            {
			            m_tTrackHeaderPktIf.bResyncFlag = cOCT_FALSE;
		            }
                    
                    /*  Write D Pkt header */
                    m_poTrackBuffer->WriteAndCommit((tOCT_UINT8 *)&VocnetDataPktDHeader, sizeof( tOCTVOCNET_PKT_DATA_D_HEADER));

	            }
            }

            switch( m_eSaveState )
            {
            case eRGB_MB_SAVE_FIRST_HALF:

				Log(eLOG_MSO_ERROR_RGB_DEBUG,
    				"MSO type: Player | RGB | eRGB_MB_SAVE_FIRST_HALF" );

                pMacroBlocDataSource   		= &MacroBlockRgb[0][0][0];
                ulSizeMacroBlockToSave 		= sizeof(MacroBlockRgb)/2;
                m_eSaveState           		= eRGB_MB_SAVE_SECOND_HALF;
                m_poTrackBuffer->Write( pMacroBlocDataSource, ulSizeMacroBlockToSave );
				bIncompleteMb				= cOCT_TRUE;
                m_fGetMacroBlock			= cOCT_FALSE;
                break;

            case eRGB_MB_SAVE_COMPLETE_MB:
				Log(eLOG_MSO_ERROR_RGB_DEBUG,
    				"MSO type: Player | RGB | eRGB_MB_SAVE_COMPLETE_MB" );

                pMacroBlocDataSource		= &MacroBlockRgb[0][0][0];
                ulSizeMacroBlockToSave		= sizeof(MacroBlockRgb);
				m_eSaveState				= ( m_fPacketStart == cOCT_TRUE )? eRGB_MB_SAVE_FIRST_HALF : m_eSaveState;
                m_poTrackBuffer->Write( pMacroBlocDataSource, ulSizeMacroBlockToSave );
                m_fGetMacroBlock			= cOCT_TRUE;
                bIncompleteMb				= cOCT_FALSE;
                break;

            case eRGB_MB_SAVE_SECOND_HALF:
				Log(eLOG_MSO_ERROR_RGB_DEBUG,
    				"MSO type: Player | RGB | eRGB_MB_SAVE_SECOND_HALF" );

                ulSizeMacroBlockToSave = sizeof(MacroBlockRgb)/2;
                pMacroBlocDataSource   = &MacroBlockRgb[0][0][0];
                pMacroBlocDataSource  += ulSizeMacroBlockToSave;
                m_eSaveState           = eRGB_MB_SAVE_COMPLETE_MB;
                m_poTrackBuffer->Write( pMacroBlocDataSource, ulSizeMacroBlockToSave );
                m_fGetMacroBlock          = cOCT_TRUE;
				bIncompleteMb			  = cOCT_FALSE;
                break;
            }

			/* add the data size to write in the packet, if the picture is not a multiple of 3 macrobloc, 
			   the last packet could be lower than 1152 and it could be a packet start*/
			m_ulDataSizeInPacketInBits	+= ulSizeMacroBlockToSave;
            if(cOCT_FALSE == m_fPacketStart || (cOCT_TRUE == bMarker && cOCT_FALSE == m_IsMultipleOf3Mb))
            {
				Log(eLOG_MSO_ERROR_RGB_DEBUG,
					"MSO type: Player | RGB | Commit payload" );


				m_poTrackBuffer->CommitWritePtr( m_ulDataSizeInPacketInBits );


				/* Reset the Data size for a new packet next packet will restart all*/
				m_ulDataSizeInPacketInBits	= 0;                
				m_fPacketStart				= cOCT_TRUE;
				if(cOCT_TRUE == bMarker)
				{
					m_eSaveState				= eRGB_MB_SAVE_COMPLETE_MB;
				}

            }
            else  
            {
                m_fPacketStart = cOCT_FALSE;
            }
           
        }

        m_ulMbIdx               = 0;
        m_ulNbDataInBufferBytes = 0;

    } /* END while(0 != ulDataLeftToWrite) */

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
	ulEndTimeUs = MediaOsGetTimeUs();
	ulTotTime  += ulEndTimeUs - ulStartTimeUs;
#endif
	
    /* Is there a marker present? */
    if(bMarker)
    {
#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
		Log(eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD,
    		"MSO type: Player | CMsoPacketRgb::WritePackets - RGB Tilling: %.3fms ",
		    ulTotTime/1000.0f);
		ulTotTime = 0;
#endif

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

    return (ulTotalNbDataToWrite - ulDataLeftToWrite);
}

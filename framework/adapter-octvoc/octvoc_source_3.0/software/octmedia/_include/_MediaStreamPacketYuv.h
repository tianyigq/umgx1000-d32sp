/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamPacketYuv.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_YUV_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_YUV_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacket.h"
#include "../_include/_MediaStreamYUVCommonDefine.h"
#include "../../include/octcodec/octcodec_yuv_extended.h"
namespace Octasic
{
	namespace Media
	{
                    
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoPacketYuv
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoPacketYuv : public CMsoPacket
        {
        public:
            /* Constructor */
            CMsoPacketYuv(  CTrackBuffer * f_poTrackBuffer, 
                            tOCT_UINT32 f_ulRate2x,
                            tOCT_UINT32 f_ulHeight,
                            tOCT_UINT32 f_ulWidth,
							tOCT_BOOL32	f_IsPlayer);
            /* Destructor */
            ~CMsoPacketYuv(void);

			/*-------------------------------------------------------------------------------------
	            PACKETIZATION
            -------------------------------------------------------------------------------------*/
            //! Write packets
            tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR     * f_pMemDescriptor,
                tOCT_BOOL32					  f_bChunkComplete = TRUE);

			tOCT_UINT32 EmptyInputBuffers( void );

			/*-------------------------------------------------------------------------------------
	            DEPACKETIZATION
            -------------------------------------------------------------------------------------*/

            //! Read packets
            tOCT_UINT32 ReadPacket(
                tOCT_SEGMENT_DESCRIPTOR     * f_pMemDescriptor);
                

        private:
				/*Frame Info (set at initialisation should not change during process)*/
				tOCT_UINT32 							m_ulHeightInMb;      
				tOCT_UINT32 							m_ulWidthInMb; 
				tOCT_UINT32								m_ulNbCropLeftPixel;
				tOCT_UINT32								m_ulNbCropRightPixel;
				tOCT_UINT32								m_ulNbCropTopPixel;
				tOCT_UINT32								m_ulNbCropBottomPixel;
							
				/*Yuv Frame offset  (set at initialisation should not change during process)*/
				tOCT_UINT32								m_ulYOffset;
				tOCT_UINT32								m_ulCbOffset;
				tOCT_UINT32								m_ulCrOffset;
				
				/*Macro bloc information (set at initialisation should not change during process)*/
				tOCT_UINT32 							m_ulNbMbPerFrame;
				tOCT_UINT32								m_ulNbMbInLastPacket; // use for frame that are not multiple of 3 Macroblocs
				tOCT_UINT32								m_ulCurrentMbIdx;
				/*Packet Processing information*/
				tOCT_UINT32 							m_ulMbHorzIdx;
				tOCT_UINT32 							m_ulMbVertIdx;
				
				/*Buffer Information*/
    			tOCT_UINT32 							m_ulFrameBufferSizeInBytes;		
    			tOCT_UINT32 							m_ulNbDataToProcessInBufferInBytes;
    			tOCT_BOOL32 							m_bFrameBufferReady;
    			tOCT_UINT8 *  							m_abyFrameBuffer;	
    			
    			/*Packet information*/
    			tOCT_UINT32								m_ulNbMacroBlockInPacket;
    			tOCT_BOOL32								m_bPacketStart ;
				
				/* Player or Recorder*/
				tOCT_BOOL32								m_bIsPlayer;
    			

    			 //! Get one Macro bloc from planar memory and retur it in MbTiled
    			void GetOneMacroBlocFromPlanarToMbTiled(
					tOCT_UINT8  * fi_src,	
					tOCT_UINT8  * fio_dst, 
					tOCT_UINT32   fi_MbHorzIndex, 
					tOCT_UINT32   fi_MbVertIndex,
					tOCT_UINT32   fi_FrameWidth);
					
				tOCT_UINT32 IsLastPacketOfFrame(	
					tOCT_UINT32   fi_MbHorzIndex, 
					tOCT_UINT32   fi_MbVertIndex
					);
					
				void CreateAndSendPacket(
					tOCTVOCNET_PKT_DATA_D_HEADER  * pVocnetDataPktDHeader,
					tOCTCODEC_YUV_EXTENDED_PAYLOAD_HEADER * pYuvExtendedPktHeader,
					tOCT_UINT8					  * fi_pbyMacroBlockYuv,
					tOCT_BOOL32						fi_bMarker,
					tOCT_BOOL32						fi_bSetHeader);
					
        };


    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_PACKET_YUV_H__ */

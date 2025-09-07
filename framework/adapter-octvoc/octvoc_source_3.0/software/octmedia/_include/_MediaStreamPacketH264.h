/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamPacketH264.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_H264_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_H264_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacket.h"
#include "../_include/_MediaStreamH264CommonDefine.h"

namespace Octasic
{
	namespace Media
	{
                    
		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tRFC3984_INFO
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		typedef struct
		{
			union
			{
				tOCT_UINT8			ubyNalUnit;
				tRFC3984_NAL_UNIT	nalUnitValues;
			} nalUnit;

			union
			{
				tOCT_UINT8			ubyFragUnit;
				tRFC3984_FRAG_UNIT	fragUnitValues;
			} fragUnit;
			
			tOCT_UINT32		ulDataSize;
			tOCT_UINT32		ulPktSize;
			tOCT_UINT32		ulSizeInChunk;
			tOCT_UINT8	  * pubyData;
			tOCT_BOOL32		bMoreThanOnePkt;
			tOCT_BOOL32		bMarker;
			tOCT_BOOL32		bIsFragmented;

		} tRFC3984_INFO;

		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoPacketH264
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoPacketH264 : public CMsoPacket
        {
        public:
            /* Constructor */
            CMsoPacketH264(  
				CTrackBuffer * f_poTrackBuffer );

            /* Destructor */
            ~CMsoPacketH264(void);

            /*-------------------------------------------------------------------------------------
	            INTERFACE
            -------------------------------------------------------------------------------------*/
            //! Write packets
            tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR     * f_pMemDescriptor,
                tOCT_BOOL32					  f_bChunkComplete = TRUE);

			//! Get RTP in-band packetization header size
            tOCT_UINT32 GetRtpInbandPacketizationHeaderSize() { return (cH264_NAL_UNIT_SIZE_IN_BYTES + cH264_FRAG_UNIT_SIZE_IN_BYTES); }
                
            //tOCT_UINT32 EmptyInputBuffers( void );
        private:
			
			tRFC3984_INFO		m_Rfc3984Info;
			tOCT_UINT32			m_NbSendData;

			tOCT_UINT32			m_ulStartCodeDetectionZeroCnt;
		
			//! Set all the important information about the Rfc3984 packet to be send
			void AnalyseRfc3984Chunk(
					tOCT_UINT8		* fi_pbyDataToWrite,
					tOCT_UINT32		  fi_ulDataLeftToWrite,
					tOCT_BOOL32		  fi_IsChunkComplete,
					tRFC3984_INFO	* fio_Rfc3984Info);

			//! Prepare and send the packet
			void WriteRfc3984Packet(
					tRFC3984_INFO	* fio_Rfc3984Info);

        };


    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_PACKET_H264_H__ */

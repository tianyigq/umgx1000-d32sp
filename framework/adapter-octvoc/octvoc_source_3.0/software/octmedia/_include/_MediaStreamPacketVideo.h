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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_VIDEO_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_VIDEO_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacket.h"


namespace Octasic
{
	namespace Media
	{
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
		{
	        tOCT_UINT16 usEndPaddingLengthBits         : 3;	// PEBIT
	        tOCT_UINT16 usPictureHeaderLengthBytes     : 6;	// PLEN
	        tOCT_UINT16 usVideoRedundancyCodingPresent : 1; // V, VRC
	        tOCT_UINT16 usNeedPayloadPrefix            : 1;	// P, picture segment packet
	        tOCT_UINT16 usReserved                     : 5;	// RR, 5 bits reserved;
        	
        } tOCTVOCNET_PKT_VIDEO_RFC2429_HEADER;


        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoH263Packet
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoVideoPacket : public CMsoPacket
        {
        public:
            /* Constructor */
            CMsoVideoPacket(
                CTrackBuffer * f_poTrackBuffer );

            /* Destructor */
            ~CMsoVideoPacket(void);

            /*-------------------------------------------------------------------------------------
	            INTERFACE
            -------------------------------------------------------------------------------------*/
            //! Write packets
            tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                tOCT_BOOL32               f_bChunkComplete = TRUE);

            //! Get RTP in-band packetization header size
            tOCT_UINT32 GetRtpInbandPacketizationHeaderSize() { return 2; }
        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_PACKET_VIDEO_H__ */

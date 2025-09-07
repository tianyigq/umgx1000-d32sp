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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_AUDIO_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_AUDIO_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacket.h"


namespace Octasic
{
	namespace Media
	{
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoAudioPacket
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoAudioPacket : public CMsoPacket
        {
        public:
            /* Constructor */
            CMsoAudioPacket(
                CTrackBuffer *  f_poTrackBuffer, 
				tOCT_UINT32		f_ulPayloadType  = cOCTVOCNET_PKT_D_TYPE_ENUM_PCM_A_LAW );

            /* Destructor */
            virtual ~CMsoAudioPacket(void) {}

            //! Write packets, Return the number of bytes consumed 
            virtual tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                tOCT_BOOL32               f_bChunkComplete = TRUE);

        };

    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_PACKET_AUDIO_H__ */

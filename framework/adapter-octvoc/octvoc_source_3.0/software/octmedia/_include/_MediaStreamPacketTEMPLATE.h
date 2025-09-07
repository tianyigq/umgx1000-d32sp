/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamPacket<CODEC>.h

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_<CODEC>_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_<CODEC>_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacket.h"

/********************************* DEFINE ***********************************/

namespace Octasic
{
	namespace Media
	{
                    
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoPacket<CODEC>
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoPacket<CODEC> : public CMsoPacket
        {
        public:
            /* Constructor */
            CMsoPacket<CODEC>(  CTrackBuffer * f_poTrackBuffer);
            /* Destructor */
            ~CMsoPacket<CODEC>(void);

            /*-------------------------------------------------------------------------------------
	            INTERFACE
            -------------------------------------------------------------------------------------*/
            //! Write packets
            tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR     * f_pMemDescriptor,
                tOCT_BOOL32					  f_bChunkComplete = TRUE);

            //! Read packets
            tOCT_UINT32 ReadPacket(
                tOCT_SEGMENT_DESCRIPTOR     * f_pMemDescriptor);
                
            tOCT_UINT32 EmptyInputBuffers( void );
        private:
		
        };


    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_PACKET_<CODEC>_H__ */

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

#ifndef __OCTMEDIA_FSE_LIB_MSO_PACKET_RGB_H__
#define __OCTMEDIA_FSE_LIB_MSO_PACKET_RGB_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../_include/_MediaStreamPacket.h"


#define cINDEX_R    0
#define cINDEX_G    1
#define cINDEX_B    2


#define RGB_MACROBLOCK_SIZE 768
#define RGB_DATA_SIZE       1152



namespace Octasic
{
	namespace Media
	{
   


        typedef enum
        {
		    /*Macroblock saving state */	
               
        
            eRGB_MB_SAVE_FIRST_HALF,
            eRGB_MB_SAVE_SECOND_HALF,
            eRGB_MB_SAVE_COMPLETE_MB,
        } tRGB_SAVING_STATE;

         
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMsoPacketRgb
                            
            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        class CMsoPacketRgb : public CMsoPacket
        {
        public:
            /* Constructor */
            CMsoPacketRgb(  CTrackBuffer * f_poTrackBuffer, 
                            tOCT_UINT32 f_ulRate2x,
                            tOCT_UINT32 f_ulHeight,
                            tOCT_UINT32 f_ulWidth );
            /* Destructor */
            ~CMsoPacketRgb(void);

            /*-------------------------------------------------------------------------------------
	            INTERFACE
            -------------------------------------------------------------------------------------*/
            //! Write packets
            tOCT_UINT32 WritePackets(
                tOCT_SEGMENT_DESCRIPTOR * f_pMemDescriptor,
                tOCT_BOOL32               f_bChunkComplete = TRUE);


        private:

            tOCT_UINT8 * m_abyMacroblockLine;
            tOCT_UINT32 m_ulMBLineBufferSizeBytes;
            tOCT_UINT32 m_ulNbDataInBufferBytes;
			tOCT_UINT32	m_ulDataSizeInPacketInBits;
            tOCT_UINT32 m_ulMbIdx;
			tOCT_UINT32 m_IsMultipleOf3Mb;
            tOCT_UINT32 m_ulNbMbPerLine;
            tOCT_UINT32 m_ulHeight; 
            tOCT_UINT32 m_ulWidth;


            bool              m_fPacketStart  ;
            bool              m_fPacketEnd    ;
            bool              m_fGetMacroBlock;
            tRGB_SAVING_STATE m_eSaveState;




        };


    } /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_MSO_PACKET_RGB_H__ */

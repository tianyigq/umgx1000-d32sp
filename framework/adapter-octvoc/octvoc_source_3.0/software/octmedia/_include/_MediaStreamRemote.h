/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _MediaStreamRemote.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_REMOTE_H__
#define __OCTMEDIA_FSE_LIB_REMOTE_H__

/*****************************  INCLUDE FILES  *******************************/

#include "_LogService.h"


namespace Octasic
{
	namespace Media
	{
		class CMediaStream;

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CMediaStreamRemote

            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		class CMediaStreamRemote : public CLogService
		{
			friend class CMediaStream;
			friend class CTrackBuffer;

		public:
			//! Initializes a new instance of CMediaStreamRemote
            CMediaStreamRemote(){}

			//! Destroy an instance of CMediaStreamRemote
			virtual ~CMediaStreamRemote() {}

			/*-------------------------------------------------------------------------------------
	            MODIFY
            -------------------------------------------------------------------------------------*/
			//! Set remote identification number (ID).
			void SetRemoteId(tOCTMEDIA_FSE_REMOTE_ID fi_ulRemoteId) { m_ulRemoteId = fi_ulRemoteId; }

            //! Set remote media type.
            void SetMediaType(tOCTMEDIA_FSE_TRACK_TYPE_ENUM f_ulMediaTrackType) { m_ulMediaTrackType = f_ulMediaTrackType; }


			/*-------------------------------------------------------------------------------------
	            INFO
            -------------------------------------------------------------------------------------*/
			//! Get remote identification number (ID).
			tOCTMEDIA_FSE_REMOTE_ID GetRemoteId()           { return m_ulRemoteId; }
            //! Get remote media type.
            tOCTMEDIA_FSE_TRACK_TYPE_ENUM GetMediaType()    { return m_ulMediaTrackType; }
            //! Get remote track id.
            tOCTMEDIA_FSE_TRACK_ID GetTrackId()             { return m_ulMediaTrackId; }
            //! Get remote rate per second.
            tOCT_UINT32 GetRatePerSecond2x()                { return m_ulRatePerSecond2x; }
            //! Get remote video Width.
            tOCT_UINT32 GetWidth()                          { return m_ulWidth; }
            //! Get remote video Heigth.
            tOCT_UINT32 GetHeight()                         { return m_ulHeight; }



        protected:

            tOCTMEDIA_FSE_TRACK_TYPE_ENUM   m_ulMediaTrackType;		// Media track type.
			tOCTMEDIA_FSE_TRACK_ID		    m_ulMediaTrackId;		// Media track Identification number (ID).

            /* Information of the termination to play or record */
            tOCTVC1_HANDLE				    m_hTerm;				// Handle of the destination object where we are playing/recording.
			tOCT_UINT32					    m_ulDestFifoId;			// Destination FIFO identification number (ID).
			tOCTMEDIA_FSE_HANDLE		    m_hPktApiCnct;			// Packet API Connection handle.

            /* Information about the stream we will record */
            tOCT_UINT32                     m_ulRatePerSecond2x;
            tOCT_UINT32                     m_ulWidth;
            tOCT_UINT32                     m_ulHeight;

            //! \todo Why that we do use tOCTMEDIA_FSE_HANDLE instand of the PKT api handles?
             
    	private:
			tOCTMEDIA_FSE_REMOTE_ID         m_ulRemoteId;			// Remote identification number (ID).
			CMediaStream                  * m_poParentMso;			// Parent Media Streamer Object (MSO).

		};

	} /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_REMOTE_H__ */

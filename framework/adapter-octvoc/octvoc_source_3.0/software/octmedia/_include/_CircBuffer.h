/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _CircBuffer.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Circular buffer management utility

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_CIRC_BUFFER_H__
#define __OCTMEDIA_FSE_LIB_CIRC_BUFFER_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../porting/MediaOs.h"

#define mOCT_MAGIC_TAG(a,b,c,d)          (a | (b << 8) | (c << 16) | (d << 24))

namespace Octasic
{
	namespace Media
	{
        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tTRACK_FIFO_HEADER

            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef struct
        {
			tOCT_UINT32	 ulMagicHeader;
            unsigned int ulSize      : 12;
            unsigned int usSequence  : 16;
            unsigned int             :  1;
            unsigned int bSequenceJmp:  1;
            unsigned int bResyncFlag :  1;
            unsigned int bMarkerFlag :  1;

            tOCT_UINT32  ulTimestampS;
            tOCT_UINT32  ulTimestampUs;

        } tTRACK_FIFO_HEADER;

        //! \todo Put tTRACK_FIFO_HEADER on a separate header file

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tOCT_SEGMENT_DESCRIPTOR

            Description:    
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		typedef struct
		{
			tOCT_UINT8  * pbyBuffer;
			tOCT_UINT32   ulSize;

		} tOCT_SEGMENT_DESCRIPTOR;

		/**
		* @class CCircBuffer
		* @brief Provides methods to manage external read/writes on a circular buffer
		*/
		class CCircBuffer
		{
		public:
			//! Initializes a new instance of CircBuffer
			CCircBuffer(
				const tOCT_UINT32   f_ulBufferSizeBytes, 
				tOCT_UINT8        * f_pbyBuffer           = NULL, 
				const float         f_flMaxLevelInPercent = 0.85f, 
				const float         f_flMinLevelInPercent = 0.15f);

			//! Destroy a instance of CircBuffer
			virtual ~CCircBuffer();

            //! Get the ReadPtr
            tOCT_UINT8 * GetReadPtr( void )  {  return m_pbyReadPtr; }

            //! Get the WritePtr
            tOCT_UINT8 * GetWritePtr( void ) { return m_pbyWritePtr; }

            //! Get the EndPtr
            tOCT_UINT8 * GetEndPtr( void ) { return m_pbyEndPtr; }

            //! Get the BasePtr
            tOCT_UINT8 * GetBasePtr( void ) { return m_pbyBasePtr; }
			
            //! Get max size of buffer 
			tOCT_UINT32 GetSizeInBytes(){ return( m_ulBufferSizeBytes );};

			//! Get total non-contiguous size of data in buffer in bytes
			tOCT_UINT32 GetLevelInBytes();

			//! Get total non-contiguous free bytes in buffer
			tOCT_UINT32 GetFreeSizeInBytes();

			//! Get memory segment descriptor of contiguous data in buffer
			void GetDataSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR *f_ptSegmentDescriptor);

  			//! Get memory segment descriptor of contiguous data in buffer for the requested non-contiguous size.
			tOCT_UINT32 GetDataSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR *f_ptSegmentDescriptor, tOCT_UINT32 f_ulReqSizeBytes);
	 
			//! Update read pointer and free f_ulReqSizeBytes in buffer. To use after explicit read from buffer.
			tOCT_UINT32 UpdateReadPtr(tOCT_UINT32 f_ulNbBytesRead);

            //! Flush data pointers 
            virtual void Flush(void);
            
            //! Write data into buffer.
			tOCT_UINT32 WriteAndCommit( tOCT_UINT8 * f_pSource, tOCT_UINT32 ulSize);

            //! Write data into buffer. Those data are not available for read until the CommitWritePtr is done
			tOCT_UINT32 Write( tOCT_UINT8 * f_pSource, tOCT_UINT32 ulSize);

			//! Get memory segment descriptor of free contiguous memory
			void GetFreeSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR *f_ptSegmentDescriptor);

			//! Get contiguous memory segment descriptor for requested non-contiguous memory
			tOCT_UINT32 GetFreeSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR *f_ptSegmentDescriptor, tOCT_UINT32 f_ulReqSizeBytes);

			//! Update write pointer. To use after explicit write to buffer.
			tOCT_UINT32 CommitWritePtr(tOCT_UINT32 f_ulNbBytesWritten);

			//! Verify if the Buffer contains less than m_ulBufferMinLevelBytes
			bool IsBufferLevelBelowMinLevel();
			
			//! Verify if the Buffer contains less than m_ulBufferMaxLevelBytes
			bool IsBufferLevelAboveMaxLevel();

			//! Get buffer maximum level in bytes
			tOCT_UINT32 GetBufferMaxLevelBytes() { return m_ulBufferMaxLevelBytes; }
			  
		private:
			tOCT_UINT32	  m_ulBufferSizeBytes;
			tOCT_UINT32	  m_ulBufferLevelBytes;

			tOCT_UINT32	  m_ulBufferMinLevelBytes;
			tOCT_UINT32	  m_ulBufferMaxLevelBytes;

			tOCT_UINT8  * m_pbyBuffer;
			tOCT_UINT8  * m_pbyBasePtr;
			tOCT_UINT8  * m_pbyEndPtr;
			tOCT_UINT8  * m_pbyReadPtr;
			tOCT_UINT8  * m_pbyWritePtr;
            tOCT_UINT8  * m_pbyLocalWritePtr;

            tMEDIA_OS_LOCK m_hBufferMutex;
			

    		//! Get memory segment size of contiguous data in buffer
			tOCT_UINT32 _GetDataSegmentSize();

            //! Get memory segment size of contiguous free buffer space
			tOCT_UINT32 _GetFreeSegmentSize();
		};

	} /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_CIRC_BUFFER_H__ */

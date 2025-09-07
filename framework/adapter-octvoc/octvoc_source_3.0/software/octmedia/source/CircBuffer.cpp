/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           CircBuffer.cpp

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

#include "../_include/_CircBuffer.h"
#include "../_include/_MediaStreamEngine.h"

using namespace Octasic::Media;


/******************************  DEBUG INFO  *********************************/
#ifdef OCTMEDIA_OPT_ASSERT
#define cMEDIA_CIRULAR_BUFFER_DEBUG 
#endif

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
#define mASCII_TAG(a,b,c,d)          (a | (b << 8) | (c << 16) | (d << 24))
#define cEND_OF_BUFFER      mASCII_TAG('E','N','D', 00 )
#define cSTART_OF_BUFFER    mASCII_TAG('T','O','P',00 )
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */


#ifndef cMEDIA_CIRULAR_BUFFER_WITH_LOCK
#define mMEDIA_OS_WAIT_LOCK( __LockHandle, __TimeoutTime )		MediaOsEnterCriticalSection() 
#define mMEDIA_OS_RELEASE_LOCK( __LockHandle )					MediaOsLeaveCriticalSection() 
#else
#define mMEDIA_OS_WAIT_LOCK( __LockHandle, __TimeoutTime )		MediaOsWaitLock( __LockHandle, __TimeoutTime  ) 
#define mMEDIA_OS_RELEASE_LOCK( __LockHandle )					MediaOsReleaseLock( __LockHandle ) 
#endif

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CCircBuffer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CCircBuffer::CCircBuffer(
	const tOCT_UINT32   f_ulBufferSizeBytes, 
	tOCT_UINT8        * f_pbyBuffer, 
	const float         f_flMaxLevelInPercent, 
	const float         f_flMinLevelInPercent) :
m_pbyBuffer(NULL), 
m_pbyBasePtr(NULL), 
m_pbyEndPtr(NULL), 
m_pbyReadPtr(NULL), 
m_pbyWritePtr(NULL),
m_pbyLocalWritePtr(NULL)
{

#ifdef cMEDIA_CIRULAR_BUFFER_WITH_LOCK
    if( MediaOsCreateLock( &m_hBufferMutex ) )
    {
        throw (tOCTMEDIA_FSE_RC)cOCTMEDIA_FSE_RC_OS_ERROR;
    }
#endif

    if(NULL == f_pbyBuffer)
	{
		m_pbyBuffer = new tOCT_UINT8 [f_ulBufferSizeBytes];
		m_pbyBasePtr = m_pbyBuffer;
	}
	else
	{
		m_pbyBasePtr = f_pbyBuffer;
	}

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
	m_ulBufferSizeBytes	           = f_ulBufferSizeBytes - 8; /* 8 bytes less for magic DWORDS  */
    *((tOCT_UINT32*)m_pbyBasePtr)  = cSTART_OF_BUFFER;        /* Start magic DWORD              */
    m_pbyBasePtr                  += 4;                       /* Skip size of start magic DWORD */
#else
	m_ulBufferSizeBytes	 = f_ulBufferSizeBytes;
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	m_pbyEndPtr	         = m_pbyBasePtr + f_ulBufferSizeBytes - 1;
	m_pbyReadPtr         = m_pbyBasePtr;
	m_pbyWritePtr        = m_pbyBasePtr;
	m_ulBufferLevelBytes = 0;

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    m_pbyEndPtr	         = m_pbyBasePtr + m_ulBufferSizeBytes - 1;
    *((tOCT_UINT32*)(m_pbyEndPtr + 1)) = cEND_OF_BUFFER;      /* End magic DWORD                 */
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	/* Set Minimum and Maximum buffer levels */
	m_ulBufferMinLevelBytes = tOCT_UINT32(m_ulBufferSizeBytes * f_flMinLevelInPercent);
	m_ulBufferMaxLevelBytes = tOCT_UINT32(m_ulBufferSizeBytes * f_flMaxLevelInPercent);


#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
	memset( m_pbyBasePtr, 0xAA, m_ulBufferSizeBytes );
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ~CCircBuffer
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CCircBuffer::~CCircBuffer() 
{
#ifdef cMEDIA_CIRULAR_BUFFER_WITH_LOCK
    if( MediaOsFreeLock( m_hBufferMutex ) )
    {
          //! todo\ log error
    }
	m_hBufferMutex = cMEDIA_OS_INVALID_LOCK;
#endif

	if(m_pbyBuffer != NULL)
	{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
        mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
        mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */
        delete[] m_pbyBuffer;
	}
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetLevelInBytes
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::GetLevelInBytes() 
{
	tOCT_UINT32   ulLevel;

    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );

	tOCT_UINT32   ulBufferLevelBytes = m_ulBufferLevelBytes;
    tOCT_UINT8  * pbyReadPtr         = m_pbyReadPtr;
	tOCT_UINT8  * pbyWritePtr        = m_pbyWritePtr;

    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);

    if(pbyWritePtr == pbyReadPtr)
	{
        ulLevel = ulBufferLevelBytes;
	} 
	else if(pbyWritePtr > pbyReadPtr)
	{
		// Write ahead of read
		ulLevel = (tOCT_UINT32)( pbyWritePtr - pbyReadPtr );
	}
	else
	{
		ulLevel = (tOCT_UINT32)( m_pbyEndPtr - pbyReadPtr + 1) + ( pbyWritePtr - m_pbyBasePtr);
	}

    mMEDIA_DEBUG_ASSERT( ulBufferLevelBytes == ulLevel );

	return (ulBufferLevelBytes);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetFreeSizeInBytes
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::GetFreeSizeInBytes() 
{
    tOCT_UINT32   ulLevel;

    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );

	tOCT_UINT32   ulBufferLevelBytes = m_ulBufferLevelBytes;
    tOCT_UINT8  * pbyReadPtr         = m_pbyReadPtr;
    tOCT_UINT8  * pbyWritePtr        = m_pbyWritePtr;
    if( m_pbyLocalWritePtr )
        pbyWritePtr = m_pbyLocalWritePtr;

    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);

    if(pbyWritePtr == pbyReadPtr)
	{
        ulLevel = ulBufferLevelBytes;
	} 
	else if(pbyWritePtr > pbyReadPtr)
	{
		// Write ahead of read
		ulLevel = (tOCT_UINT32)( pbyWritePtr - pbyReadPtr );
	}
	else
	{
		ulLevel = (tOCT_UINT32)( m_pbyEndPtr - pbyReadPtr + 1) + ( pbyWritePtr - m_pbyBasePtr);
	}

    return (m_ulBufferSizeBytes - ulLevel);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       _GetDataSegmentSize
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::_GetDataSegmentSize() 
{
    tOCT_UINT32   ulSegmentSize      = 0;

    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );
 
    tOCT_UINT32   ulBufferLevelBytes = m_ulBufferLevelBytes;
    tOCT_UINT8  * pbyReadPtr         = m_pbyReadPtr;
	tOCT_UINT8  * pbyWritePtr        = m_pbyWritePtr;
    
    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);

	if((pbyWritePtr == pbyReadPtr) && (ulBufferLevelBytes == 0))
	{
		/* Buffer empty! */
		ulSegmentSize = 0;
	}
	
	if(pbyWritePtr > pbyReadPtr)
	{
		ulSegmentSize = (tOCT_UINT32)(pbyWritePtr - pbyReadPtr);
	}
	else
	{
		ulSegmentSize = (tOCT_UINT32)(m_pbyEndPtr - pbyReadPtr + 1);
	}

    return ulSegmentSize;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetDataSegmentDescriptor
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CCircBuffer::GetDataSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR *f_ptSegmentDescriptor) 
{
	f_ptSegmentDescriptor->pbyBuffer = NULL;
	f_ptSegmentDescriptor->ulSize	 = _GetDataSegmentSize();
	
	if(0 != f_ptSegmentDescriptor->ulSize)
	{
		f_ptSegmentDescriptor->pbyBuffer = m_pbyReadPtr;
	}

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT( *((tOCT_UINT32*)(m_pbyEndPtr + 1)) == cEND_OF_BUFFER );
    mMEDIA_DEBUG_ASSERT( *((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER );
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetDataSegmentDescriptor
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::GetDataSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR *f_ptSegmentDescriptor, tOCT_UINT32 f_ulReqSizeBytes) 
{
	tOCT_UINT32  ulCurLevel = GetLevelInBytes();

    /* Limit requested size to the size of the buffer itself, can't ask for more than the buffering capacity! */
    f_ulReqSizeBytes = MIN( f_ulReqSizeBytes, m_ulBufferSizeBytes );

	if(ulCurLevel < f_ulReqSizeBytes)
	{
		if(ulCurLevel < m_ulBufferMinLevelBytes)
		{
			/* Return a valid segment descriptor only if buffer level is bigger then the min level */
			f_ptSegmentDescriptor->pbyBuffer = NULL;
			f_ptSegmentDescriptor->ulSize    = 0;

			return cOCTMEDIA_FSE_RC_BUFFER_NO_DATA;
		}
	}

	GetDataSegmentDescriptor(f_ptSegmentDescriptor);

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT( *((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER );
    mMEDIA_DEBUG_ASSERT( *((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER );
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	return cOCTMEDIA_FSE_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Flush
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CCircBuffer::Flush(void)
{
    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );

   	m_pbyReadPtr	     = m_pbyBasePtr;
	m_pbyWritePtr	     = m_pbyBasePtr;
    m_ulBufferLevelBytes = 0;
    m_pbyLocalWritePtr   = NULL;
    
    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       _GetFreeSegmentSize
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::_GetFreeSegmentSize() 
{
    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );
    
    tOCT_UINT8  * pbyReadPtr         = m_pbyReadPtr;
    tOCT_UINT8  * pbyWritePtr        = m_pbyWritePtr;
    if( m_pbyLocalWritePtr )
        pbyWritePtr        = m_pbyLocalWritePtr;
    tOCT_UINT32   ulBufferLevelBytes = m_ulBufferLevelBytes;
    
    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);

	if((pbyWritePtr == pbyReadPtr) && (ulBufferLevelBytes > 0))
	{
		/* Buffer full! */
		return 0;
	}

	if(pbyWritePtr >= pbyReadPtr)
	{
		return (tOCT_UINT32)(m_pbyEndPtr - pbyWritePtr + 1);
	} 
	else
	{
		return (tOCT_UINT32)(pbyReadPtr - pbyWritePtr );
	}
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetFreeSegmentDescriptor
*                   
*   Description:    Get memory segment descriptor of free contiguous memory 
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CCircBuffer::GetFreeSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR * f_ptSegmentDescriptor)
{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	f_ptSegmentDescriptor->pbyBuffer = NULL;
	f_ptSegmentDescriptor->ulSize    = _GetFreeSegmentSize();

	if(0 != f_ptSegmentDescriptor->ulSize)
	{
        f_ptSegmentDescriptor->pbyBuffer = m_pbyWritePtr;
        if( m_pbyLocalWritePtr )
            f_ptSegmentDescriptor->pbyBuffer = m_pbyLocalWritePtr;
	}

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetFreeSegmentDescriptor
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::GetFreeSegmentDescriptor(tOCT_SEGMENT_DESCRIPTOR * f_ptSegmentDescriptor, tOCT_UINT32 f_ulReqSizeBytes) 
{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	if ( GetFreeSizeInBytes() < f_ulReqSizeBytes )
	{
		/* Return a valid segment descriptor only if requested size available */
		f_ptSegmentDescriptor->pbyBuffer = NULL;
		f_ptSegmentDescriptor->ulSize    = 0;

		return cOCTMEDIA_FSE_RC_BUFFER_FULL;
	}

	GetFreeSegmentDescriptor( f_ptSegmentDescriptor );

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT( *((tOCT_UINT32*)(m_pbyEndPtr + 1)) == cEND_OF_BUFFER );
    mMEDIA_DEBUG_ASSERT( *((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER );
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	return cOCTMEDIA_FSE_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       UpdateReadPtr
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::UpdateReadPtr(tOCT_UINT32 f_ulNbBytesRead)
{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	tOCT_UINT32 ulRc = cOCTMEDIA_FSE_RC_OK;

	if (f_ulNbBytesRead > _GetDataSegmentSize())
	{
        /* Possible memory corruption! */
		mMEDIA_DEBUG_ASSERT( 0 );
		return cOCTMEDIA_FSE_RC_BUFFER_RDPTR_MISMATCH_ERROR;
	}

    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );    

	m_pbyReadPtr         += f_ulNbBytesRead;
	m_ulBufferLevelBytes -= f_ulNbBytesRead;
    
	if( m_ulBufferLevelBytes > m_ulBufferSizeBytes )
	{
		mMEDIA_DEBUG_ASSERT( 0 );
		m_pbyReadPtr         -= f_ulNbBytesRead;
		m_ulBufferLevelBytes += f_ulNbBytesRead;
		ulRc = cOCTMEDIA_FSE_RC_BUFFER_RDPTR_MISMATCH_ERROR;
	}
	else if(m_pbyReadPtr > m_pbyEndPtr) 
    {
        mMEDIA_DEBUG_ASSERT((m_pbyReadPtr - 1) == m_pbyEndPtr);
		m_pbyReadPtr = m_pbyBasePtr;
    }

    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	return ulRc;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CommitWritePtr
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::CommitWritePtr(tOCT_UINT32 f_ulNbBytesWritten)
{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

    tOCT_UINT32 ulFreeSegmentSize = _GetFreeSegmentSize();
    if( m_pbyLocalWritePtr )
    {
        ulFreeSegmentSize = GetSizeInBytes() - GetLevelInBytes();
        mMEDIA_DEBUG_ASSERT( f_ulNbBytesWritten < ulFreeSegmentSize );
    }
    else if(f_ulNbBytesWritten > ulFreeSegmentSize )
	{
		/* Possible memory corruption! */
		mMEDIA_DEBUG_ASSERT( 0 );
		return cOCTMEDIA_FSE_RC_BUFFER_WRPTR_MISMATCH_ERROR;
	}

    mMEDIA_OS_WAIT_LOCK(m_hBufferMutex,  cMEDIA_OS_WAIT_FOREVER );

	m_pbyWritePtr        += f_ulNbBytesWritten;
	m_ulBufferLevelBytes += f_ulNbBytesWritten;

	mMEDIA_DEBUG_ASSERT( m_ulBufferLevelBytes <= m_ulBufferSizeBytes );

	if(m_pbyWritePtr > m_pbyEndPtr)
	{
		m_pbyWritePtr -= m_ulBufferSizeBytes;
	}

    mMEDIA_OS_RELEASE_LOCK(m_hBufferMutex);

    if( m_pbyLocalWritePtr )
    {
        mMEDIA_DEBUG_ASSERT( m_pbyLocalWritePtr == m_pbyWritePtr );

        /*No more write pending*/
        m_pbyLocalWritePtr = NULL;
    }

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	return cOCTMEDIA_FSE_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       WriteAndCommit
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::WriteAndCommit( tOCT_UINT8 * f_pbySource, tOCT_UINT32 f_ulWriteLength )
{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	tOCT_SEGMENT_DESCRIPTOR tSegDesc;
	tOCT_UINT32             ulNbBytesToWrite = f_ulWriteLength;
	mMEDIA_DEBUG_ASSERT( m_pbyLocalWritePtr == NULL ); //Commit your stuff first 
	if( m_pbyLocalWritePtr )
		m_pbyLocalWritePtr = NULL; //Ignore written data

	GetFreeSegmentDescriptor(&tSegDesc);

	if((tSegDesc.ulSize > 0) && (ulNbBytesToWrite > 0))	
	{
		/* Evaluate transfer size and copy */
		tOCT_UINT32 ulTransferSizeBytes = MIN(tSegDesc.ulSize, ulNbBytesToWrite);
		memcpy(tSegDesc.pbyBuffer, f_pbySource, ulTransferSizeBytes);
		
		/* Update counters and pointers */
		ulNbBytesToWrite -= ulTransferSizeBytes;
		f_pbySource	     += ulTransferSizeBytes;
		CommitWritePtr(ulTransferSizeBytes);

		/* Do we still have bytes to write because last segment if full? */
		if(ulNbBytesToWrite > 0)
		{
			/* Get next segment */
			GetFreeSegmentDescriptor(&tSegDesc);
			if(tSegDesc.ulSize > 0)	
			{
				/* Evaluate transfer size and copy */
				tOCT_UINT32 ulTransferSizeBytes = MIN(tSegDesc.ulSize, ulNbBytesToWrite);
				memcpy(tSegDesc.pbyBuffer, f_pbySource, ulTransferSizeBytes);
		
				/* Update counters and pointers */
				ulNbBytesToWrite -= ulTransferSizeBytes;
				CommitWritePtr(ulTransferSizeBytes);
			}
		}
	}

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	return( f_ulWriteLength - ulNbBytesToWrite );
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Write
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCT_UINT32 CCircBuffer::Write( tOCT_UINT8 * f_pbySource, tOCT_UINT32 f_ulWriteLength )
{
#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

	
	mMEDIA_DEBUG_ASSERT( f_pbySource != NULL );

    if(  m_pbyLocalWritePtr == NULL )
    {
        /*No write pending*/

        /*The new local write pointer is the write pointer*/
        m_pbyLocalWritePtr = m_pbyWritePtr;

    }

    tOCT_SEGMENT_DESCRIPTOR tSegDesc;
	tOCT_UINT32             ulNbBytesToWrite = f_ulWriteLength;

	GetFreeSegmentDescriptor(&tSegDesc, f_ulWriteLength );

    mMEDIA_DEBUG_ASSERT( GetSizeInBytes() >= f_ulWriteLength );
    mMEDIA_DEBUG_ASSERT( GetFreeSizeInBytes() >= f_ulWriteLength );

	if( (tSegDesc.ulSize > 0) && (ulNbBytesToWrite > 0) )	
	{
        mMEDIA_DEBUG_ASSERT( GetFreeSizeInBytes() > f_ulWriteLength );
		/* Evaluate transfer size and copy */
		tOCT_UINT32 ulTransferSizeBytes = MIN(tSegDesc.ulSize, ulNbBytesToWrite);
		memcpy(tSegDesc.pbyBuffer, f_pbySource, ulTransferSizeBytes);
		
		/* Update counters and pointers */
		ulNbBytesToWrite -= ulTransferSizeBytes;
		f_pbySource	     += ulTransferSizeBytes;

         /*Increase the local write pointers */
        m_pbyLocalWritePtr += ulTransferSizeBytes;
        if(m_pbyLocalWritePtr > m_pbyEndPtr)
    	{
            mMEDIA_DEBUG_ASSERT((m_pbyLocalWritePtr - 1) == m_pbyEndPtr);
            m_pbyLocalWritePtr = m_pbyBasePtr;
	    }

		/* Do we still have bytes to write because last segment if full? */
		if(ulNbBytesToWrite > 0)
		{
			/* Get next segment */
			GetFreeSegmentDescriptor(&tSegDesc);

            mMEDIA_DEBUG_ASSERT( tSegDesc.ulSize >= ulNbBytesToWrite );

			if(tSegDesc.ulSize > 0)	
			{
				/* Evaluate transfer size and copy */
				tOCT_UINT32 ulTransferSizeBytes = MIN(tSegDesc.ulSize, ulNbBytesToWrite);
				memcpy(tSegDesc.pbyBuffer, f_pbySource, ulTransferSizeBytes);
		
				/* Update counters and pointers */
				ulNbBytesToWrite -= ulTransferSizeBytes;

                mMEDIA_DEBUG_ASSERT( ulNbBytesToWrite == 0 ); //Buffer is full!

                 /*Increase the local write pointers */
                m_pbyLocalWritePtr += ulTransferSizeBytes;
                mMEDIA_DEBUG_ASSERT( m_pbyLocalWritePtr < m_pbyEndPtr);

			} 
		}
    }

    mMEDIA_DEBUG_ASSERT( ulNbBytesToWrite == 0 ); //Buffer is full!
 

#ifdef cMEDIA_CIRULAR_BUFFER_DEBUG
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyEndPtr  + 1)) == cEND_OF_BUFFER);
    mMEDIA_DEBUG_ASSERT(*((tOCT_UINT32*)(m_pbyBasePtr - 4)) == cSTART_OF_BUFFER);
#endif /* cMEDIA_CIRULAR_BUFFER_DEBUG */

    
	return( f_ulWriteLength - ulNbBytesToWrite );
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsBufferLevelBelowMinLevel
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CCircBuffer::IsBufferLevelBelowMinLevel()
{
	return (m_ulBufferMinLevelBytes > GetLevelInBytes());
}
			
/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsBufferLevelAboveMazLevel
*                   
*   Description:    
*
*   Return:         
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CCircBuffer::IsBufferLevelAboveMaxLevel()
{
	return (m_ulBufferMaxLevelBytes < GetLevelInBytes());
}
			  

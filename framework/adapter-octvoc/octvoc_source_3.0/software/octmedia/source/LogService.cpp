/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           LogService.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Basic class utility for the logging mechanism.

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 30448 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include <stdarg.h>

#include "../_include/_LogService.h"
#include "../include/fse/octmedia_fse_version.h"

using namespace Octasic::Media; 
using namespace std;

#ifdef cMSDEV6_COMPILATION
#pragma message ("warning: No logging available when compiling with MSDEV 6") 
#endif

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       CMediaStreamEngine
*                   
*   Description:    
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
CLogService::CLogService() :
    m_NullBuf(),
    m_ulLogMask(0),
	m_NullOStream(&m_NullBuf),
	m_OStream(&m_NullBuf)
{
	m_hLogOutput = NULL;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       IsLogTypeValid
*                   
*   Description:    Verify if log type is needed.
*
*   Return:         true/false
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
bool CLogService::IsLogTypeValid(tLOG_TYPE fi_eLogType)
{
	bool bLogTypeIsValid = false;
	
	if(0 != m_ulLogMask)
	{

        if(0 != (cOCTMEDIA_FSE_LOG_MASK_FILE_IO_THREAD     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_ENGINE_FILE_IO_THREAD_FIRST < fi_eLogType) && (eLOG_ENGINE_FILE_IO_THREAD_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

		if(0 != (cOCTMEDIA_FSE_LOG_MASK_CAPTURE_THREAD     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_ENGINE_CAPTURE_THREAD_FIRST < fi_eLogType) && (eLOG_ENGINE_CAPTURE_THREAD_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

		if(0 != (cOCTMEDIA_FSE_LOG_MASK_STREAMER_THREAD     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_ENGINE_STREAMER_THREAD_FIRST < fi_eLogType) && (eLOG_ENGINE_STREAMER_THREAD_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

		if(0 != (cOCTMEDIA_FSE_LOG_MASK_PACKET_IO_THREAD     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_ENGINE_PACKET_IO_THREAD_FIRST < fi_eLogType) && (eLOG_ENGINE_PACKET_IO_THREAD_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}
        
       	if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_API_CMD & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_API_CMD_FIRST < fi_eLogType) && (eLOG_MSO_API_CMD_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

		if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_ERROR   & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_ERROR_FIRST < fi_eLogType) && (eLOG_MSO_ERROR_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

        if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_TIMING     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_PLAYER_TIMING_FIRST < fi_eLogType) && (eLOG_MSO_PLAYER_TIMING_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

        if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_EVENT  & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_PLAYER_EVENT_FIRST < fi_eLogType) && (eLOG_MSO_PLAYER_EVENT_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}
		
		if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_PACKET_IO_STATE     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_PACKET_IO_STATE_FIRST < fi_eLogType) && (eLOG_MSO_PACKET_IO_STATE_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}
				
		if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_FILE_IO_STATE     & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_FILE_IO_STATE_FIRST < fi_eLogType) && (eLOG_MSO_FILE_IO_STATE_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}

		if(0 != (cOCTMEDIA_FSE_LOG_MASK_MSO_CONTAINER_AND_PACKET_PROC & m_ulLogMask))
		{
			bLogTypeIsValid = ((eLOG_MSO_PACKET_IO_CONTAINER_AND_PACKET_MANAGEMENT_FIRST < fi_eLogType) && (eLOG_MSO_PACKET_IO_CONTAINER_AND_PACKET_MANAGEMENT_LAST > fi_eLogType)) ?
				true : bLogTypeIsValid;
		}


	}

	return bLogTypeIsValid;
}


/*-------------------------------------------------------------------------------------
    LOGGING
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       GetLog
*                   
*   Description:    Get and Lock the log output stream.
*
*   Return:         std::ostream&
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
std::ostream& CLogService::GetLog(tLOG_TYPE fi_eLogType)
{
	char             achBuffer[200];
	tMEDIA_OS_RESULT Rc = cMEDIA_OS_RC_OK;
	
	if(NULL != m_hLogOutput)
	{
		if(IsLogTypeValid(fi_eLogType))
		{
			Rc =  MediaOsWaitLock( m_hLogOutput->m_hMediaOsLock, cLOGGING_LOCK_TIMEOUT );

			if (cMEDIA_OS_RC_OK == Rc)
			{
				m_OStream.rdbuf(m_hLogOutput->rdbuf());

				/* Add timestamp */
				sprintf(achBuffer, "[%02d.%02d.%02d.BETA%02d] [%.6f] ",
					cOCTMEDIA_FSE_VERSION_MAJOR,
					cOCTMEDIA_FSE_VERSION_MINOR,
					cOCTMEDIA_FSE_VERSION_MAINTENANCE,
					cOCTMEDIA_FSE_VERSION_BUILD,
					(MediaOsGetTimeUs() - m_hLogOutput->m_uiSystemStartTimeUs) / 1000000.0f);

				return (m_OStream << achBuffer);
			}
			else
			{
				mMEDIA_DEBUG_ASSERT(!"Someone didn't call ReleaseLog().");
			}
		}
	}

	return m_NullOStream;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       ReleaseLog
*                   
*   Description:    Release log lock.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CLogService::ReleaseLog(tLOG_TYPE fi_eLogType)
{
	mMEDIA_DEBUG( tMEDIA_OS_RESULT   Rc = cMEDIA_OS_RC_OK; ) 

	if(NULL != m_hLogOutput)
	{
		if(IsLogTypeValid(fi_eLogType))
		{
			mMEDIA_DEBUG( Rc = ) MediaOsReleaseLock( m_hLogOutput->m_hMediaOsLock );
			mMEDIA_DEBUG_ASSERT( Rc == cMEDIA_OS_RC_OK );
		}
	}
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       Log
*                   
*   Description:    Lock the output stream print a message in the "printf" format and Unlock the log output stream.
*
*   Return:         Nothing
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
void CLogService::Log(tLOG_TYPE fi_eLogType, const char * szFormat, ...)
{
	char      achSring[200];
	va_list   vlArgs;

	va_start(vlArgs, szFormat);
#ifdef cMSDEV6_COMPILATION
	_vsnprintf( achSring, sizeof(achSring) - 1, szFormat, vlArgs );
#else
	vsnprintf( achSring, sizeof(achSring) - 1, szFormat, vlArgs );
#endif

	GetLog(fi_eLogType) << achSring << std::endl;
	ReleaseLog(fi_eLogType);
}

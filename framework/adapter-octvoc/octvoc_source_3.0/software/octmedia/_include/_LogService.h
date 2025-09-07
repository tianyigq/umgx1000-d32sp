/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           _LogService.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Basic class utility for the logging mechanism.

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 40758 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_LIB_LOG_SERVICE_H__
#define __OCTMEDIA_FSE_LIB_LOG_SERVICE_H__

/*****************************  INCLUDE FILES  *******************************/

#include <iostream>
#include <sstream> 
#include <fstream>
#include <string>
#include "../_include/_CircBuffer.h"
#include "../porting/MediaOs.h"
#include "../../octmedia/include/fse/octmedia_fse_api.h"

#ifndef OCTMEDIA_OPT_ASSERT
#define cLOGGING_LOCK_TIMEOUT 5000
#else
#define cLOGGING_LOCK_TIMEOUT 60000
#endif


#define cMEDIA_EVENT_BUFFER_SIZE 1000

namespace Octasic
{
	namespace Media
	{

		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CEventBuffer

            Description:    Event buffer
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
    	/**
        * @class CEventBuffer
        * @brief Provides memory for a CTrackBuffer
        */
        class CEventBuffer: public CCircBuffer
		{
		public:
			CEventBuffer() : 
			  CCircBuffer(
				  cMEDIA_EVENT_BUFFER_SIZE, 
				  m_abyEventBufferMemory,
                  0,
				  0){};
				
			tOCT_UINT8   m_abyEventBufferMemory[cMEDIA_EVENT_BUFFER_SIZE];
		};

		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           tLOG_TYPE

            Description:    Log type for every tOCTMEDIA_FSE_LOG_MASK.
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
        typedef enum
        {
			
            /* ENGINE LOGS */
             
            /* Log the engine streaming thread information */
            eLOG_ENGINE_STREAMER_THREAD_FIRST			       	= 0x1000,
            eLOG_ENGINE_STREAMER_THREAD_STATUS                 	= 0x1002,
            eLOG_ENGINE_STREAMER_THREAD_LAST		    	   	= 0x1003,

            /* Log the engine capture thread informations */
            eLOG_ENGINE_CAPTURE_THREAD_FIRST			       	= 0x1010,
            eLOG_ENGINE_CAPTURE_THREAD_STATUS			       	= 0x1012,
            eLOG_ENGINE_CAPTURE_THREAD_LAST			          	= 0x1013,

            /* Log the engine File IO thread informations */
            eLOG_ENGINE_FILE_IO_THREAD_FIRST			       	= 0x1020,
            eLOG_ENGINE_FILE_IO_THREAD_STATUS                   = 0x1021,
            eLOG_ENGINE_FILE_IO_THREAD_SIGNAL                   = 0x1022,
            eLOG_ENGINE_FILE_IO_THREAD_LAST			         	= 0x1024,

            /* Log the engine packet IO thread informations */
            eLOG_ENGINE_PACKET_IO_THREAD_FIRST			      	= 0x1030,
            eLOG_ENGINE_PACKET_IO_THREAD_STATUS    		      	= 0x1031,
            eLOG_ENGINE_PACKET_IO_THREAD_SIGNAL   		      	= 0x1032,
            eLOG_ENGINE_PACKET_IO_THREAD_LAST			      	= 0x1035,

            /*Log the Event Io thread engine informations*/
            eLOG_ENGINE_EVENT_THREAD_FIRST			           	= 0x1040,
            eLOG_ENGINE_EVENT_THREAD_STATUS                 	= 0x1042,
            eLOG_ENGINE_EVENT_THREAD_LAST		    	    	= 0x1043,
       

            /* MSO LOGS */

      		/* Logs the Media Streamer Object (MSO) processed API commands. */
    		eLOG_MSO_API_CMD_FIRST  			        		= 0x0000,
			eLOG_MSO_API_CMD_OPEN	    				    	= 0x0001,
			eLOG_MSO_API_CMD_CLOSE		    		        	= 0x0002,
			eLOG_MSO_API_CMD_ACTION			    	        	= 0x0003,
			eLOG_MSO_API_CMD_INFO					        	= 0x0004,
			eLOG_MSO_API_CMD_MODIFY				            	= 0x0005,
			eLOG_MSO_API_CMD_ADD_REMOTE		            		= 0x0006,
			eLOG_MSO_API_CMD_REMOVE_REMOTE				        = 0x0007,
			eLOG_MSO_API_CMD_MODIFY_REMOTE		           	    = 0x0008,
			eLOG_MSO_API_CMD_INFO_REMOTE				        = 0x0009,
            eLOG_MSO_API_CMD_LAST			                	= 0x000A,


            /* Logs the Media Stream Object (MSO) encountered errors. */
			eLOG_MSO_ERROR_FIRST					           	= 0x0100,
            eLOG_MSO_ERROR_CANNOT_OPEN_FILE			           	= 0x0101,
            eLOG_MSO_ERROR_TOO_MANY_OPEN_FILE		           	= 0x0102,
            eLOG_MSO_ERROR_FILETYPE_NOT_SUPPORTED	           	= 0x0103,
            eLOG_MSO_ERROR_CAPTURE_ERROR        	           	= 0x0104,
			eLOG_MSO_ERROR_TIMEOUT_ERROR        	           	= 0x0105,
			eLOG_MSO_ERROR_WAITING_EOF_TIMEOUT     	           	= 0x0106,
			eLOG_MSO_ERROR_RGB_DEBUG		       	           	= 0x0117,
			eLOG_MSO_ERROR_DEBUG		       					= 0x0118,
			eLOG_MSO_ERROR_LAST					                = 0x0109,

            /* Logs the Media Streamer Object (MSO)'s Level 3 debugging informations. */
			eLOG_MSO_PLAYER_TIMING_FIRST        			    = 0x0200,
			eLOG_MSO_PLAYER_TIMING_VIDEO_TIMING                 = 0x0201,
			eLOG_MSO_PLAYER_TIMING_AUDIO_TIMING                 = 0x0202,
            eLOG_MSO_PLAYER_TIMING_SEND_TIME	               	= 0x0203,
			eLOG_MSO_PLAYER_TIMING_ASYNCHRONOUS_BUFFER			= 0x0204,
            eLOG_MSO_PLAYER_TIMING_PACKET_IO_DELTA_TIME        	= 0x0205,
			eLOG_MSO_PLAYER_TIMING_STREAMER_PROC_INFO        	= 0x0206,
			eLOG_MSO_PLAYER_TIMING_LAST				           	= 0x0207,

    		/* Logs the Media Stream Object (MSO) events. */
			eLOG_MSO_PLAYER_EVENT_FIRST	        				= 0x0300,
			eLOG_MSO_PLAYER_EVENT_LOOPED						= 0x0301,
			eLOG_MSO_PLAYER_EVENT_END_OF_PLAYLIST				= 0x0302,
			eLOG_MSO_PLAYER_EVENT_MOVED_TO_NXT_FILE_IN_PLAYLIST	= 0x0303,
			eLOG_MSO_PLAYER_EVENT_REACHED_AUTO_STOP				= 0x0304,
			eLOG_MSO_PLAYER_EVENT_FILE_FLUSH_COMPLETE			= 0x0305,
			eLOG_MSO_PLAYER_EVENT_MARKER_FOUND_ON_STOP		    = 0x0309,
			eLOG_MSO_PLAYER_EVENT_LAST							= 0x030A,

			/* Logs the MSO Packet thread state machine information */
			eLOG_MSO_PACKET_IO_STATE_FIRST  		             = 0x0400,
			eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_STATE	         = 0x0401,
			eLOG_MSO_PACKET_IO_STATE_PROCESS_NEW_ACTION	         = 0x0402,
            eLOG_MSO_PACKET_IO_STATE_PROCESS_REQUEST_ACTION      = 0x0403,
            eLOG_MSO_PACKET_IO_STATE_SIGNAL_FLUSH                = 0x0404,
			eLOG_MSO_PACKET_IO_STATE_EMPTY_BUFFER		         = 0x0406,
            eLOG_MSO_PACKET_IO_STATE_LAST			             = 0x0407,

            /* Logs the MSO File IO thread information */
			eLOG_MSO_FILE_IO_STATE_FIRST  		                 = 0x0500,
            eLOG_MSO_FILE_IO_STATE_PROCESS_NEW_STATE	         = 0x0501,
			eLOG_MSO_FILE_IO_STATE_STATUS       	             = 0x0502,
			eLOG_MSO_FILE_IO_STATE_FLUSH_TERMINATE               = 0x0503,
            eLOG_MSO_FILE_IO_STATE_BUFFER_FULLNESS               = 0x0504,
            eLOG_MSO_FILE_IO_STATE_LAST			                 = 0x0505,

			/* Logs the MSO Parsing and packetizing process */
			eLOG_MSO_PACKET_IO_CONTAINER_AND_PACKET_MANAGEMENT_FIRST = 0x0601,
			eLOG_MSO_PACKET_IO_PARSE_AND_PACKETIZE_PLAY				 = 0x0602,
			eLOG_MSO_PACKET_IO_FLOW_CONTROL_LEVEL					 = 0x0603,
			eLOG_MSO_PACKET_IO_DEPACKETIZE_AND_WRITE_RECORD			 = 0x0604,
			eLOG_MSO_PACKET_IO_CONTAINER_AND_PACKET_MANAGEMENT_LAST  = 0x0605

		} tLOG_TYPE;

		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CNullStreambuf

            Description:    Basic class implementation of a "null" std::ostream buffer.
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		class CNullStreambuf : public std::streambuf 
		{ 
		public:
			void overflow(char c) 
			{ 
				mOCTMEDIA_UNREFERENCED_PARAMETER(c);
			} 
		};

#ifdef cMSDEV6_COMPILATION

        class CStreamClass
		{ 
		public:
			CStreamClass( void ) {}
			CStreamClass(std::streambuf * sb) {}
           std::streambuf* rdbuf( void* f_pNull = (void*)0 ){ return &m_NullBuf; }
		private: 
			CNullStreambuf             m_NullBuf;
		};
#else
        class CStreamClass: public std::ostream
        {
        public:
            CStreamClass(std::streambuf * sb) : 
              std::ostream(sb) 
             {
             
             }
        };
#endif
		/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CLockableOStream

            Description:    Implementation of a std::ostream with a tMEDIA_OS_LOCK
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		class CLockableOStream : public CStreamClass
		{
		public:
			CLockableOStream(std::streambuf * sb) : 
			  CStreamClass(sb)
			{
				MediaOsCreateLock( &m_hMediaOsLock );
				m_uiSystemStartTimeUs = 0;
			}

			virtual ~CLockableOStream()
			{
				MediaOsFreeLock( m_hMediaOsLock );
			}

			tMEDIA_OS_LOCK  m_hMediaOsLock;
			tOCT_UINT32     m_uiSystemStartTimeUs;
		};

        /*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
            Name:           CLogService

            Description:    Basic class utility for the logging mechanism.
          
        \*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
		class CLogService
		{
		public:
			//! Initializes a new instance of CLogService
			CLogService();

			//! Destroy an instance of CLogService
			virtual ~CLogService() {}

			/*-------------------------------------------------------------------------------------
	            MODIFY
            -------------------------------------------------------------------------------------*/
			//! Set the log output handle.
			void SetLogOutput(CLockableOStream* fi_hLogOutput) { m_hLogOutput = fi_hLogOutput; }

			//! Set the enabled log mask.
			void SetLogMask(tOCTMEDIA_FSE_LOG_MASK fi_ulLogMask) { m_ulLogMask = fi_ulLogMask; }

			/*-------------------------------------------------------------------------------------
	            INFO
            -------------------------------------------------------------------------------------*/
			//! Get the enabled log mask.
			tOCTMEDIA_FSE_LOG_MASK GetLogMask() { return m_ulLogMask; }

			//! Get the log output handle.
			CLockableOStream * GetLogOutput() { return m_hLogOutput; }

			/*-------------------------------------------------------------------------------------
	            LOGGING
            -------------------------------------------------------------------------------------*/
			//! Get and Lock the log output stream.
			virtual std::ostream& GetLog(tLOG_TYPE fi_eLogType);
			//! Unlock the log output stream.
			virtual void          ReleaseLog(tLOG_TYPE fi_eLogType);

			//! Lock the output stream print a message in the "printf" format and Unlock the log output stream.
			virtual void Log(tLOG_TYPE fi_eLogType, const char * szFormat, ...);

		private:
			CNullStreambuf                    m_NullBuf;				// Null ostream
			tOCTMEDIA_FSE_LOG_MASK            m_ulLogMask;				// Enabled log mask
			CLockableOStream                * m_hLogOutput;				// Log output's handle
			std::ostream                      m_NullOStream;			// Null Ouput stream
			std::ostream                      m_OStream;			    // Ouput stream

			bool IsLogTypeValid(tLOG_TYPE fi_eLogType);
		};

	} /* END namespace Media */

} /* END namespace Octasic */

#endif /* __OCTMEDIA_FSE_LIB_LOG_SERVICE_H__ */

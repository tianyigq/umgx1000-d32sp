/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           OctMediaFseFunctionAPI.cpp

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Octasic Media File Stream Engine (FSE) Library Function API.

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 40758 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/*****************************  INCLUDE FILES  *******************************/

#include <stdio.h>
#include <errno.h>
#include "../include/octmedia_fse_function.h"
#include "../_include/_MediaStreamEngine.h"

using namespace Octasic::Media;

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
//#define cOCTMEDIA_FORCE_LOGGING
#endif

tOCT_UINT32 g_ulNbOpenEngine     = 0;
extern tOCT_UINT32 g_ulNbBytesPerEngine;
extern tOCT_UINT32 g_ulNbBytesAllocated;
extern tOCT_UINT32 g_ulNbOpenParser;
extern tOCT_UINT32 g_ulNbOpenPacketizer;
extern tOCT_UINT32 g_ulNbOpenPlayer;
extern tOCT_UINT32 g_ulNbOpenRecorder;


/************************** FUNCTION PROTOTYPES  *****************************/

/*-------------------------------------------------------------------------------------
    File Stream Engine (FSE) object
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseCreate
*                   
*   Description:    Create a new File Stream Engine (FSE) instance.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseCreate(
    IN  tPOCTMEDIA_FSE_INST_CREATE_PARMS  f_pMediaFseInitParams,
    OUT tOCTMEDIA_FSE_HANDLE           *  f_phMediaFseInst)
{

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
#ifdef cOCTMEDIA_FORCE_LOGGING
    f_pMediaFseInitParams->ulLogMask =  cOCTMEDIA_FSE_LOG_MASK_FILE_IO_THREAD|
                                        cOCTMEDIA_FSE_LOG_MASK_CAPTURE_THREAD|
                                        cOCTMEDIA_FSE_LOG_MASK_STREAMER_THREAD|
                                        cOCTMEDIA_FSE_LOG_MASK_PACKET_IO_THREAD;	
#endif
#endif

    if( f_pMediaFseInitParams->hPktApiInst == NULL ) 
        return cOCTMEDIA_FSE_RC_PKTAPI_INST_INVALID;

    try
    {
        CMediaStreamEngine * poMediaFseInst = new CMediaStreamEngine( f_pMediaFseInitParams );

        /* return CMediaStreamEngine handle */
        *f_phMediaFseInst = reinterpret_cast<tOCTMEDIA_FSE_HANDLE>(poMediaFseInst);
    }
    catch(tOCTMEDIA_FSE_RC ulErrorRc)
	{
		return ulErrorRc;
	}

    g_ulNbOpenEngine++;
    return cOCTMEDIA_FSE_RC_OK;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseInfo
*                   
*   Description:    Retrieve the configuration settings of a File Stream Engine
*                   (FSE) instance.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseInfo(
    IN   tOCTMEDIA_FSE_HANDLE         f_hMediaFseInst,
    OUT  tPOCTMEDIA_FSE_INFO_PARMS    f_pMediaFseInfo )
{
    CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(f_hMediaFseInst);
    tOCTMEDIA_FSE_RC     ulResult       = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (FSE instance exists?) */
    if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == f_hMediaFseInst))
    {
        return cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

    if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else
    {
        f_pMediaFseInfo->hPktApiInst                 = poMediaFseInst->GetPktApiInst();
        f_pMediaFseInfo->ulMaxNumMediaStreamerObject = poMediaFseInst->GetMaxNumMSO();
    }

    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStats
*                   
*   Description:    Retrieve the statistics of a File Stream Engine (FSE) instance.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStats(
    IN  tOCTMEDIA_FSE_HANDLE        f_hMediaFseInst,
    OUT tPOCTMEDIA_FSE_STATS_PARMS  f_pMediaFseStats )
{
	CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(f_hMediaFseInst);
    tOCTMEDIA_FSE_RC     ulResult       = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (FSE instance exists?) */
    if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == f_hMediaFseInst))
    {
        return cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

    if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else
    {
        poMediaFseInst->GetEngineStats( f_pMediaFseStats );
		
	}

    return ulResult;
}



/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseTerminate
*                   
*   Description:    Terminate a File Stream Engine (FSE) instance.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseTerminate(
    tOCTMEDIA_FSE_HANDLE f_hMediaFseInst)
{
    CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(f_hMediaFseInst);
    tOCTMEDIA_FSE_RC     ulResult       = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (FSE instance exists?) */
    if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == f_hMediaFseInst))
    {
        return cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

    if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else
    {
        delete poMediaFseInst;
        g_ulNbOpenEngine--;
    }

    return ulResult;
}


/*-------------------------------------------------------------------------------------
    Media Stream PLAYER (MSP) object
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFsePlayerOpen
*                   
*   Description:    Open a Media Stream Player (MSP) object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFsePlayerOpen(
    tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_PLAYER_OPEN_RSP * f_pRsp)
{
    tOCTMEDIA_FSE_RC     ulResult       = cOCTMEDIA_FSE_RC_OK;
    CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(f_pCmd->hMediaFse);
	unsigned int		 i				= 0;

	/* Initialize return value */
	f_pRsp->hStreamerObject = cOCTMEDIA_FSE_NULL;	

    if( f_pCmd->PlayerConfig.Playlist.ulNumFiles > cOCTMEDIA_FSE_PLAYLIST_MAX_FILE ||
        f_pCmd->PlayerConfig.Playlist.ulNumFiles == 0                               )
        return cOCTMEDIA_FSE_RC_PLAYER_PLAYLIST_INVALID;
    
    for(i = 0; i < f_pCmd->PlayerConfig.Playlist.ulNumFiles; i ++ )
    {
        /*Verify that File type is correct*/
        if( f_pCmd->PlayerConfig.Playlist.aMediaFiles[i].ulFileType >= cOCTMEDIA_FSE_FILE_TYPE_ENUM_LAST )
            return cOCTMEDIA_FSE_RC_PLAYER_FILE_TYPE_INVALID;

		if( f_pCmd->PlayerConfig.Playlist.aMediaFiles[i].IoHandlers.pfnOpen ==  cOCTMEDIA_FSE_NULL	||
			f_pCmd->PlayerConfig.Playlist.aMediaFiles[i].IoHandlers.pfnClose ==  cOCTMEDIA_FSE_NULL	 ) 
		{
			/* verify that path and file name exist */
			FILE * hFile = fopen( (char*)f_pCmd->PlayerConfig.Playlist.aMediaFiles[i].szFileName , "rb");
			if( hFile == NULL )
			{
				if( errno == EMFILE )
					return cOCTMEDIA_FSE_RC_OS_ERROR_TOO_MANY_FILE_OPEN;
	   			return cOCTMEDIA_FSE_RC_OS_ERROR_CANNOT_OPEN_FILE;
			}
			fclose( hFile );
		}
    }


#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
#ifdef cOCTMEDIA_FORCE_LOGGING
    f_pCmd->PlayerConfig.ulLogMask  =   cOCTMEDIA_FSE_LOG_MASK_MSO_API_CMD |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_ERROR |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_TIMING |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_EVENT |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_PACKET_IO_STATE |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_FILE_IO_STATE;
#endif
#endif

    mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

    /* sanity check (FSE instance exists?) */
    if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hMediaFse))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else
    {
        try
        {
            CMediaStreamPlayer * poMediaStreamPlayer = poMediaFseInst->OpenMediaStreamPlayer(&f_pCmd->PlayerConfig);

            /* return the CMediaStreamPlayer handle */
            f_pRsp->hStreamerObject = reinterpret_cast<tOCTMEDIA_FSE_STREAMER_HANDLE>(poMediaStreamPlayer);
        }
        catch(tOCTMEDIA_FSE_RC ulErrorRc)
		{
			return ulErrorRc;
		}
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFsePlayerModify
*                   
*   Description:    Modify the configuration settings of a Media Stream Player
*                   (MSP) object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFsePlayerModify(
    tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD * f_pCmd)
{
    CMediaStreamPlayer * poMediaStreamPlayer = reinterpret_cast<CMediaStreamPlayer *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC     ulResult            = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Player (MSP) object exists?) */
    if(!poMediaStreamPlayer || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamPlayer));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamPlayer))
    {
        ulResult = cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStreamPlayer->GetMsoMediaInstanceOwner());

        //! \todo Verify if the file exist... 

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStreamPlayer->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->ModifyMediaStreamPlayer(poMediaStreamPlayer, f_pCmd);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFsePlayerInfo
*                   
*   Description:    Retrieve the configuration settings of a Media Stream Player
*                   (MSP) object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFsePlayerInfo(
    tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_PLAYER_INFO_RSP * f_pRsp)
{
    CMediaStreamPlayer * poMediaStreamPlayer = reinterpret_cast<CMediaStreamPlayer *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC     ulResult            = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Player (MSP) object exists?) */
    if(!poMediaStreamPlayer || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamPlayer));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamPlayer))
    {
        ulResult = cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStreamPlayer->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check on the FSE instance */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStreamPlayer->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->InfoMediaStreamPlayer(poMediaStreamPlayer, f_pRsp);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-------------------------------------------------------------------------------------
    Media Stream RECORDER (MSR) object
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseRecorderOpen
*                   
*   Description:    Open a Media Stream Recorder (MSR) object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseRecorderOpen(
    tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_RECORDER_OPEN_RSP * f_pRsp)
{
    CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(f_pCmd->hMediaFse);
    tOCTMEDIA_FSE_RC     ulResult       = cOCTMEDIA_FSE_RC_OK;

	/* Initialize return value */
	f_pRsp->hStreamerObject = cOCTMEDIA_FSE_NULL;	

	if( f_pCmd->RecorderConfig.RecordFile.MediaFile.ulFileType >= cOCTMEDIA_FSE_FILE_TYPE_ENUM_LAST )
		return cOCTMEDIA_FSE_RC_RECORDER_FILE_TYPE_INVALID;

	if( f_pCmd->RecorderConfig.RecordFile.MediaFile.IoHandlers.pfnOpen  ==  cOCTMEDIA_FSE_NULL ||
		f_pCmd->RecorderConfig.RecordFile.MediaFile.IoHandlers.pfnClose ==  cOCTMEDIA_FSE_NULL  ) 
	{
		/* verify that path and file name can be open in write mode  */
		FILE * hFile = fopen( (char*)f_pCmd->RecorderConfig.RecordFile.MediaFile.szFileName , "wb");
	    if( hFile == NULL )
		   return cOCTMEDIA_FSE_RC_RECORDER_FILENAME_INVALID;
		
		fclose( hFile );
	}

#ifndef OCT_OPT_REMOVE_INTERNAL_COMMENTS
#ifdef cOCTMEDIA_FORCE_LOGGING
    f_pCmd->RecorderConfig.ulLogMask  = cOCTMEDIA_FSE_LOG_MASK_MSO_API_CMD |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_ERROR |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_TIMING |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_PLAYER_EVENT |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_PACKET_IO_STATE |
                                        cOCTMEDIA_FSE_LOG_MASK_MSO_FILE_IO_STATE;
#endif
#endif
    if( poMediaFseInst == NULL )
        return cOCTMEDIA_FSE_RC_HANDLE_INVALID;

    mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

    /* sanity check (FSE instance exists?) */
    if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hMediaFse))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
    {
        ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
    }
    else
    {

        try
        {
            CMediaStreamRecorder * poMediaStreamRecorder = poMediaFseInst->OpenMediaStreamRecorder(&f_pCmd->RecorderConfig);

            /* return the CMediaStreamPlayer handle */
            f_pRsp->hStreamerObject = reinterpret_cast<tOCTMEDIA_FSE_STREAMER_HANDLE>(poMediaStreamRecorder);
        }
        catch(tOCTMEDIA_FSE_RC ulErrorRc)
		{
			return ulErrorRc;
		}
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseRecorderModify
*                   
*   Description:    Modify the configuration settings of a Media Stream Recorder
*                   (MSR) object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseRecorderModify(
    tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD * f_pCmd)
{
    CMediaStreamRecorder * poMediaStreamRecorder = reinterpret_cast<CMediaStreamRecorder *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC       ulResult              = cOCTMEDIA_FSE_RC_OK;

    

    /* sanity check (Media Stream Player (MSP) object exists?) */
    if(!poMediaStreamRecorder || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamRecorder));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamRecorder))
    {
        ulResult = cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStreamRecorder->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStreamRecorder->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->ModifyMediaStreamRecorder(poMediaStreamRecorder, f_pCmd);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseRecorderInfo
*                   
*   Description:    Retrieve the configuration settings of a Media Stream Recorder
*                   (MSP) object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseRecorderInfo(
    tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_RECORDER_INFO_RSP * f_pRsp)
{
    CMediaStreamRecorder * poMediaStreamRecorder = reinterpret_cast<CMediaStreamRecorder *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC       ulResult              = cOCTMEDIA_FSE_RC_OK;

     /* sanity check (Media Stream Player (MSP) object exists?) */
    if(!poMediaStreamRecorder || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamRecorder));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamRecorder))
    {
        ulResult = cOCTMEDIA_FSE_RC_RECORDER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStreamRecorder->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStreamRecorder->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->InfoMediaStreamRecorder(poMediaStreamRecorder, f_pRsp);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-------------------------------------------------------------------------------------
    Media Stream PLAYER (MSP) object
-------------------------------------------------------------------------------------*/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerClose
*                   
*   Description:    Close a Media Streamer Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerClose(
    tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD * f_pCmd)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == poMediaStream->GetMediaStreamType())
            {
                try
                {
                    poMediaFseInst->CloseMediaStreamPlayer(reinterpret_cast<CMediaStreamPlayer *>(poMediaStream));
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
            else if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER == poMediaStream->GetMediaStreamType())
            {
                try
                {
                    poMediaFseInst->CloseMediaStreamRecorder(reinterpret_cast<CMediaStreamRecorder *>(poMediaStream));
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
            else
            {
                /* error */
				ulResult = cOCTMEDIA_FSE_RC_STREAMER_INVALID_STREAM_TYPE;
            }
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerInfo
*                   
*   Description:    Retrieve the configuration settings of a Media Streamer
*                   Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerInfo(
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_RSP * f_pRsp)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        f_pRsp->ulStreamType = poMediaStream->GetMediaStreamType();
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerStart
*                   
*   Description:    Start command over a Media Streamer Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerStart(
    tOCTMEDIA_FSE_MSG_STREAMER_START_CMD * f_pCmd)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    
    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));
    
    /* sanity check (We need a remote to start streaming )*/
    if(poMediaStream->GetNbValidRemote() == 0)
	{
		return cOCTMEDIA_FSE_RC_NO_ACTIVE_REMOTE;
	}
    
    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == poMediaStream->GetMediaStreamType())
            {
                try
                {
                    poMediaFseInst->ReqActionStreamPlayer(reinterpret_cast<CMediaStreamPlayer *>(poMediaStream), eMSO_ACTION_PLAY);
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
            else if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER == poMediaStream->GetMediaStreamType())
            {
                try
                {
                    poMediaFseInst->ReqActionStreamRecorder(reinterpret_cast<CMediaStreamRecorder *>(poMediaStream), eMSO_ACTION_RECORD);
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
            else
            {
                /* error */
				ulResult = cOCTMEDIA_FSE_RC_STREAMER_INVALID_STREAM_TYPE;
            }
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerPause
*                   
*   Description:    Pause command over a Media Streamer Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerPause(
    tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD * f_pCmd)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

	/* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == poMediaStream->GetMediaStreamType())
        {
            CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

            mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

            /* sanity check (FSE instance exists?) */
            if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
            {
                ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
            }
            else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
            {
                ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
            }
            else
            {
                try
                {
                    poMediaFseInst->ReqActionStreamPlayer(reinterpret_cast<CMediaStreamPlayer *>(poMediaStream), eMSO_ACTION_PAUSE);
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
        }
        else
        {
            return cOCTMEDIA_FSE_RC_RECORDER_INVALID_CMD;
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerStop
*                   
*   Description:    Stop command over a Media Streamer Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerStop(
    tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD * f_pCmd)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));
    
    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER == poMediaStream->GetMediaStreamType())
            {
                try
                {
                    poMediaFseInst->ReqActionStreamPlayer(reinterpret_cast<CMediaStreamPlayer *>(poMediaStream), eMSO_ACTION_STOP);
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
            else if(cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER == poMediaStream->GetMediaStreamType())
            {
                try
                {
                    poMediaFseInst->ReqActionStreamRecorder(reinterpret_cast<CMediaStreamRecorder *>(poMediaStream), eMSO_ACTION_STOP);
                }
                catch(tOCTMEDIA_FSE_RC ulErrorRc)
				{
					return ulErrorRc;
				}
            }
            else
            {
                /* error */
				ulResult = cOCTMEDIA_FSE_RC_STREAMER_INVALID_STREAM_TYPE;
            }
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerStats
*                   
*   Description:    Retrieve the statistics over of a Media Streamer Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerStats(
    tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_STATS_RSP * f_pRsp)
{
	CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Streamer Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
		poMediaStream->GetStatistics(f_pCmd->ulResetStatsFlag, f_pRsp);
	}

	return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerAddRemote
*                   
*   Description:    Add a Remote child object to a Media Streamer Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerAddRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_RSP * f_pRsp)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    f_pRsp->hStreamingDest.aulHandle[0] = cOCTVC1_HANDLE_INVALID;
    f_pRsp->hStreamingDest.aulHandle[1] = 0;
    f_pRsp->hStreamingDest.aulHandle[2] = 0;
    f_pRsp->ulDestObjPort               = 0;
    f_pRsp->ulDestObjFifoId             = cOCTVC1_FIFO_ID_INVALID;

    
    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    
    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                tOCTMEDIA_FSE_STREAMER_TYPE_ENUM eStreamerType = poMediaStream->GetMediaStreamType();
            
                /*Verify remote parameter*/            
                if( eStreamerType == cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_PLAYER ) 
                {
                    if( f_pCmd->Remote.hTerm.aulHandle[0] == cOCTVC1_HANDLE_INVALID )
                        return cOCTMEDIA_FSE_RC_HANDLE_INVALID;

                    if( f_pCmd->Remote.ulMediaTrackType != cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO &&
                        f_pCmd->Remote.ulMediaTrackType != cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO )
                        return cOCTMEDIA_FSE_RC_REMOTE_TRACK_TYPE_INVALID; 

                } 
                else if( eStreamerType == cOCTMEDIA_FSE_STREAMER_TYPE_ENUM_RECORDER ) 
                {
                    if( f_pCmd->Remote.ulMediaTrackType == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_AUDIO )
                    {
                        if( f_pCmd->Remote.ulRate2x != 16000 && f_pCmd->Remote.ulRate2x != cOCTMEDIA_FSE_RATE_AUTOSET )
                            return cOCTMEDIA_FSE_RC_REMOTE_RATE_INVALID; 
    
                    } else if( f_pCmd->Remote.ulMediaTrackType == cOCTMEDIA_FSE_TRACK_TYPE_ENUM_VIDEO ) {

                        if(  f_pCmd->Remote.ulWidth == 0 || f_pCmd->Remote.ulHeight == 0  )
                            return cOCTMEDIA_FSE_RC_REMOTE_VIDEO_SIZE_INVALID;

                        if( f_pCmd->Remote.ulRate2x == 0 )
                              return cOCTMEDIA_FSE_RC_REMOTE_RATE_INVALID;

                         if( f_pCmd->Remote.ulRate2x == cOCTMEDIA_FSE_RATE_AUTOSET )
                            return cOCTMEDIA_FSE_RC_REMOTE_AUTO_RATE_NOT_SUPPORTED;
             
                    } else 
                        return cOCTMEDIA_FSE_RC_REMOTE_TRACK_TYPE_INVALID;
                }


                //! \todo sanity check: verify that the hPktApiCnct does belong to the tPOCTVC1_PKT_API_INST
                poMediaFseInst->AddRemote(poMediaStream, &f_pCmd->Remote, &f_pRsp->ulRemoteId);

				//64BITS_ISSUE
				/* set response */
                f_pRsp->hStreamingDest.aulHandle[0] = cMEDIA_STREAM_ENGINE_MAGIC_HANDLE;
                f_pRsp->hStreamingDest.aulHandle[1] = poMediaFseInst->m_ulEngineSignature;
                f_pRsp->hStreamingDest.aulHandle[2] = poMediaStream->GetMsoArrayIdx();
                f_pRsp->ulDestObjFifoId	            = f_pCmd->Remote.ulMediaTrackType;
                f_pRsp->ulDestObjPort			    = f_pCmd->Remote.ulMediaTrackId;
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerRemoveRemote
*                   
*   Description:    Remove a Remote child object from a Media Streamer
*                   Object (MSO).
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerRemoveRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD * f_pCmd)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->RemoveRemote(poMediaStream, f_pCmd->ulRemoteId);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerModifyRemote
*                   
*   Description:    Modify the configuration settings of a Remote child object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerModifyRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD * f_pCmd)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    
    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));
    
    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->ModifyRemote(poMediaStream, f_pCmd->ulRemoteId, &f_pCmd->Remote);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerInfoRemote
*                   
*   Description:    Retrieve the configuration settings of a Remote child object.
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerInfoRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_RSP * f_pRsp)
{
    CMediaStream     * poMediaStream = reinterpret_cast<CMediaStream *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC   ulResult      = cOCTMEDIA_FSE_RC_OK;

    /* sanity check (Media Stream Object (MSO) exists?) */
    if(!poMediaStream || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStream))
    {
        ulResult = cOCTMEDIA_FSE_RC_STREAMER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStream->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStream->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->InfoRemote(poMediaStream, f_pCmd->ulRemoteId, &f_pRsp->Remote);
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }

    return ulResult;
}


/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\
*   Function:       OctMediaFseStreamerRefreshRemoteBufferInfo
*                   
*   Description:    
*
*   Return:         tOCTMEDIA_FSE_RC
*
\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/
tOCTMEDIA_FSE_RC OctMediaFseStreamerRefreshRemoteBufferInfo(
    tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_RSP * f_pRsp)
{
    CMediaStreamPlayer * poMediaStreamPlayer = reinterpret_cast<CMediaStreamPlayer *>(f_pCmd->hStreamerObject);
    tOCTMEDIA_FSE_RC     ulResult            = cOCTMEDIA_FSE_RC_OK;


	mOCTMEDIA_UNREFERENCED_PARAMETER(f_pRsp);

    /* Sanity check (Media Stream Player (MSP) object exists?) */
    if(!poMediaStreamPlayer || (cOCTMEDIA_FSE_HANDLE_INVALID == f_pCmd->hStreamerObject))
    {
        return cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }

    mMEDIA_DEBUG_ASSERT(TRUE == mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamPlayer));

    if(!mMSO_MAGIC_NUMBER_IS_VALID(poMediaStreamPlayer))
    {
        ulResult = cOCTMEDIA_FSE_RC_PLAYER_HANDLE_INVALID;
    }
    else
    {
        CMediaStreamEngine * poMediaFseInst = reinterpret_cast<CMediaStreamEngine *>(poMediaStreamPlayer->GetMsoMediaInstanceOwner());

        mMEDIA_DEBUG_ASSERT(TRUE == mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst));

        /* sanity check (FSE instance exists?) */
        if(!poMediaFseInst || (cOCTMEDIA_FSE_HANDLE_INVALID == poMediaStreamPlayer->GetMsoMediaInstanceOwner()))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else if(!mFSE_MAGIC_NUMBER_IS_VALID(poMediaFseInst))
        {
            ulResult = cOCTMEDIA_FSE_RC_HANDLE_INVALID;
        }
        else
        {
            try
            {
                poMediaFseInst->RefreshRemoteFlowControl( poMediaStreamPlayer, f_pCmd );
            }
            catch(tOCTMEDIA_FSE_RC ulErrorRc)
			{
				return ulErrorRc;
			}
        }
    }
 
    return ulResult;
}

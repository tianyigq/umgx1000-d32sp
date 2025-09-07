/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File:           OctMediaFseFunctionAPI.h

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:    Octasic Media File Stream Engine (FSE) Library Function API.

This section defines the intent of the file.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_FUNCTION_API_H__
#define __OCTMEDIA_FSE_FUNCTION_API_H__

/*****************************  INCLUDE FILES  *******************************/

#include "../include/octmedia_base.h"
#include "../include/fse/octmedia_fse_api.h"
#include "../include/fse/octmedia_fse_rc.h"

#ifdef __cplusplus
extern "C" {                                    /* Assume C declarations for C++ */
#endif /* __cplusplus */

#ifndef IN
#define IN
#endif

#ifndef OUT
#define OUT
#endif



/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_INST_CREATE_PARMS
 		OctMediaFseCreate params structure

 Members:
	ulMaxNumMediaStreamerObject
	hPktApiInst
-------------------------------------------------------------------------------------*/
typedef struct
{
    tPOCTVC1_PKT_API_INST           hPktApiInst;
    tOCT_UINT32                     ulMaxNumMediaStreamerObject;
    tOCT_INT8                       szLogFileName[cOCTMEDIA_FSE_FILE_NAME_MAX_STRING_LENGTH];
    tOCTMEDIA_FSE_LOG_MASK          ulLogMask;
    tPFN_OCTMEDIA_FSE_EVENT     	pfnOctMediaFseEvent;
    tVOID_PTR	                    pEngineUserContext;

} tOCTMEDIA_FSE_INST_CREATE_PARMS, *tPOCTMEDIA_FSE_INST_CREATE_PARMS; 


#define mOCTMEDIA_FSE_INST_CREATE_PARMS_DEF(_f_pParms)                          \
{                                                                               \
	    tOCTMEDIA_FSE_INST_CREATE_PARMS *	_pParms;			                \
		_pParms = (_f_pParms);									                \
		_pParms->hPktApiInst	                = cOCTMEDIA_FSE_NULL;	        \
		_pParms->ulMaxNumMediaStreamerObject    = 100;			                \
		_pParms->ulLogMask      		        = cOCTMEDIA_FSE_LOG_MASK_NONE;	\
        _pParms->pfnOctMediaFseEvent            = cOCTMEDIA_FSE_NULL;           \
        _pParms->pEngineUserContext             = cOCTMEDIA_FSE_NULL;           \
}

/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_INFO_PARMS
 		OctMediaFseInfo params structure

 Members:
	ulMaxNumMediaStreamerObject
	hPktApiInst
-------------------------------------------------------------------------------------*/
typedef struct
{
    tOCT_UINT32              ulMaxNumMediaStreamerObject;
    tPOCTVC1_PKT_API_INST    hPktApiInst;

} tOCTMEDIA_FSE_INFO_PARMS, *tPOCTMEDIA_FSE_INFO_PARMS;


/*-------------------------------------------------------------------------------------
	tOCTMEDIA_FSE_STATS_PARMS
 		OctMediaFseStats params structure

 Members:
	dFileIoCpuUsage
	dPacketizerCpuUsage
    dStreamerCpuUsage
-------------------------------------------------------------------------------------*/
typedef struct
{
    double          dFileIoCpuUsage;
    double          dPacketizerCpuUsage;
    double          dStreamerCpuUsage;
    tOCT_UINT32     ulEventDropCnt;

} tOCTMEDIA_FSE_STATS_PARMS, *tPOCTMEDIA_FSE_STATS_PARMS;


/************************** FUNCTION PROTOTYPES  *****************************/

/*-------------------------------------------------------------------------------------
    File Stream Engine (FSE) object
-------------------------------------------------------------------------------------*/

/*
 * Function: OctMediaFseCreate
 * Summary:  Create a new File Stream Engine (FSE) instance.
 */
tOCTMEDIA_FSE_RC OctMediaFseCreate(
    IN  tPOCTMEDIA_FSE_INST_CREATE_PARMS  f_pMediaFseInitParams,
    OUT tOCTMEDIA_FSE_HANDLE           *  f_phMediaFseInst);

/*
 * Function: OctMediaFseInfo
 * Summary:  Retrieve the configuration settings of a File Stream Engine (FSE) instance.
 */
tOCTMEDIA_FSE_RC OctMediaFseInfo(
    IN   tOCTMEDIA_FSE_HANDLE         f_hMediaFseInst,
    OUT  tPOCTMEDIA_FSE_INFO_PARMS    f_pMediaFseInfo );

/*
 * Function: OctMediaFseStats
 * Summary:  Retrieve the statistics of a File Stream Engine (FSE) instance.
 */
tOCTMEDIA_FSE_RC OctMediaFseStats(
    IN  tOCTMEDIA_FSE_HANDLE        f_hMediaFseInst,
    OUT tPOCTMEDIA_FSE_STATS_PARMS  f_pMediaFseStats );

/*
 * Function: OctMediaFseTerminate
 * Summary:  Terminate a File Stream Engine (FSE) instance.
 */
tOCTMEDIA_FSE_RC OctMediaFseTerminate(
    tOCTMEDIA_FSE_HANDLE       IN     f_hMediaFseInst);


/*-------------------------------------------------------------------------------------
    Media Stream PLAYER (MSP) object
-------------------------------------------------------------------------------------*/

/*
 * Function: OctMediaFsePlayerOpen
 * Summary:  Open a Media Stream Player (MSP) object.
 */
tOCTMEDIA_FSE_RC OctMediaFsePlayerOpen(
    tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_PLAYER_OPEN_RSP * f_pRsp);

/*
 * Function: OctMediaFsePlayerModify
 * Summary:  Modify the configuration settings of a Media Stream Player (MSP) object.
 */
tOCTMEDIA_FSE_RC OctMediaFsePlayerModify(
    tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD * f_pCmd);

/*
 * Function: OctMediaFsePlayerInfo
 * Summary:  Retrieve the configuration settings of a Media Stream Player (MSP) object.
 */
tOCTMEDIA_FSE_RC OctMediaFsePlayerInfo(
    tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_PLAYER_INFO_RSP * f_pRsp);

/*-------------------------------------------------------------------------------------
    Media Stream RECORDER (MSR) object
-------------------------------------------------------------------------------------*/

/*
 * Function: OctMediaFseRecorderOpen
 * Summary:  Open a Media Stream Recorder (MSR) object.
 */
tOCTMEDIA_FSE_RC OctMediaFseRecorderOpen(
    tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_RECORDER_OPEN_RSP * f_pRsp);

/*
 * Function: OctMediaFseRecorderModify
 * Summary:  Modify the configuration settings of a Media Stream Recorder (MSR) object.
 */
tOCTMEDIA_FSE_RC OctMediaFseRecorderModify(
    tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD * f_pCmd);

/*
 * Function: OctMediaFseRecorderInfo
 * Summary:  Retrieve the configuration settings of a Media Stream Recorder (MSR) object.
 */
tOCTMEDIA_FSE_RC OctMediaFseRecorderInfo(
    tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_RECORDER_INFO_RSP * f_pRsp);

/*-------------------------------------------------------------------------------------
    Media STREAMER Object (MSO)
-------------------------------------------------------------------------------------*/

/*
 * Function: OctMediaFseStreamerClose
 * Summary:  Close a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerClose(
    tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD * f_pCmd);

/*
 * Function: OctMediaFseStreamerInfo
 * Summary:  Retrieve the configuration settings of a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerInfo(
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_RSP * f_pRsp);

/*
 * Function: OctMediaFseStreamerStart
 * Summary:  Start command over a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerStart(
    tOCTMEDIA_FSE_MSG_STREAMER_START_CMD * f_pCmd);

/*
 * Function: OctMediaFseStreamerPause
 * Summary:  Pause command over a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerPause(
    tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD * f_pCmd);

/*
 * Function: OctMediaFseStreamerStop
 * Summary:  Stop command over a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerStop(
    tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD * f_pCmd);

/*
 * Function: OctMediaFseStreamerStats
 * Summary:  Retrieve the statistics over of a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerStats(
    tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_STATS_RSP * f_pRsp);

/*
 * Function: OctMediaFseStreamerAddRemote
 * Summary:  Add a Remote child object to a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerAddRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_RSP * f_pRsp);

/*
 * Function: OctMediaFseStreamerRemoveRemote
 * Summary:  Remove a Remote child object from a Media Streamer Object (MSO).
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerRemoveRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD * f_pCmd);

/*
 * Function: OctMediaFseStreamerModifyRemote
 * Summary:  Modify the configuration settings of a Remote child object.
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerModifyRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD * f_pCmd);

/*
 * Function: OctMediaFseStreamerInfoRemote
 * Summary:  Retrieve the configuration settings of a Remote child object.
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerInfoRemote(
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_RSP * f_pRsp);


/*
 * Function: OctMediaFseStreamerRefreshRemoteBufferInfo
 * Summary:  
 */
tOCTMEDIA_FSE_RC OctMediaFseStreamerRefreshRemoteBufferInfo(
    tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD * f_pCmd,
    tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_RSP * f_pRsp);


#ifdef __cplusplus
}                                               /* End of extern "C" { */
#endif /* __cplusplus */

#endif // __OCTMEDIA_FSE_FUNCTION_API_H__

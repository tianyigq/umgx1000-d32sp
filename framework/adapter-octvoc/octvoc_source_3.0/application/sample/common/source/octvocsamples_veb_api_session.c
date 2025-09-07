/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: octvocsamples_veb_api_session.c

Copyright (c) 2014 Octasic Inc. All rights reserved.
    
Description:

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: 27374 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

/***************************  INCLUDE FILES  *********************************/

#include <stdlib.h>
#include <string.h>

/* VEB API header files */
#include "octvebapi/octvebapi.h"
#include "octvebapi/octvebapi_def.h"

/* Vocallo samples' common header files */
#include "octvocsamples_veb_api_session.h"

/***************************  PUBLIC FUNCTIONS  ******************************/

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesOpenVebApiSession

Description:    Opens a VEB API session.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesOpenVebApiSession(tPOCTVOCSAMPLES_VEB_API_INFO f_pVebApiInfo,
                                           tPOCTVC1_PKT_API_SESS        f_pPktApiSess,
                                           tOCT_UINT32                  *f_pulBoardType)
{
    tOCTVEBAPI_SESS_GET_SIZE_PARMS SessGetSizeParms;
    tOCTVEBAPI_SESS_OPEN_PARMS     SessOpenParms;
    tOCT_UINT32                    ulResult;

    mOCTVEBAPI_SESS_GET_SIZE_PARMS_DEF(&SessGetSizeParms);
    SessGetSizeParms.pSessionOpenParms = &SessOpenParms;

    mOCTVEBAPI_SESS_OPEN_PARMS_DEF(&SessOpenParms);
    SessOpenParms.pPktApiSession = f_pPktApiSess;

    /*
     * Get the size, in bytes, of the VEB API session.
     */
    ulResult = OctVebApiSessGetSize(&SessGetSizeParms);
    if (cOCTVEBAPI_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }

    /*
     * Allocate memory for the VEB API session.
     */
    f_pVebApiInfo->pVebApiSess = (tPOCTVEBAPI_SESS)malloc(SessGetSizeParms.ulRequiredSize);
    if (NULL == f_pVebApiInfo->pVebApiSess)
    {
        return cOCTVC1_PKT_API_RC_OS_ERROR;
    }

    /*
     * Open a VEB API session.
     */
    ulResult = OctVebApiSessOpen(f_pVebApiInfo->pVebApiSess, &SessOpenParms);
    if (cOCTVEBAPI_RC_OK != ulResult)
    {
        goto ErrorHandling;
    }
    *f_pulBoardType = SessOpenParms.ulBoardType;

    return cOCTVEBAPI_RC_OK;

ErrorHandling:
    if (f_pVebApiInfo->pVebApiSess)
    {
        free(f_pVebApiInfo->pVebApiSess);
        f_pVebApiInfo->pVebApiSess = NULL;
    }

    return ulResult;
}

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

Function:       OctVocSamplesCloseVebApiSession

Description:    Closes a VEB API session.

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

tOCT_UINT32 OctVocSamplesCloseVebApiSession(tPOCTVOCSAMPLES_VEB_API_INFO f_pVebApiInfo)
{
    tOCT_UINT32 ulResult;
    
    if (NULL != f_pVebApiInfo->pVebApiSess)
    {
        tOCTVEBAPI_SESS_CLOSE_PARMS SessCloseParms;

        mOCTVEBAPI_SESS_CLOSE_PARMS_DEF(&SessCloseParms);

        ulResult = OctVebApiSessClose(f_pVebApiInfo->pVebApiSess, &SessCloseParms);
        if (cOCTVEBAPI_RC_OK != ulResult)
        {
            goto ErrorHandling;
        }
        free(f_pVebApiInfo->pVebApiSess);
        f_pVebApiInfo->pVebApiSess = NULL;
    }

    return cOCTVEBAPI_RC_OK;

ErrorHandling:
    return ulResult;
}


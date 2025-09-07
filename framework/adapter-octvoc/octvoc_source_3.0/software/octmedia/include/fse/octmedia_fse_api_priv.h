/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_API_PRIV.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the definition of the FSE API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_API_PRIV_H__
#define __OCTMEDIA_FSE_API_PRIV_H__


/*****************************  INCLUDE FILES  *******************************/
#include "octmedia_fse_api.h"
#include "octmedia_fse_id_priv.h"
#include "octmedia_fse_rc_priv.h"

/************************  COMMON DEFINITIONS  *******************************/


                
                
#ifndef __OCTMEDIA_FSE_API_INOUT__
                
#ifndef IN
#define IN
#endif
#ifndef OUT
#define OUT
#endif

typedef void			*tVOID_PTR;

#define __OCTMEDIA_FSE_API_INOUT__
#endif /* __OCTMEDIA_FSE_API_INOUT__ */



              
                
                
#ifndef __OCTMEDIA_FSE_API_FCT_PTR__

/*-------------------------------------------------------------------------------------
    Callback function prototypes
-------------------------------------------------------------------------------------*/

#ifdef __cplusplus
#undef cOCTMEDIA_FSE_NULL
#define cOCTMEDIA_FSE_NULL    0
#endif

/* Event handler */
typedef void ( * tPFN_OCTMEDIA_FSE_EVENT )( tOCTMEDIA_FSE_HANDLE         f_hMediaFseInst,
                                            tVOID_PTR                    f_pEngineUserContext,
                                            tOCTMEDIA_EVENT_HEADER *     f_pEvtStruct );
                                        
                                        
typedef int *   (* tPFN_OCTMEDIA_FSE_FOPEN )       ( const char * f_szFilename, const char * f_szMode );
typedef int     (* tPFN_OCTMEDIA_FSE_FCLOSE )      ( int * f_pHandle );
typedef int     (* tPFN_OCTMEDIA_FSE_FREAD_FWRITE )( void * f_pbyData, int f_ulSize, int f_ulNbItems,  int * f_phStream);
typedef int     (* tPFN_OCTMEDIA_FSE_STAT )        ( const char * f_szPath,  struct stat *buf );

#define __OCTMEDIA_FSE_API_FCT_PTR__
#endif /* __OCTMEDIA_FSE_API_FCT_PTR__ */



              
/*****************************  METHODS  *************************************/

/***************  INCLUDE FILES WITH DEPENDENCIES ON THIS FILE  **************/
#include "octmedia_fse_evt_priv.h"

#endif /* __OCTMEDIA_FSE_API_PRIV_H__ */


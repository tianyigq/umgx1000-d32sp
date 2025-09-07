/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTPODAPI_VERSION.h

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: POD API

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Revision: 10617 $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/



#ifndef __OCTPODAPI_VERSION_H__
#define __OCTPODAPI_VERSION_H__

/*****************************  INCLUDE FILES  *******************************/
#include "../../include/octdev_types.h"


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
extern "C" {
#endif


/* The version ID is separated into the following sections:

      bit[31:25]:    Major version
      bit[24:18]:    Minor version
      bit[17:11]:    Bug fix version
      bit[10:0]:     Build number
*/
#define cOCTPODAPI_VERSION_MAJOR              1
#define cOCTPODAPI_VERSION_MINOR              0
#define cOCTPODAPI_VERSION_MAINTENANCE        24
#define cOCTPODAPI_VERSION_BUILD              0

#define cOCTPODAPI_VERSION_ID         ( (cOCTPODAPI_VERSION_MAJOR << 25) + \
										 (cOCTPODAPI_VERSION_MINOR << 18) + \
                                         (cOCTPODAPI_VERSION_MAINTENANCE << 11) + \
                                         cOCTPODAPI_VERSION_BUILD )


#define xOCTPODAPI_STRINGIFY(s) cOCTPODAPI_STRINGIFY(s)
#define cOCTPODAPI_STRINGIFY(x) #x

#define cOCTPODAPI_VERSION_STRING								\
	xOCTPODAPI_STRINGIFY(cOCTPODAPI_VERSION_MAJOR)		"."		\
	xOCTPODAPI_STRINGIFY(cOCTPODAPI_VERSION_MINOR)		"."		\
	xOCTPODAPI_STRINGIFY(cOCTPODAPI_VERSION_MAINTENANCE) "."	\
	xOCTPODAPI_STRINGIFY(cOCTPODAPI_VERSION_BUILD)


/*--------------------------------------------------------------------------
	C language
----------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif

#endif /* __OCTPODAPI_VERSION_H__ */

/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VID_VERSION.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the version of the VSPMP_VID API interface.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VID_VERSION_H__
#define __OCTVC1_VSPMP_VID_VERSION_H__


/* The version ID is separated into the following sections:

      bit[31:25]:    Major version
      bit[24:18]:    Minor version
      bit[17:11]:    Bug fix version
      bit[10:0]:     Build number
*/
#define cOCTVC1_VSPMP_VID_VERSION_MAJOR         3
#define cOCTVC1_VSPMP_VID_VERSION_MINOR         0
#define cOCTVC1_VSPMP_VID_VERSION_MAINTENANCE   1
#define cOCTVC1_VSPMP_VID_VERSION_BUILD         981

#define cOCTVC1_VSPMP_VID_VERSION_ID            ( (cOCTVC1_VSPMP_VID_VERSION_MAJOR << 25) + \
                                                  (cOCTVC1_VSPMP_VID_VERSION_MINOR << 18) + \
                                                  (cOCTVC1_VSPMP_VID_VERSION_MAINTENANCE << 11) + \
                                                  cOCTVC1_VSPMP_VID_VERSION_BUILD )

#endif /* __OCTVC1_VSPMP_VID_VERSION_H__ */


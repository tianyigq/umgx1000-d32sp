/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_VERSION.h

Copyright (c) 2015 Octasic Inc. All rights reserved.

Description: Contains the version of the FSE API interface.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit OCTVOC-02.01.10-B5-PR (2015/09/03)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_VERSION_H__
#define __OCTMEDIA_FSE_VERSION_H__


/* The version ID is separated into the following sections:

      bit[31:25]:    Major version
      bit[24:18]:    Minor version
      bit[17:11]:    Bug fix version
      bit[10:0]:     Build number
*/
#define cOCTMEDIA_FSE_VERSION_MAJOR             2
#define cOCTMEDIA_FSE_VERSION_MINOR             1
#define cOCTMEDIA_FSE_VERSION_MAINTENANCE       10
#define cOCTMEDIA_FSE_VERSION_BUILD             5

#define cOCTMEDIA_FSE_VERSION_ID                ( (cOCTMEDIA_FSE_VERSION_MAJOR << 25) + \
                                                  (cOCTMEDIA_FSE_VERSION_MINOR << 18) + \
                                                  (cOCTMEDIA_FSE_VERSION_MAINTENANCE << 11) + \
                                                  cOCTMEDIA_FSE_VERSION_BUILD )

#endif /* __OCTMEDIA_FSE_VERSION_H__ */


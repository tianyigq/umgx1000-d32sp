/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTMEDIA_FSE_DEFAULT.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the event definition of the FSE API.
             Contains the definition of the Octasic Media Stream Engine (MSE).

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTMEDIA_FSE_DEFAULT_H__
#define __OCTMEDIA_FSE_DEFAULT_H__


/*****************************  INCLUDE FILES  *******************************/
#include "octmedia_fse_api.h"

/*****************************  COMMAND DEFAULT *****************************/

/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD buf_tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hMediaFse */
   { /* PlayerConfig */
       cOCT_FALSE, /* ulLoopFlag */
       cOCT_FALSE, /* ulAsyncModeFlag */
       3000, /* ulVideoRxFifoSizeInOwords */
       { /* Playlist */
           0, /* ulNumFiles */
           cOCTMEDIA_FSE_RATE_AUTOSET, /* ulRate2x */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulWidth */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulHeight */
           { /* aMediaFiles */
               { /* aMediaFiles[0] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[1] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[2] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[3] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[4] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[5] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[6] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[7] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[8] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[9] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[10] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[11] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[12] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[13] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[14] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[15] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[16] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[17] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[18] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[19] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[20] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[21] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[22] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[23] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[24] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[25] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[26] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[27] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[28] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[29] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[30] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[31] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               }
           }
       },
       cOCTMEDIA_FSE_LOG_MASK_NONE, /* ulLogMask */
       cOCTMEDIA_FSE_EVENT_MASK_NONE, /* ulEventMask */
       0  /* pMsoUserContext */
   }
};

const tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD =
    &buf_tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD buf_tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD =
{
   0, /* hStreamerObject */
   { /* PlayerConfig */
       cOCT_FALSE, /* ulLoopFlag */
       cOCT_FALSE, /* ulAsyncModeFlag */
       3000, /* ulVideoRxFifoSizeInOwords */
       { /* Playlist */
           0, /* ulNumFiles */
           cOCTMEDIA_FSE_RATE_AUTOSET, /* ulRate2x */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulWidth */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulHeight */
           { /* aMediaFiles */
               { /* aMediaFiles[0] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[1] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[2] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[3] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[4] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[5] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[6] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[7] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[8] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[9] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[10] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[11] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[12] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[13] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[14] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[15] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[16] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[17] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[18] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[19] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[20] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[21] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[22] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[23] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[24] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[25] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[26] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[27] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[28] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[29] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[30] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               },
               { /* aMediaFiles[31] */
                   cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
                   { /* szFileName */
                       0, /* szFileName[0..255] */
                   },
                   0, /* ulUserEventId */
                   { /* IoHandlers */
                       cOCTMEDIA_FSE_NULL, /* pfnOpen */
                       cOCTMEDIA_FSE_NULL, /* pfnClose */
                       cOCTMEDIA_FSE_NULL, /* pfnRead */
                       cOCTMEDIA_FSE_NULL, /* pfnWrite */
                       cOCTMEDIA_FSE_NULL  /* pfnStat */
                   }
               }
           }
       },
       cOCTMEDIA_FSE_LOG_MASK_NONE, /* ulLogMask */
       cOCTMEDIA_FSE_EVENT_MASK_NONE, /* ulEventMask */
       0  /* pMsoUserContext */
   }
};

const tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD =
    &buf_tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD buf_tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD =
    &buf_tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_PLAYER_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD buf_tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hMediaFse */
   { /* RecorderConfig */
       { /* RecordFile */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulWidth */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulHeight */
           { /* MediaFile */
               cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
               { /* szFileName */
                   0, /* szFileName[0..255] */
               },
               0, /* ulUserEventId */
               { /* IoHandlers */
                   cOCTMEDIA_FSE_NULL, /* pfnOpen */
                   cOCTMEDIA_FSE_NULL, /* pfnClose */
                   cOCTMEDIA_FSE_NULL, /* pfnRead */
                   cOCTMEDIA_FSE_NULL, /* pfnWrite */
                   cOCTMEDIA_FSE_NULL  /* pfnStat */
               }
           }
       },
       cOCTMEDIA_FSE_LOG_MASK_NONE, /* ulLogMask */
       cOCTMEDIA_FSE_EVENT_MASK_NONE  /* ulEventMask */
   }
};

const tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD =
    &buf_tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD buf_tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD =
{
   0, /* hStreamerObject */
   { /* RecorderConfig */
       { /* RecordFile */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulWidth */
           cOCTMEDIA_FSE_SIZE_AUTOSET, /* ulHeight */
           { /* MediaFile */
               cOCTMEDIA_FSE_FILE_TYPE_ENUM_INVALID, /* ulFileType */
               { /* szFileName */
                   0, /* szFileName[0..255] */
               },
               0, /* ulUserEventId */
               { /* IoHandlers */
                   cOCTMEDIA_FSE_NULL, /* pfnOpen */
                   cOCTMEDIA_FSE_NULL, /* pfnClose */
                   cOCTMEDIA_FSE_NULL, /* pfnRead */
                   cOCTMEDIA_FSE_NULL, /* pfnWrite */
                   cOCTMEDIA_FSE_NULL  /* pfnStat */
               }
           }
       },
       cOCTMEDIA_FSE_LOG_MASK_NONE, /* ulLogMask */
       cOCTMEDIA_FSE_EVENT_MASK_NONE  /* ulEventMask */
   }
};

const tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD =
    &buf_tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD buf_tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD =
    &buf_tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_RECORDER_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_START_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_START_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_START_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_STREAMER_START_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_START_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_START_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_START_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_START_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_START_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_START_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_PAUSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID  /* hStreamerObject */
};

const tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_STOP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hStreamerObject */
   { /* Remote */
       cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID, /* ulMediaTrackType */
       0, /* ulMediaTrackId */
       { /* hTerm */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_FIFO_ID_INVALID, /* ulDestFifoId */
       0, /* hPktApiCnct */
       cOCTMEDIA_FSE_RATE_AUTOSET, /* ulRate2x */
       0, /* ulWidth */
       0  /* ulHeight */
   }
};

const tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_ADD_REMOTE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hStreamerObject */
   cOCTMEDIA_FSE_REMOTE_ID_INVALID  /* ulRemoteId */
};

const tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_REMOVE_REMOTE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hStreamerObject */
   cOCTMEDIA_FSE_REMOTE_ID_INVALID, /* ulRemoteId */
   { /* Remote */
       cOCTMEDIA_FSE_TRACK_TYPE_ENUM_INVALID, /* ulMediaTrackType */
       0, /* ulMediaTrackId */
       { /* hTerm */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_FIFO_ID_INVALID, /* ulDestFifoId */
       0, /* hPktApiCnct */
       cOCTMEDIA_FSE_RATE_AUTOSET, /* ulRate2x */
       0, /* ulWidth */
       0  /* ulHeight */
   }
};

const tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_MODIFY_REMOTE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hStreamerObject */
   cOCTMEDIA_FSE_REMOTE_ID_INVALID  /* ulRemoteId */
};

const tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_INFO_REMOTE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hStreamerObject */
   cOCT_FALSE  /* ulResetStatsFlag */
};

const tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD
----------------------------------------------------------------------------*/
#ifdef OCTMEDIA_OPT_DECLARE_DEFAULTS

const tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD buf_tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD =
{
   cOCTMEDIA_FSE_HANDLE_INVALID, /* hStreamerObject */
   0, /* ulRemoteId */
   0  /* ulDecodedRtpTimestamp */
};

const tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD =
    &buf_tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD;

#else /* OCTMEDIA_OPT_DECLARE_DEFAULTS */
extern const tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD;
#endif /* OCTMEDIA_OPT_DECLARE_DEFAULTS */

#define mOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTMEDIA_FSE_MSG_STREAMER_REFRESH_REMOTE_FLOW_CONTROL_CMD; \
    }


#endif /* __OCTMEDIA_FSE_DEFAULT_H__ */


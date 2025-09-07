/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VOC_DEFAULT.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the event definition of the VSPMP_VOC API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VOC_DEFAULT_H__
#define __OCTVC1_VSPMP_VOC_DEFAULT_H__


/*****************************  INCLUDE FILES  *******************************/
#include "octvc1_vspmp_voc_api.h"

/*****************************  COMMAND DEFAULT *****************************/

/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_DO_NOT_MODIFY, /* ulUserEventId */
   cOCTVC1_DO_NOT_MODIFY, /* ulEventMask */
   cOCTVC1_DO_NOT_MODIFY  /* ulFaxEventMask */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EVT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE  /* ulOperState */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_STATE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEcProfileModifiedFlag */
   0, /* ulAfResetFlag */
   { /* EcProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulNlpOperationMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulAfOperationMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulTailDisplacement */
       cOCTVC1_DO_NOT_MODIFY, /* ulTailLength */
       cOCTVC1_DO_NOT_MODIFY, /* ulComfortNoiseMode */
       cOCTVC1_DO_NOT_MODIFY, /* lDefaultErlDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulEchoType */
       cOCTVC1_DO_NOT_MODIFY, /* ulNlpThreshold */
       cOCTVC1_DO_NOT_MODIFY, /* ulSinSODEnableFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulMaxERLE */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_EC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* VqeProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulToneDisablerFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulToneDisablerActivationDelay */
       cOCTVC1_DO_NOT_MODIFY, /* ulDcOffsetRemovalFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxLevelControlMode */
       cOCTVC1_DO_NOT_MODIFY, /* lTxLevelControlGainDb */
       cOCTVC1_DO_NOT_MODIFY, /* lTxAutomaticLevelControlTargetDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* lTxHighLevelCompensationThresholdDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxLevelControlMode */
       cOCTVC1_DO_NOT_MODIFY, /* lRxLevelControlGainDb */
       cOCTVC1_DO_NOT_MODIFY, /* lRxAutomaticLevelControlTargetDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxGainCompressionFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lTxGainCompressionThresholdDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxNaturalListenerEnhancementFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lRxNaturalListenerEnhancementdB */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxAutomaticListenerEnhancementFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lRxAutomaticListenerEnhancementdB */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxAdaptiveNoiseReductionFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lRxAnrSnrEnhancementDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxNoiseBleachingFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxVoiceActivityDetectorEnableFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulFreqEnergyAvgWeightLog2 */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_VQE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_MC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_EC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_VQE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_MC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_EC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_VQE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_FAX_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   1, /* ulNumToneEntry */
   { /* aToneEntry */
       { /* aToneEntry[0] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[1] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[2] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[3] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[4] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[5] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[6] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[7] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[8] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[9] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[10] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[11] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[12] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[13] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[14] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       },
       { /* aToneEntry[15] */
           cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* ulToneType */
           cOCTVC1_VSPMP_VOC_TONE_EVT_MASK_PRESENT, /* ulEventMask */
           cOCT_FALSE  /* ulBargeInFlag */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TONE_DETECTOR_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   1, /* ulNumToneType */
   { /* aulToneType */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[0] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[1] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[2] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[3] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[4] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[5] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[6] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[7] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[8] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[9] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[10] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[11] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[12] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[13] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID, /* aulToneType[14] */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID  /* aulToneType[15] */
   },
   0  /* ulDisableAllFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TONE_DETECTOR_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ToneInfoGet */
       { /* hTerm */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_SUB_OBJECT_FIRST, /* ulGetMode */
       cOCTVC1_TONE_ID_ENUM_TYPE_INVALID  /* ulToneType */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_TONE_DETECTOR_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_DO_NOT_MODIFY, /* ulTxVocoderType */
   cOCTVC1_DO_NOT_MODIFY, /* ulTxEncdrRate */
   cOCTVC1_DO_NOT_MODIFY, /* ulTxOutPktSize */
   cOCTVC1_DO_NOT_MODIFY, /* ulRxInPktSize */
   cOCTVC1_DO_NOT_MODIFY, /* ulMode */
   0, /* ulMcProfileModifiedFlag */
   cOCTVC1_DO_NOT_MODIFY, /* ulEventMask */
   cOCTVC1_DO_NOT_MODIFY, /* ulFaxEventMask */
   { /* McProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterMaxPdv */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterInitialDelay */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterMinDelay */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterUnderrunLead */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterOverrunLead */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterDelayDecreaseRatio */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterDelayIncreaseMax */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxAmrFormat */
       cOCTVC1_DO_NOT_MODIFY, /* ulAmrPayloadFormatMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxG726Format */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxG729_1Format */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxG729_1MaxRate */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxFrFormat */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxCmrValue */
       { /* AmrConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulModeSetMask */
           cOCTVC1_DO_NOT_MODIFY, /* ulModeChangeNeighborFlag */
           cOCTVC1_DO_NOT_MODIFY  /* ulModeChangePeriod */
       },
       { /* EvrcConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxMaxRate */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxMinRate */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxFormat */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxModeRequest */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxInterleaveLength */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxBundlingValue */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxEncdrConfigMask */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxAnchorOperatingPoint */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxMode */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxDtxMin */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxDtxMax */
           cOCTVC1_DO_NOT_MODIFY  /* ulTxDtxHangover */
       },
       { /* SilkConfig */
           cOCTVC1_DO_NOT_MODIFY  /* ulTxMaxInternalSamplingFrequency */
       },
       { /* OpusConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxInBandFecFlag */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxExpectedPacketLossPercent */
           cOCTVC1_DO_NOT_MODIFY, /* ulRxInBandFecFlag */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxSamplingFrequency */
           cOCTVC1_DO_NOT_MODIFY  /* ulRxSamplingFrequency */
       },
       { /* TtyConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulMode */
           cOCTVC1_DO_NOT_MODIFY, /* ulBaudRate */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxBufferingDelayMs */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxStopBitLength */
           cOCTVC1_DO_NOT_MODIFY, /* lTxEnergyLevelDbm0 */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxRedundancyDepth */
           cOCTVC1_DO_NOT_MODIFY  /* ulInbandMissingTextMarker */
       },
       { /* ClearChannelConfig */
           cOCTVC1_DO_NOT_MODIFY  /* ulRxSilenceFillingPattern */
       },
       cOCTVC1_DO_NOT_MODIFY, /* ulPcmLaw */
       cOCTVC1_DO_NOT_MODIFY, /* ulVbdPktEncodingEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxEnableSilenceSuppressionFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxSidFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxSidRefreshIntervalMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxSidRefreshEnergyThreshold */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxNumScnCoefficients */
       cOCTVC1_DO_NOT_MODIFY, /* lVadThresholdDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxCngFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxPlcEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxVbdAutoSwitchMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxFaxAutoSwitchMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxPktStateAutoSwitchEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulAutoSwitchFallbackTimer */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxTransportProtocol */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxMaxRate */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxMaxJitter */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEccType */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEccDepthSignal */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEccDepthData */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxRateManagement */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxVersion */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEcmEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneModeMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRemovalMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxToneRemovalFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRelayConfigMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRelayRefreshMs */
       cOCTVC1_DO_NOT_MODIFY, /* lTxToneRegenLowFreqLevelDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* lTxToneRegenHighFreqLevelDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRegenOnTimeMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRegenOffTimeMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxToneDetectDtmfTwistPositiveDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxToneDetectDtmfTwistNegativeDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxHighPassFilterFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxPostFilterFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulLowBitstreamFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulRxLowDelayFlag */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_MC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_NONE, /* ulDisplayServiceDetectionType */
   0, /* ulDetectDtasFlag */
   5000, /* ulDeactivationTimer */
   0  /* ulEventMask */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_DETECTOR_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_DETECTOR_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   0  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_DISPLAY_SERVICE_DETECTOR_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_VOC_DISPLAY_SERVICE_TYPE_ENUM_ETSI, /* ulDisplayServiceType */
   0, /* ulMessageType */
   0, /* ulMessageLength */
   180, /* ulNumMarkBits */
   cOCT_TRUE, /* ulTransmitSeizureSignalFlag */
   0, /* ulPreTransmitDelayMs */
   -6, /* lEnergyLevel */
   0, /* ulGenerateEndEventFlag */
   0, /* ulGenerateDtasFlag */
   { /* abyMessage */
       0, /* abyMessage[0..127] */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_DISPLAY_SERVICE_GENERATE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_DISPLAY_SERVICE_GENERATE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulProfileIndex */
   0, /* ulRestoreDefaultFlag */
   { /* McProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterMaxPdv */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterInitialDelay */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterMinDelay */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterUnderrunLead */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterOverrunLead */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterDelayDecreaseRatio */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxJitterDelayIncreaseMax */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxAmrFormat */
       cOCTVC1_DO_NOT_MODIFY, /* ulAmrPayloadFormatMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxG726Format */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxG729_1Format */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxG729_1MaxRate */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxFrFormat */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxCmrValue */
       { /* AmrConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulModeSetMask */
           cOCTVC1_DO_NOT_MODIFY, /* ulModeChangeNeighborFlag */
           cOCTVC1_DO_NOT_MODIFY  /* ulModeChangePeriod */
       },
       { /* EvrcConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxMaxRate */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxMinRate */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxFormat */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxModeRequest */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxInterleaveLength */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxBundlingValue */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxEncdrConfigMask */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxAnchorOperatingPoint */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxMode */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxDtxMin */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxDtxMax */
           cOCTVC1_DO_NOT_MODIFY  /* ulTxDtxHangover */
       },
       { /* SilkConfig */
           cOCTVC1_DO_NOT_MODIFY  /* ulTxMaxInternalSamplingFrequency */
       },
       { /* OpusConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxInBandFecFlag */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxExpectedPacketLossPercent */
           cOCTVC1_DO_NOT_MODIFY, /* ulRxInBandFecFlag */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxSamplingFrequency */
           cOCTVC1_DO_NOT_MODIFY  /* ulRxSamplingFrequency */
       },
       { /* TtyConfig */
           cOCTVC1_DO_NOT_MODIFY, /* ulMode */
           cOCTVC1_DO_NOT_MODIFY, /* ulBaudRate */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxBufferingDelayMs */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxStopBitLength */
           cOCTVC1_DO_NOT_MODIFY, /* lTxEnergyLevelDbm0 */
           cOCTVC1_DO_NOT_MODIFY, /* ulTxRedundancyDepth */
           cOCTVC1_DO_NOT_MODIFY  /* ulInbandMissingTextMarker */
       },
       { /* ClearChannelConfig */
           cOCTVC1_DO_NOT_MODIFY  /* ulRxSilenceFillingPattern */
       },
       cOCTVC1_DO_NOT_MODIFY, /* ulPcmLaw */
       cOCTVC1_DO_NOT_MODIFY, /* ulVbdPktEncodingEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxEnableSilenceSuppressionFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxSidFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxSidRefreshIntervalMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxSidRefreshEnergyThreshold */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxNumScnCoefficients */
       cOCTVC1_DO_NOT_MODIFY, /* lVadThresholdDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxCngFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxPlcEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxVbdAutoSwitchMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxFaxAutoSwitchMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxPktStateAutoSwitchEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulAutoSwitchFallbackTimer */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxTransportProtocol */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxMaxRate */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxMaxJitter */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEccType */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEccDepthSignal */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEccDepthData */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxRateManagement */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxVersion */
       cOCTVC1_DO_NOT_MODIFY, /* ulFaxEcmEnableFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneModeMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRemovalMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxToneRemovalFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRelayConfigMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRelayRefreshMs */
       cOCTVC1_DO_NOT_MODIFY, /* lTxToneRegenLowFreqLevelDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* lTxToneRegenHighFreqLevelDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRegenOnTimeMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxToneRegenOffTimeMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxToneDetectDtmfTwistPositiveDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxToneDetectDtmfTwistNegativeDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxHighPassFilterFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxPostFilterFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulLowBitstreamFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulRxLowDelayFlag */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_MC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0  /* ulProfileIndex */
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_MC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulProfileIndex */
   0, /* ulRestoreDefaultFlag */
   { /* EcProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulNlpOperationMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulAfOperationMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulTailDisplacement */
       cOCTVC1_DO_NOT_MODIFY, /* ulTailLength */
       cOCTVC1_DO_NOT_MODIFY, /* ulComfortNoiseMode */
       cOCTVC1_DO_NOT_MODIFY, /* lDefaultErlDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulEchoType */
       cOCTVC1_DO_NOT_MODIFY, /* ulNlpThreshold */
       cOCTVC1_DO_NOT_MODIFY, /* ulSinSODEnableFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulMaxERLE */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_EC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0  /* ulProfileIndex */
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_EC_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulProfileIndex */
   0, /* ulRestoreDefaultFlag */
   { /* VqeProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulToneDisablerFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulToneDisablerActivationDelay */
       cOCTVC1_DO_NOT_MODIFY, /* ulDcOffsetRemovalFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxLevelControlMode */
       cOCTVC1_DO_NOT_MODIFY, /* lTxLevelControlGainDb */
       cOCTVC1_DO_NOT_MODIFY, /* lTxAutomaticLevelControlTargetDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* lTxHighLevelCompensationThresholdDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxLevelControlMode */
       cOCTVC1_DO_NOT_MODIFY, /* lRxLevelControlGainDb */
       cOCTVC1_DO_NOT_MODIFY, /* lRxAutomaticLevelControlTargetDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulTxGainCompressionFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lTxGainCompressionThresholdDbm0 */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxNaturalListenerEnhancementFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lRxNaturalListenerEnhancementdB */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxAutomaticListenerEnhancementFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lRxAutomaticListenerEnhancementdB */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxAdaptiveNoiseReductionFlag */
       cOCTVC1_DO_NOT_MODIFY, /* lRxAnrSnrEnhancementDb */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxNoiseBleachingFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulRxVoiceActivityDetectorEnableFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulFreqEnergyAvgWeightLog2 */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_VQE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0  /* ulProfileIndex */
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_VQE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulProfileIndex */
   0, /* ulRestoreDefaultFlag */
   { /* DebugProfile */
       cOCTVC1_DO_NOT_MODIFY, /* ulTapDurationMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulTapDataMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTapCtxMask */
       cOCTVC1_DO_NOT_MODIFY, /* ulTapWrapEnableFlag */
       cOCTVC1_DO_NOT_MODIFY  /* ulTraceMask */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_MODIFY_PROFILE_DEBUG_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0  /* ulProfileIndex */
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_INFO_PROFILE_DEBUG_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectCursor */
       0, /* ulIndex */
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_LIST_PROFILE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_MODULE_GET_CONFIG_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   0, /* ulProfileIndex */
   cOCTVC1_VSPMP_VOC_TERM_STATE_ENUM_VOICE, /* ulOperState */
   cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_DEFAULT_TX, /* ulRxExpectedVocoderType */
   cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64, /* ulTxVocoderType */
   cOCTVC1_VSPMP_VOC_ENCDR_RATE_DEFAULT, /* ulTxEncdrRate */
   cOCTVC1_VSPMP_VOC_TX_OUT_PKT_SIZE_AUTO, /* ulTxOutPktSize */
   cOCTVC1_VSPMP_VOC_RX_IN_PKT_SIZE_AUTO, /* ulRxInPktSize */
   cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL, /* ulMode */
   { /* aulAllowedVocoders */
       (1<<cOCTVC1_VSPMP_MEDIA_CODER_VOC_TYPE_ENUM_G711_64), /* aulAllowedVocoders[0] */
       0, /* aulAllowedVocoders[1] */
       0, /* aulAllowedVocoders[2] */
       0, /* aulAllowedVocoders[3] */
       0, /* aulAllowedVocoders[4] */
       0, /* aulAllowedVocoders[5] */
       0, /* aulAllowedVocoders[6] */
       0  /* aulAllowedVocoders[7] */
   },
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulTxTsstId */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulRxTsstId */
   160, /* ulTdmAccessInterval */
   0, /* ulEventMask */
   0, /* ulFaxEventMask */
   0, /* ulUserEventId */
   cOCT_FALSE, /* ulMonitoringEventFlag */
   0, /* ulPktTestModeFlag */
   { /* hAutoConnectTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulEventDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulForceFlag */
   { /* hTermFirst */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hTermSecond */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_CONNECT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_DISCONNECT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   1, /* ulTermPort */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_MODIFY_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectCursor */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   cOCTVC1_VSPMP_VOC_PCM_ENUM_LINEAR_8KSS, /* ulBridgePcmLinearType */
   0, /* ulNumVotingParticipant */
   cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_18_DB, /* ulPrimeAttenuation */
   cOCTVC1_VSPMP_VOC_ATTENUATION_ENUM_MINUS_18_DB, /* ulLowerSpeakerAttenuation */
   cOCT_FALSE, /* ulMonitoringEventFlag */
   0, /* ulEventMask */
   0, /* ulUserEventId */
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulEventDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hConfBridge */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hConfBridge */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hPart */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulUserEventId */
   cOCTVC1_VSPMP_VOC_CONFERENCE_PARTICIPANT_GROUP_ENUM_BASIC, /* ulParticipantGroup */
   0, /* ulMuteFlag */
   0  /* ulPrimeSpeakerFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_ADD_PARTICIPANT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hConfBridge */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hPart */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_REMOVE_PARTICIPANT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hConfBridge */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hPart */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulMuteFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_MUTE_PARTICIPANT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* SubObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST, /* ulGetMode */
       { /* hSubObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CONFERENCE_INFO_PARTICIPANT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulReadByteOffset */
   0  /* ulTapBufferReleaseFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_READ_TAP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   1000, /* ulDurationMs */
   0, /* ulTapDataMask */
   0, /* ulTapCtxMask */
   cOCT_TRUE  /* ulWrapEnableFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_TAP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCT_FALSE  /* ulTapBufferReleaseFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_TAP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID  /* hTone */
};

const tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TONE_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TONE_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   200, /* ulFrequency0 */
   0, /* ulFrequency1 */
   { /* Detection */
       5, /* ulPositiveTwist */
       9, /* ulNegativeTwist */
       23, /* ulMinDurationMs */
       10, /* ulMaxInterruptionMs */
       { /* aFrequencyFilter */
           { /* aFrequencyFilter[0] */
               10, /* ulDeviationIn */
               30, /* ulDeviationOut */
               -20, /* lLevelMinIn */
               -20, /* lLevelMinOut */
               -3, /* lSnrMinIn */
               -3  /* lSnrMinOut */
           },
           { /* aFrequencyFilter[1] */
               10, /* ulDeviationIn */
               30, /* ulDeviationOut */
               -20, /* lLevelMinIn */
               -20, /* lLevelMinOut */
               -3, /* lSnrMinIn */
               -3  /* lSnrMinOut */
           }
       }
   },
   { /* Playout */
       0  /* lTwist */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID  /* hUserTone */
};

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectCursor */
       0, /* hObject */
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID  /* hUserTone */
};

const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_USER_TONE_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   16  /* ulMaxPlayoutEntry */
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID  /* hPlaylist */
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectCursor */
       0, /* hObject */
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID  /* hPlaylist */
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID, /* hPlaylist */
   cOCT_FALSE, /* ulResetFlag */
   1, /* ulNumPlayoutEntry */
   { /* aPlayoutEntry */
       { /* aPlayoutEntry[0] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[1] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[2] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[3] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[4] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[5] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[6] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[7] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[8] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[9] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[10] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[11] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[12] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[13] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[14] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[15] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* SubObjectIdGet */
       0, /* hObject */
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST, /* ulGetMode */
       0  /* ulSubObjectId */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_LIST_ENTRY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_HANDLE_INVALID, /* hPlaylist */
   0  /* ulEntryIndex */
};

const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_PLAYLIST_INFO_ENTRY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulUserEventId */
   cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX, /* ulPlayoutDirection */
   cOCT_FALSE, /* ulRepeatForeverFlag */
   cOCT_FALSE, /* ulForceStartFlag */
   cOCT_FALSE, /* ulMixVoiceFlag */
   1, /* ulNumPlayoutEntry */
   { /* aPlayoutEntry */
       { /* aPlayoutEntry[0] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[1] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[2] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[3] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[4] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[5] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[6] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[7] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[8] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[9] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[10] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[11] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[12] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[13] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[14] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       },
       { /* aPlayoutEntry[15] */
           0, /* hEntry */
           0, /* ulEntryIndex */
           0, /* ulPlayoutInitialOffsetMs */
           100, /* ulPlayoutDurationMs */
           0, /* ulSilenceDurationMs */
           cOCT_FALSE, /* ulRepeatForeverFlag */
           0  /* lGainDb */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulUserEventId */
   cOCTVC1_VSPMP_VOC_PLAYOUT_DIR_ENUM_TX, /* ulPlayoutDirection */
   cOCT_FALSE, /* ulRepeatForeverFlag */
   cOCT_FALSE, /* ulForceStartFlag */
   cOCTVC1_HANDLE_INVALID  /* hPlaylist */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_START_PLAYOUT_FROM_PLAYLIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STOP_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_PAUSE_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* lResumeOffsetMs */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_RESUME_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_STATS_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hTermRecorder */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_VOC_TERM_RECORD_MODE_ENUM_RXTX  /* ulRecordMode */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_ADD_RECORDER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* hRecorder */
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_REMOVE_RECORDER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* SubObjectIdGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST, /* ulGetMode */
       0  /* ulSubObjectId */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TERM_INFO_RECORDER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulFirstRxTsstId */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulFirstTxTsstId */
   cOCTVC1_VSPMP_VOC_TRAU_FRAMER1_SAMPLING_PERIOD_ENUM_10MS, /* ulSamplingPeriodMs */
   cOCT_FALSE, /* ulMonitoringEventFlag */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulEventDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTrauFramer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hTrauFramer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_TRAU_FRAMER1_MODIFY_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulTsstId */
   cOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM_SYNCHRONOUS, /* ulFramingMode */
   cOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM_16_BIT, /* ulFcsLength */
   cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE, /* ulMinOutputFrameSize */
   cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE, /* ulMaxOutputFrameSize */
   cOCT_FALSE, /* ulMonitoringEventFlag */
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulDestObjFifoId */
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulEventDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hHdlcRxTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   cOCT_FALSE  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hHdlcRxTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_RX_TERM_MODIFY_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulTsstId */
   cOCTVC1_VSPMP_VOC_HDLC_TERM_FRAMING_MODE_ENUM_SYNCHRONOUS, /* ulFramingMode */
   cOCTVC1_VSPMP_VOC_HDLC_TERM_FCS_LENGTH_ENUM_16_BIT, /* ulFcsLength */
   cOCTVC1_VSPMP_VOC_HDLC_MIN_FRAME_SIZE, /* ulMinInputFrameSize */
   cOCTVC1_VSPMP_VOC_HDLC_MAX_FRAME_SIZE, /* ulMaxInputFrameSize */
   cOCTVC1_VSPMP_VOC_HDLC_MAX_INPUT_BUFFER_BYTE_SIZE, /* ulInputFrameBufferByteSize */
   cOCT_TRUE, /* ulMergeOpenCloseFlags */
   cOCT_FALSE, /* ulMonitoringEventFlag */
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulEventDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hHdlcTxTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   },
   cOCT_FALSE  /* ulResetStatsFlag */
};

const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_HDLC_TX_TERM_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulRxTsstId */
   cOCTVC1_VSPMP_VOC_INVALID_TSST, /* ulTxTsstId */
   cOCTVC1_VSPMP_VOC_CAS_TERM_TRUNK_TYPE_ENUM_E1, /* ulTrunkType */
   cOCTVC1_VSPMP_VOC_CAS_TERM_ALARM_MASK_DISABLE, /* ulTxAlarmState */
   7, /* ulTxSpareBits */
   { /* aulTxChannelValue */
       0xD, /* aulTxChannelValue[0] */
       0xD, /* aulTxChannelValue[1] */
       0xD, /* aulTxChannelValue[2] */
       0xD, /* aulTxChannelValue[3] */
       0xD, /* aulTxChannelValue[4] */
       0xD, /* aulTxChannelValue[5] */
       0xD, /* aulTxChannelValue[6] */
       0xD, /* aulTxChannelValue[7] */
       0xD, /* aulTxChannelValue[8] */
       0xD, /* aulTxChannelValue[9] */
       0xD, /* aulTxChannelValue[10] */
       0xD, /* aulTxChannelValue[11] */
       0xD, /* aulTxChannelValue[12] */
       0xD, /* aulTxChannelValue[13] */
       0xD, /* aulTxChannelValue[14] */
       0xD, /* aulTxChannelValue[15] */
       0xD, /* aulTxChannelValue[16] */
       0xD, /* aulTxChannelValue[17] */
       0xD, /* aulTxChannelValue[18] */
       0xD, /* aulTxChannelValue[19] */
       0xD, /* aulTxChannelValue[20] */
       0xD, /* aulTxChannelValue[21] */
       0xD, /* aulTxChannelValue[22] */
       0xD, /* aulTxChannelValue[23] */
       0xD, /* aulTxChannelValue[24] */
       0xD, /* aulTxChannelValue[25] */
       0xD, /* aulTxChannelValue[26] */
       0xD, /* aulTxChannelValue[27] */
       0xD, /* aulTxChannelValue[28] */
       0xD  /* aulTxChannelValue[29] */
   },
   1, /* ulRxPersistence */
   cOCTVC1_VSPMP_VOC_CAS_TERM_BIT_MASK_ALL, /* ulRxChangeBitMask */
   cOCTVC1_VSPMP_VOC_CAS_TERM_EVT_MASK_NONE, /* ulEventMask */
   0, /* ulUserEventId */
   cOCT_FALSE, /* ulMonitoringEventFlag */
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID  /* ulEventDestObjFifoId */
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hCasTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* ObjectGet */
       { /* hObject */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       cOCTVC1_OBJECT_CURSOR_ENUM_FIRST  /* ulGetMode */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hCasTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_DO_NOT_MODIFY, /* ulTxAlarmState */
   cOCTVC1_DO_NOT_MODIFY, /* ulTxSpareBits */
   { /* aulTxChannelValue */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[0] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[1] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[2] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[3] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[4] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[5] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[6] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[7] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[8] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[9] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[10] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[11] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[12] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[13] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[14] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[15] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[16] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[17] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[18] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[19] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[20] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[21] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[22] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[23] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[24] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[25] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[26] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[27] */
       cOCTVC1_DO_NOT_MODIFY, /* aulTxChannelValue[28] */
       cOCTVC1_DO_NOT_MODIFY  /* aulTxChannelValue[29] */
   }
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hCasTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulChannelNumber */
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STATS_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hCasTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulChannelNumber */
   cOCT_FALSE, /* ulForceStartFlag */
   0, /* ulNumCasPlayoutEntry */
   { /* aCasPlayoutEntry */
       { /* aCasPlayoutEntry[0] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[1] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[2] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[3] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[4] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[5] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[6] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[7] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[8] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[9] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[10] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[11] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[12] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[13] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[14] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       },
       { /* aCasPlayoutEntry[15] */
           0, /* ulTxChannelValue */
           0  /* ulDurationMs */
       }
   },
   0  /* ulNumCasPlayoutRepeat */
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_START_PLAYOUT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hCasTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0  /* ulChannelNumber */
};

const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD =
    &buf_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VOC_MSG_CAS_TERM_STOP_PLAYOUT_CMD; \
    }


#endif /* __OCTVC1_VSPMP_VOC_DEFAULT_H__ */


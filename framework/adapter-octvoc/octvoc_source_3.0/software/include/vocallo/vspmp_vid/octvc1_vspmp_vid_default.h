/*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*\

File: OCTVC1_VSPMP_VID_DEFAULT.h

Copyright (c) 2014 Octasic Inc. All rights reserved.

Description: Contains the event definition of the VSPMP_VID API.
             Contains the definition related to the Vocallo Video API.

This source code is Octasic Confidential. Use of and access to this code
is covered by the Octasic Device Enabling Software License Agreement.
Acknowledgement of the Octasic Device Enabling Software License was
required for access to this code. A copy was also provided with the release.

Release: Vocallo Software Development Kit VOCALLO_MGW-03.00.01-B981 (2014/12/11)

$Octasic_Revision: $

\*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*-*/

#ifndef __OCTVC1_VSPMP_VID_DEFAULT_H__
#define __OCTVC1_VSPMP_VID_DEFAULT_H__


/*****************************  INCLUDE FILES  *******************************/
#include "octvc1_vspmp_vid_api.h"

/*****************************  STRUCTURE DEFAULT *****************************/

/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG buf_tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG =
{
   cOCT_TRUE, /* ulDeinterlacerEnableFlag */
   0  /* ulReserved0 */
};

const tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_MPEG2_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG buf_tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG =
{
   cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429  /* ulPacketType */
};

const tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_DECODER_H263_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_H263_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG buf_tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG =
{
   1, /* ulReserved0 */
   cOCTVC1_DO_NOT_MODIFY, /* ulUseDataPartitionedFlag */
   cOCTVC1_DO_NOT_MODIFY, /* ulUseReversibleVlcFlag */
   cOCT_FALSE, /* ulUpdateDecoderWithInputBitstreamHeader */
   { /* BitstreamHeader */
       0, /* ulBitstreamHeaderDataByteSize */
       { /* abyBitstreamHeaderData */
           0, /* abyBitstreamHeaderData[0..123] */
       }
   }
};

const tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_MPEG4_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG buf_tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG =
{
   1, /* ulMaxNumRefFrm */
   cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX, /* ulInputBitstreamHeaderFormat */
   cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX, /* ulOutputBitstreamHeaderFormat */
   cOCT_FALSE, /* ulUpdateDecoderWithInputBitstreamHeader */
   { /* BitstreamHeader */
       0, /* ulBitstreamHeaderDataByteSize */
       { /* abyBitstreamHeaderData */
           0, /* abyBitstreamHeaderData[0..123] */
       }
   }
};

const tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_DECODER_H264_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_H264_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG buf_tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG =
{
   cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED  /* ulPacketType */
};

const tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_DECODER_RAW_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG buf_tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG =
{
   cOCTVOCNET_PKT_D_TYPE_ENUM_H263_RTP_RFC2429, /* ulPacketType */
   cOCT_TRUE  /* ulPacketizeAtGobBoundary */
};

const tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_H263_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG buf_tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG =
{
   cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_AUTOSET, /* ulCodecLevel */
   0, /* ulReserved0 */
   0, /* ulReserved1 */
   0, /* ulReserved2 */
   0, /* ulReserved3 */
   { /* BitstreamHeader */
       0, /* ulBitstreamHeaderDataByteSize */
       { /* abyBitstreamHeaderData */
           0, /* abyBitstreamHeaderData[0..123] */
       }
   }
};

const tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_MPEG4_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG buf_tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG =
{
   cOCTVC1_VSPMP_VID_CODEC_H264_PROFILE_IDC_ENUM_BASELINE, /* ulCodecProfileIdc */
   cOCTVC1_VSPMP_VID_CODEC_H264_LEVEL_ENUM_AUTOSET, /* ulCodecLevel */
   cOCT_FALSE, /* ulUseFragmentedNaluTypeAPacket */
   cOCT_FALSE, /* ulDeblockingFilterEnableFlag */
   cOCTVC1_VSPMP_VID_H264_BITSTREAM_HEADER_FORMAT_ENUM_HEX, /* ulOutputBitstreamHeaderFormat */
   { /* BitstreamHeader */
       0, /* ulBitstreamHeaderDataByteSize */
       { /* abyBitstreamHeaderData */
           0, /* abyBitstreamHeaderData[0..123] */
       }
   }
};

const tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_H264_CONFIG; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG buf_tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG =
{
   cOCTVOCNET_PKT_D_TYPE_ENUM_RAW_YUV_EXTENDED  /* ulPacketType */
};

const tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG =
    &buf_tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_ENCODER_RAW_CONFIG; \
    }

/*****************************  COMMAND DEFAULT *****************************/

/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   0, /* ulEventMask */
   0, /* ulDebugFwdEventMask */
   0, /* ulUserEventId */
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
   cOCTVC1_FIFO_ID_INVALID, /* ulEventDestObjFifoId */
   { /* EncoderConfig */
       352, /* ulOutputWidth */
       288, /* ulOutputHeight */
       30, /* ulOutputFramesPerSecond2x */
       1400, /* ulMaxVideoPacketSizeInBytes */
       384000, /* ulEncodingBitRate */
       cOCTVC1_VSPMP_VID_MIN_QP_AUTOSET, /* ulMinQPAllowed */
       cOCTVC1_VSPMP_VID_MAX_QP_AUTOSET, /* ulMaxQPAllowed */
       90, /* ulIntraFrameRefresh */
       0, /* ulPacketHeaderSize */
       cOCTVC1_VSPMP_VID_INTRA_REFRESH_MODE_ENUM_FIXED, /* ulIntraRefreshMode */
       cOCT_TRUE, /* ulIntraRefreshWithBitstreamConfigHeaderFlag */
       cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4, /* ulMediaCoderType */
       { /* EncoderSpecificConfig */
           { /* Mpeg4EncoderConfig */
               cOCTVC1_VSPMP_VID_CODEC_MPEG4_LEVEL_ENUM_AUTOSET, /* ulCodecLevel */
               0, /* ulReserved0 */
               0, /* ulReserved1 */
               0, /* ulReserved2 */
               0, /* ulReserved3 */
               { /* BitstreamHeader */
                   0, /* ulBitstreamHeaderDataByteSize */
                   { /* abyBitstreamHeaderData */
                       0, /* abyBitstreamHeaderData[0..123] */
                   }
               }
           }
       }
   },
   { /* aEffectConfig */
       { /* aEffectConfig[0] */
           cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_NO_EFFECT, /* ulEffectType */
           0, /* ulEffectEnabledFlag */
           { /* EffectSpecificConfig */
               { /* EffectLumaKeyerConfig */
                   254, /* ulLumaKeyThreshold */
                   255  /* ulLumaKeyCutoff */
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD buf_tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD buf_tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulForceFlag */
   { /* hSourceTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hDestinationTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_CONNECT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD buf_tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_DISCONNECT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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
   cOCTVC1_DO_NOT_MODIFY, /* ulEventMask */
   cOCTVC1_DO_NOT_MODIFY, /* ulDebugFwdEventMask */
   0, /* ulUserEventId */
   0, /* ulJitterBufferConfigModifyFlag */
   { /* JitterBufferConfig */
       cOCTVC1_DO_NOT_MODIFY, /* ulJitterMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulInitialDelayInMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulAdaptiveJitterMinDelayInMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulStaticJitterOverrunBoundaryInMs */
       cOCTVC1_DO_NOT_MODIFY, /* ulStaticJitterUnderrunBoundaryInMs */
       cOCTVC1_DO_NOT_MODIFY  /* ulStaticJitterUnderrunAdjustmentInMs */
   },
   0, /* ulDecoderConfigModifyFlag */
   { /* DecoderConfig */
       cOCTVC1_DO_NOT_MODIFY, /* ulInputFramesPerSecond2x */
       cOCTVC1_DO_NOT_MODIFY, /* ulInputWidth */
       cOCTVC1_DO_NOT_MODIFY, /* ulInputHeight */
       cOCTVC1_DO_NOT_MODIFY, /* ulMediaCoderType */
       { /* DecoderSpecificConfig */
           { /* Mpeg4DecoderConfig */
               cOCTVC1_DO_NOT_MODIFY, /* ulReserved0 */
               cOCTVC1_DO_NOT_MODIFY, /* ulUseDataPartitionedFlag */
               cOCTVC1_DO_NOT_MODIFY, /* ulUseReversibleVlcFlag */
               cOCTVC1_DO_NOT_MODIFY, /* ulUpdateDecoderWithInputBitstreamHeader */
               { /* BitstreamHeader */
                   cOCTVC1_DO_NOT_MODIFY, /* ulBitstreamHeaderDataByteSize */
                   { /* abyBitstreamHeaderData */
                       (cOCTVC1_DO_NOT_MODIFY & 0xFF), /* abyBitstreamHeaderData[0..123] */
                   }
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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
   cOCTVC1_DO_NOT_MODIFY, /* ulEventMask */
   cOCTVC1_DO_NOT_MODIFY, /* ulDebugFwdEventMask */
   0, /* ulUserEventId */
   cOCTVC1_DO_NOT_MODIFY, /* ulForceIntraFrameFlag */
   cOCTVC1_DO_NOT_MODIFY, /* ulForceBitstreamConfigHeader */
   0, /* ulEncoderConfigModifyFlag */
   { /* EncoderConfig */
       cOCTVC1_DO_NOT_MODIFY, /* ulOutputWidth */
       cOCTVC1_DO_NOT_MODIFY, /* ulOutputHeight */
       cOCTVC1_DO_NOT_MODIFY, /* ulOutputFramesPerSecond2x */
       cOCTVC1_DO_NOT_MODIFY, /* ulMaxVideoPacketSizeInBytes */
       cOCTVC1_DO_NOT_MODIFY, /* ulEncodingBitRate */
       cOCTVC1_DO_NOT_MODIFY, /* ulMinQPAllowed */
       cOCTVC1_DO_NOT_MODIFY, /* ulMaxQPAllowed */
       cOCTVC1_DO_NOT_MODIFY, /* ulIntraFrameRefresh */
       cOCTVC1_DO_NOT_MODIFY, /* ulPacketHeaderSize */
       cOCTVC1_DO_NOT_MODIFY, /* ulIntraRefreshMode */
       cOCTVC1_DO_NOT_MODIFY, /* ulIntraRefreshWithBitstreamConfigHeaderFlag */
       cOCTVC1_DO_NOT_MODIFY, /* ulMediaCoderType */
       { /* EncoderSpecificConfig */
           { /* Mpeg4EncoderConfig */
               cOCTVC1_DO_NOT_MODIFY, /* ulCodecLevel */
               cOCTVC1_DO_NOT_MODIFY, /* ulReserved0 */
               cOCTVC1_DO_NOT_MODIFY, /* ulReserved1 */
               cOCTVC1_DO_NOT_MODIFY, /* ulReserved2 */
               cOCTVC1_DO_NOT_MODIFY, /* ulReserved3 */
               { /* BitstreamHeader */
                   cOCTVC1_DO_NOT_MODIFY, /* ulBitstreamHeaderDataByteSize */
                   { /* abyBitstreamHeaderData */
                       (cOCTVC1_DO_NOT_MODIFY & 0xFF), /* abyBitstreamHeaderData[0..123] */
                   }
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD buf_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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
   cOCTVC1_DO_NOT_MODIFY  /* ulDebugFwdEventMask */
};

const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_EVT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD buf_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD buf_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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
   cOCTVC1_DO_NOT_MODIFY  /* ulMode */
};

const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TERM_MODIFY_MODE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_TX_TERM_LIST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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
   cOCTVC1_DO_NOT_MODIFY  /* ulPacketLossConcealmentMode */
};

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_MODIFY_TEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_INFO_TEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_DO_NOT_MODIFY, /* ulEventMask */
   cOCTVC1_DO_NOT_MODIFY, /* ulDebugFwdEventMask */
   cOCTVC1_DO_NOT_MODIFY, /* ulUserEventId */
   cOCTVC1_DO_NOT_MODIFY, /* ulFrameRateSyncMask */
   cOCT_FALSE, /* ulForceMixerUpdateFlag */
   0, /* ulBgLayerConfigModifyFlag */
   { /* BgLayerConfig */
       { /* Color */
           cOCTVC1_DO_NOT_MODIFY, /* ulColorSpaceType */
           cOCTVC1_DO_NOT_MODIFY, /* ulComp1 */
           cOCTVC1_DO_NOT_MODIFY, /* ulComp2 */
           cOCTVC1_DO_NOT_MODIFY  /* ulComp3 */
       },
       { /* hInput */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               cOCTVC1_DO_NOT_MODIFY, /* aulHandle[1] */
               cOCTVC1_DO_NOT_MODIFY  /* aulHandle[2] */
           }
       },
       { /* aEffectConfig */
           { /* aEffectConfig[0] */
               cOCTVC1_DO_NOT_MODIFY, /* ulEffectType */
               cOCTVC1_DO_NOT_MODIFY, /* ulEffectEnabledFlag */
               { /* EffectSpecificConfig */
                   { /* EffectLumaKeyerConfig */
                       cOCTVC1_DO_NOT_MODIFY, /* ulLumaKeyThreshold */
                       cOCTVC1_DO_NOT_MODIFY  /* ulLumaKeyCutoff */
                   }
               }
           }
       }
   },
   { /* aulDisplayOrder */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[0] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[1] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[2] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[3] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[4] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[5] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[6] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[7] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[8] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[9] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[10] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[11] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[12] */
       cOCTVC1_DO_NOT_MODIFY, /* aulDisplayOrder[13] */
       cOCTVC1_DO_NOT_MODIFY  /* aulDisplayOrder[14] */
   }
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_STATS_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   0, /* ulEventMask */
   0, /* ulDebugFwdEventMask */
   0, /* ulUserEventId */
   { /* hAutoConnectTxTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulEventDestObjFifoId */
   352, /* ulOutputWidth */
   288, /* ulOutputHeight */
   cOCTVC1_VSPMP_VID_MIXER_FRAMERATE_SYNC_MASK_NONE, /* ulFrameRateSyncMask */
   cOCT_FALSE, /* ulForceMixerUpdateFlag */
   { /* BgLayerConfig */
       { /* Color */
           cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_RGB, /* ulColorSpaceType */
           0, /* ulComp1 */
           0, /* ulComp2 */
           0  /* ulComp3 */
       },
       { /* hInput */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       { /* aEffectConfig */
           { /* aEffectConfig[0] */
               cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_NO_EFFECT, /* ulEffectType */
               0, /* ulEffectEnabledFlag */
               { /* EffectSpecificConfig */
                   { /* EffectLumaKeyerConfig */
                       254, /* ulLumaKeyThreshold */
                       255  /* ulLumaKeyCutoff */
                   }
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_AUTO_SET, /* ulLayerId */
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulUserEventId */
   cOCT_FALSE, /* ulForceMixerUpdateFlag */
   { /* LayerConfig */
       { /* Color */
           cOCTVC1_VSPMP_VID_COLOR_SPACE_TYPE_ENUM_RGB, /* ulColorSpaceType */
           0, /* ulComp1 */
           0, /* ulComp2 */
           0  /* ulComp3 */
       },
       { /* hInput */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               0, /* aulHandle[1] */
               0  /* aulHandle[2] */
           }
       },
       352, /* ulDestWidth */
       288, /* ulDestHeight */
       0, /* lDestTopLeftPosX */
       0, /* lDestTopLeftPosY */
       1024, /* ulLayerOpacity */
       cOCT_TRUE, /* ulDisplayLayerFlag */
       { /* aEffectConfig */
           { /* aEffectConfig[0] */
               cOCTVC1_VSPMP_VID_EFFECT_TYPE_ENUM_NO_EFFECT, /* ulEffectType */
               0, /* ulEffectEnabledFlag */
               { /* EffectSpecificConfig */
                   { /* EffectLumaKeyerConfig */
                       254, /* ulLumaKeyThreshold */
                       255  /* ulLumaKeyCutoff */
                   }
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_ADD_LAYER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_INVALID, /* ulLayerId */
   cOCT_FALSE  /* ulForceMixerUpdateFlag */
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_REMOVE_LAYER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_VID_MIXER_LAYER_ID_INVALID, /* ulLayerId */
   cOCT_FALSE, /* ulForceMixerUpdateFlag */
   { /* LayerConfig */
       { /* Color */
           cOCTVC1_DO_NOT_MODIFY, /* ulColorSpaceType */
           cOCTVC1_DO_NOT_MODIFY, /* ulComp1 */
           cOCTVC1_DO_NOT_MODIFY, /* ulComp2 */
           cOCTVC1_DO_NOT_MODIFY  /* ulComp3 */
       },
       { /* hInput */
           { /* aulHandle */
               cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
               cOCTVC1_DO_NOT_MODIFY, /* aulHandle[1] */
               cOCTVC1_DO_NOT_MODIFY  /* aulHandle[2] */
           }
       },
       cOCTVC1_DO_NOT_MODIFY, /* ulDestWidth */
       cOCTVC1_DO_NOT_MODIFY, /* ulDestHeight */
       cOCTVC1_DO_NOT_MODIFY, /* lDestTopLeftPosX */
       cOCTVC1_DO_NOT_MODIFY, /* lDestTopLeftPosY */
       cOCTVC1_DO_NOT_MODIFY, /* ulLayerOpacity */
       cOCTVC1_DO_NOT_MODIFY, /* ulDisplayLayerFlag */
       { /* aEffectConfig */
           { /* aEffectConfig[0] */
               cOCTVC1_DO_NOT_MODIFY, /* ulEffectType */
               cOCTVC1_DO_NOT_MODIFY, /* ulEffectEnabledFlag */
               { /* EffectSpecificConfig */
                   { /* EffectLumaKeyerConfig */
                       cOCTVC1_DO_NOT_MODIFY, /* ulLumaKeyThreshold */
                       cOCTVC1_DO_NOT_MODIFY  /* ulLumaKeyCutoff */
                   }
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_LAYER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_INFO_LAYER_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   0, /* ulUserId */
   cOCTVC1_VSPMP_VID_IGNORE_RESOLUTION, /* ulWidth */
   cOCTVC1_VSPMP_VID_IGNORE_RESOLUTION, /* ulHeight */
   0, /* ulFileSizeInBytes */
   cOCTVC1_VSPMP_VID_GRAPHIC_FILE_FORMAT_ENUM_BMP_RGB_24BITS  /* ulFileFormat */
};

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_OPEN_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hGraphic */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_CLOSE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hGraphic */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulWriteByteLength */
   { /* abyWriteData */
       0, /* abyWriteData[0..1343] */
   }
};

const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_GRAPHIC_WRITE_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD buf_tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   }
};

const tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MODULE_GET_CONFIG_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_DO_NOT_MODIFY, /* ulUserEventId */
   cOCTVC1_DO_NOT_MODIFY, /* ulEventMask */
   cOCTVC1_DO_NOT_MODIFY  /* ulDebugFwdEventMask */
};

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_EVT_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hMixer */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   256, /* ulMixerPort */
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

const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_MIXER_MODIFY_DEST_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   { /* hRxTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hTxTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   cOCTVC1_VSPMP_TERM_MODE_ENUM_NORMAL  /* ulMode */
};

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_GROUP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_UNGROUP_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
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

const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RXTX_TERM_INFO_CMD; \
    }


/*--------------------------------------------------------------------------
    tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD
----------------------------------------------------------------------------*/
#ifdef OCTVC1_OPT_DECLARE_DEFAULTS

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD =
{
   { /* Header */
       ((sizeof(tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD)<<cOCTVC1_MSG_LENGTH_BIT_OFFSET)&cOCTVC1_MSG_LENGTH_BIT_MASK), /* ulLength */
       0, /* ulTransactionId */
       ((cOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CID<<cOCTVC1_MSG_ID_BIT_OFFSET)&cOCTVC1_MSG_ID_BIT_MASK), /* ul_Type_R_CmdId */
       0, /* ulSessionId */
       0, /* ulReturnCode */
       0  /* ulUserInfo */
   },
   1, /* hVspMgrProcess */
   0, /* ulEventMask */
   0, /* ulDebugFwdEventMask */
   0, /* ulUserEventId */
   { /* hAutoConnectTerm */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   { /* hEventDestObj */
       { /* aulHandle */
           cOCTVC1_HANDLE_INVALID, /* aulHandle[0] */
           0, /* aulHandle[1] */
           0  /* aulHandle[2] */
       }
   },
   0, /* ulEventDestObjPort */
   cOCTVC1_FIFO_ID_INVALID, /* ulEventDestObjFifoId */
   cOCTVC1_VSPMP_VID_TERM_PROCESSING_MODE_ENUM_SYNCHRONOUS, /* ulProcessingMode */
   { /* JitterBufferConfig */
       cOCTVC1_VSPMP_VID_JITTER_MODE_ENUM_ADAPTIVE, /* ulJitterMode */
       250, /* ulInitialDelayInMs */
       120, /* ulAdaptiveJitterMinDelayInMs */
       500, /* ulStaticJitterOverrunBoundaryInMs */
       120, /* ulStaticJitterUnderrunBoundaryInMs */
       10  /* ulStaticJitterUnderrunAdjustmentInMs */
   },
   { /* DecoderConfig */
       30, /* ulInputFramesPerSecond2x */
       352, /* ulInputWidth */
       288, /* ulInputHeight */
       cOCTVC1_VSPMP_MEDIA_CODER_VID_TYPE_ENUM_MPEG4, /* ulMediaCoderType */
       { /* DecoderSpecificConfig */
           { /* Mpeg4DecoderConfig */
               1, /* ulReserved0 */
               cOCTVC1_DO_NOT_MODIFY, /* ulUseDataPartitionedFlag */
               cOCTVC1_DO_NOT_MODIFY, /* ulUseReversibleVlcFlag */
               cOCT_FALSE, /* ulUpdateDecoderWithInputBitstreamHeader */
               { /* BitstreamHeader */
                   0, /* ulBitstreamHeaderDataByteSize */
                   { /* abyBitstreamHeaderData */
                       0, /* abyBitstreamHeaderData[0..123] */
                   }
               }
           }
       }
   }
};

const tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD =
    &buf_tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD;

#else /* OCTVC1_OPT_DECLARE_DEFAULTS */
extern const tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD;
#endif /* OCTVC1_OPT_DECLARE_DEFAULTS */

#define mOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD_DEF(pSt) \
    { \
        *pSt = *g_pOctDef_tOCTVC1_VSPMP_VID_MSG_RX_TERM_OPEN_CMD; \
    }


#endif /* __OCTVC1_VSPMP_VID_DEFAULT_H__ */


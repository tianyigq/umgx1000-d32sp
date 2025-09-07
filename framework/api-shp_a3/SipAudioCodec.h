/*
 * A3AudioCodec.h
 *
 * functions: xxxx.
 *
 * Copyright (c) 2006 by Synway Ltd.
 *
 * Maintenance History:________________________________________________
 *
 * $Log: SipAudioCodec.h,v $
 * Revision 1.1.1.1  2007/06/27 08:27:40  xm
 * no message
 *
 * Revision 2.0.1.1  2007/06/04 02:55:54  xm
 * no message
 *
 * Revision 2.0  2007/05/15 09:27:21  xm
 * no message
 *
 * Revision 1.1.1.1  2007/03/07 05:45:09  xm
 * 1.初步版本，仅完成了SIP STack。
 *
 * Revision 1.1  2006/12/20 13:13:28  xm
 * 1. 项目调整,代码整合.
 *
 * Revision 1.2  2006/11/20 07:41:50  xm
 * 1. Fix Comment Format.
 *
 *
 */
#if !defined(AFX_A3AUDIOCODEC_H__7E665B6B_9722_416F_A475_EEBDBE51FB2A__INCLUDED_)
#define AFX_A3AUDIOCODEC_H__7E665B6B_9722_416F_A475_EEBDBE51FB2A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


void alaw_enc(char *s16_data /* contains 320 char */,
              char *alaw_data /* contains 160 char */,
              int pcm_size);

void alaw_dec(char *alaw_data /* contains size char */ ,
              char *s16_data /* contains size*2 char */ ,
              int size);

void mulaw_enc(char *s16_data /* contains pcm_size char */ ,
               char *mulaw_data /* contains pcm_size/2 char */ ,
               int pcm_size);

void mulaw_dec(char *mulaw_data /* contains size char */ ,
               char *s16_data /* contains size*2 char */ ,
               int size);


#endif // !defined(AFX_A3AUDIOCODEC_H__7E665B6B_9722_416F_A475_EEBDBE51FB2A__INCLUDED_)

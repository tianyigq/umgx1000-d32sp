/*
* Copyright (c) 2007-2010, 杭州三汇信息工程有限公司
* All rights reserved.
*
* 文件名称: device.h
* 文件标识: ****
* 摘    要: ****
* 
*/

#ifndef __SYNS_DEVICE_H
#define __SYNS_DEVICE_H

// #include "shn537.h"
// #include "../common/common/fifo.h"
#include "HwRTP.h"


// 最大消息长度(8为sizeof(struct _tagMesageHead) + sizeof(struct _tagMessageEnd))
#define MAX_MESSAGE_LENGTH	(MSGSIZE + 8)

// codecDSPsport传输包长度
#define MAX_VOICE_LENGTH	96

// 语音消息类型
#define	AUDIO_CODEC_ALAW		0x01
#define	AUDIO_CODEC_ULAW		0x02
#define	AUDIO_CODEC_G729		0x03
#define AUDIO_CODEC_GSM			0x04
#define	AUDIO_CODEC_ILBC		0x05
#define AUDIO_CODEC_PCM16        0x06


// 与语音Codec通讯格式
struct _tagAudioPacketHead
{
	UINT64 flag;						// 填充标志 0xFF0O(2字节)
	UINT16 dataSize;					// 消息长度 LH、LL(2字节)
	CHAR codecType;						// 语音编码类型 (1字节)
	UINT32 channel;						// 通道号(1字节)
}__attribute__((packed));

struct _tagMessageHead
{
	UINT16 flag;
	UINT16 dataSize;
	UINT16 usCRC;
};

struct _tagMessageEnd
{
	UINT32 flag;
};

#define FLAG_CHANNEL_WRITE		0x0001
#define FLAG_CHANNEL_READ		0x0002

#ifdef __cplusplus
extern "C"
{
#endif
inline void WriteRTPData(UINT32 channel, CHAR payloadType, PCHAR buffer, UINT16 bufferSize);
inline INT32 PutAudioData(PFIFOQUEUE pQ, UINT32 channel, CHAR codecType, PCHAR buffer, UINT16 bufferSize);
inline INT32 GetAudioData(PFIFOQUEUE pQ, UINT32* channel, PCHAR buffer, UINT16 bufferSize,UINT64 *dbg);
INT32 TransPayloadToCodec(CHAR payloadType);
PFIFOQUEUE GetCodecInBufferByChannel(UINT32 channel);
#ifdef __cplusplus
}
#endif

#endif

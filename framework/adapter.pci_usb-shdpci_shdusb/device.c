/*
 * Copyright (c) 2007-2010, 杭州三汇信息工程有限公司
 * All rights reserved.
 *
 * 文件名称: device.c
 * 文件标识: ****
 * 摘    要: ****
 * 
 */

#include "device.h"

extern void WriteLog(UCHAR ucLogLevel,char* chr,...);

/***************************************************************************
* WriteRTPData
* ------------------------------------------------------------------------
* General:
*
* 
*             
***************************************************************************/
inline VOID WriteRTPData(UINT32 channel, CHAR payloadType, PCHAR buffer, UINT16 bufferSize)
{
	PFIFOQUEUE	codecInBuffer;
	CHAR		codecType;
	UCHAR		step;
	UINT16		i;

	codecInBuffer = GetCodecInBufferByChannel(channel);
	if(codecInBuffer == NULL)
	{
		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d GetCodecInBufferByChannel fails!", channel);
		return;
	}

	codecType = TransPayloadToCodec(payloadType);
	if(codecType < 0)
	{
		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d TransPayloadToCodec fails!payloadType(%d)", channel,codecType);
		return;
	}

	switch(codecType)
	{
		case AUDIO_CODEC_ALAW:
			{
				step = 80;
				break;
			}
		case AUDIO_CODEC_ULAW:
			{
				step = 80;
				break;
			}
		case AUDIO_CODEC_G729:
			{
				step = 10;
				break;
			}
		case AUDIO_CODEC_GSM:
			{
				step = 33;
				break;
			}
		default:
			{
				LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d codecType is wrong in PutAudioData!", channel);
				return;
			}
	}

	for(i = 0; i < bufferSize; i += step)
	{
		if(PutAudioData(codecInBuffer, channel, codecType, buffer + i, step) < 0)
			LogError(__FILE__, __LINE__, SHN537_MODULE, " ch %d Cann't PutAudioData in WriteRTPData!", channel);
	}
}

/***************************************************************************
* PutAudioData
* ------------------------------------------------------------------------
* General:
*	将语音数据放入对应的codecInBuffer。在codecInBuffer中存放的传输包格式为:
*	｜0xFF｜0x00｜HLEN｜LLEN｜TYPE｜CHANNEL｜DATA ...｜0x00｜0xFF...|，其中HLEN,LEN指
*	长度LEN的的高低位。LEN的值为LEN ＋ TYPE ＋ CHANNEL ＋ DATA..。 整个包的长度为MAX_VOICE_LENGTH
*	尾部不足部分以0xFF填充。
*  参数:
*	 @pQ:		codecInBuffer缓冲区
*	 @channel:	语音数据所属的通道号
*	 @codecType:编码类型
*	 @buffer:	发语音数据的缓冲区	
*	 @bufferSize:buffer的大小,不大于65535
*
*	返回:
*	 =0: 	操作成功   
*	 <0:	操作错误	
*         
***************************************************************************/
inline INT32 PutAudioData(PFIFOQUEUE pQ, UINT32 channel, CHAR codecType, PCHAR buffer, UINT16 bufferSize)
{
	struct _tagAudioPacketHead  head; 
	CHAR	tmpBuffer[MAX_VOICE_LENGTH];
	INT32	result;
	UINT16	totalLen;
	static INT32 succ = 0;
	static INT32 faild = 0;

	if (channel < 0 || channel >= MAX_CHANNEL)
	{
		return -1;
	}
	
	// 缓冲区必须小于 等于MAX_VOICE_LENGTH -7
	if(unlikely(bufferSize > (MAX_VOICE_LENGTH - 16)))
	{
		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d bufferSize(%d) is too big in PutAudioData!",channel,bufferSize);
		return -1;
	}

	if (boardInfo.chInfo[channel].stFaxInfo.bFax &&
		boardInfo.chInfo[channel].stFaxInfo.nDataLen < 160)
	{
//		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d fax bufferSize(%d) end.",channel,bufferSize);

		head.flag = (UINT64)0xAA55;
	}
	else
		head.flag = (UINT64)0x00FF;

	head.dataSize = bufferSize + 4;
	head.codecType = codecType;
	head.channel = channel;

	memcpy(tmpBuffer, (PCHAR)&head, sizeof(head));
	memcpy(tmpBuffer + 15, buffer, bufferSize);
	tmpBuffer[15 + bufferSize] = 0x00;

	result = FIFO_QueryFreeBytes(pQ);
	if(result < MAX_VOICE_LENGTH)
	{
		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d Error in result(%d) inpos(%d), outpos(%d)\n",channel, result, pQ->dwInPos, pQ->dwOutPos);
		return -1;
	}

//	SynsLockMutex(&boardInfo.FaxRTPmutex);
	if(!FIFO_Append(pQ, MAX_VOICE_LENGTH, tmpBuffer))
	{
		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d Cann't append in PutAudioData!", channel);
//		SynsUnlockMutex(&boardInfo.FaxRTPmutex);
		return -1;
	}
//	SynsUnlockMutex(&boardInfo.FaxRTPmutex);

	return 0;
} 

/***************************************************************************
* GetAudioData
* ------------------------------------------------------------------------
* General:
*	从codecOutBuffer中取出语音数据。在codecOutBuffer中存放的传输包格式为:
*	｜0xFF｜0x00｜HLEN｜LLEN｜TYPE｜CHANNEL｜DATA ...｜0x00｜0xFF...|，其中HLEN,LEN指
*	长度LEN的的高低位。LEN的值为TYPE ＋ CHANNEL ＋ DATA..。 整个包的长度为MAX_VOICE_LENGTH
*	尾部不足部分以0xFF填充。
*  参数:
*	 @pQ:		codecOutBuffer缓冲区
*	 @channel:	语音数据所属的通道号
*	 @buffer:	接收语音数据的缓冲区	
*	 @bufferSize:buffer的大小
*
*	返回:
*	 =0: 	当前codecOutBuffer中无数据
*	 >0:	返回的语音数据长度    
*	 <0:	操作错	
*         
***************************************************************************/
inline INT32 GetAudioData(PFIFOQUEUE pQ, UINT32 *channel, PCHAR buffer, UINT16 bufferSize,UINT64 *dbg)
{
	struct _tagAudioPacketHead  head; 
	INT32	result;
	CHAR	tmpBuffer[MAX_VOICE_LENGTH];
	INT32	length = 0;	
	*channel = 0;
	
	// 缓冲区必须大于 等于MAX_VOICE_LENGTH-7, 7为包头大小
	if(unlikely(bufferSize < (MAX_VOICE_LENGTH - 16)))
	{
		LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d bufferSize(%d) is too small in GetAudioData!",*((int*)channel),bufferSize);
		return -1;
	}

	result = FIFO_QueryBytes(pQ);
	//if (pQ->dwInPos != 0 || pQ->dwOutPos !=0 || result != 0)
	//	printf("GetAudioData.. %s %x %x\n",pQ->szName,pQ->dwInPos,pQ->dwOutPos);

 	if(result > 0)
	{
		if(unlikely(result < MAX_VOICE_LENGTH))
		{
			LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d buffer has gone wrong !!!!result(%d)",*channel, result);
			return -1;
		}	
		
		// 取整包数据
		if(unlikely(!FIFO_PopByLen(pQ, tmpBuffer, MAX_VOICE_LENGTH)))
		{
			LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d Pop audio data error",*channel);
			return -1;
		}
				
		// 取包头
		memcpy((PCHAR)&head, tmpBuffer, sizeof(head));	

		if (head.flag == 0xaa55)
		{
				*channel = head.channel;
				*dbg = head.flag;
				length = head.dataSize;
		}
		else
		{
			if(head.codecType == AUDIO_CODEC_G729)
				length = 10;
			else if (head.codecType == AUDIO_CODEC_ALAW)
				length = 80;
			else if (head.codecType == AUDIO_CODEC_ULAW)
				length = 80;
			else if (head.codecType == AUDIO_CODEC_GSM)
				length = 33;
			else
			{
				length = 80;
				LogError(__FILE__, __LINE__, SHN537_MODULE, "ch %d CodecType(%d) error", head.channel, head.codecType);
			}
			
			memcpy(buffer, tmpBuffer + 15, length); 	
			
			*channel = head.channel;

			*dbg = head.flag;
		}
		return length;
	}

	return 0;
}





/***************************************************************************
* GetCodecInBufferByChannel
* ------------------------------------------------------------------------
* General:
*
* 
*             
***************************************************************************/
PFIFOQUEUE GetCodecInBufferByChannel(UINT32 channel)
{
	if(channel < 0 || channel >= MAX_CHANNEL)
		return NULL;

	return boardInfo.bufferInfo.codecInBuffer1;
}

/***************************************************************************
* TransPayloadToCodec
* ------------------------------------------------------------------------
* General:
*
* 
*             
***************************************************************************/
INT32 TransPayloadToCodec(CHAR payloadType)
{
	switch(payloadType)
	{
	case TYPE_PAYLOAD_PCMA:
		return AUDIO_CODEC_ALAW;

	case TYPE_PAYLOAD_PCMU:
		return AUDIO_CODEC_ULAW;

	case TYPE_PAYLOAD_G729:
		return AUDIO_CODEC_G729;

	case TYPE_PAYLOAD_GSM:
		return AUDIO_CODEC_GSM;

	case TYPE_PAYLOAD_ILBC:
		return AUDIO_CODEC_ILBC;
	default:
		return -1;
	}
}


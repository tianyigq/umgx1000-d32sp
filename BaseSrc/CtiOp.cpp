/* $Id: CtiOp.cpp 2012-02-14 16:59 netwolf$ */
/* 板卡操作统一接口源文件
 * 
 * 
 */

#ifndef __CTIOP_CPP__
#define __CTIOP_CPP__
#include "CmmHeader.h"
#include "DbgLog.h"
#include "CtiOp.h"
#include "md5.h"
#define AUTHORIZE_ID	0	//硬件授权号
int g_nCTIType = CTI_SYNWAY;
char g_szErrBuf[1024] = {0};	//出错信息
pfnCallBack g_RecCb = NULL;
pfnCallBack g_ChStateCb = NULL;

int CALLBACK SynwayEventCallback(PSSM_EVENT pEvent);
int CALLBACK SynwaySipEventCallback(PSSM_EVENT pEvent);
//获取最后一次的错误提示信息
void CtiGetLastError(char* szErr)
{
	if(!szErr)
		strcpy(szErr,g_szErrBuf);
}
/******************************************************************************
 *	CtiInit
 * ----------------------------------------------------------------------------
 *	General: 板卡驱动初始化函数。
 *
 *	lpSsmCfgFileName、lpIndexCfgFileName: 三汇驱动用到的配置文件，你懂的
 *
 *	nCTIType: 用哪个公司的CTI驱动, 默认用三汇的
 *
 *	return:	 0成功，其他失败
 *****************************************************************************/
int CtiInit( LPSTR lpSsmCfgFileName, LPSTR lpIndexCfgFileName,int nCTIType)
{
	g_nCTIType = nCTIType;
	if(g_nCTIType == CTI_SYNWAY)
	{
		if(SsmStartCti(lpSsmCfgFileName,lpIndexCfgFileName) == 0)
		{
			//if(!CtiCheckValidVersion(lpSsmCfgFileName)) return -1;

			if(SsmGetInterEventType()!=1)
			{
				LogWrite(LOG_ERROR,"CtiInit(%s,%s,%d) failed with Synway CTI,Set EventInterfaceType=1 to ShConfig.ini file first",
					lpSsmCfgFileName,lpIndexCfgFileName,nCTIType);		
				return -1;
			}

			int nTotalCh = SsmGetMaxCh();
			int nCfgBoard = SsmGetMaxCfgBoard();
			int nUsableBoard = SsmGetMaxUsableBoard();
			if(nCfgBoard != nUsableBoard)
			{
				LogWrite(LOG_ERROR,"CtiInit(%s,%s,%d) nCfgBoard(%d) != nUsableBoard(%d) failed with Synway CTI,ErrCode=%d,ErrMsg=%s",
					lpSsmCfgFileName,lpIndexCfgFileName,nCTIType
					,nCfgBoard,nUsableBoard
					,SsmGetLastErrCode(),SsmGetLastErrMsgA());		
				return -1;
			}

			//for(i = 0; i < nTotalCh; i++)
			//	SsmStartToneAnalyze(i);
			LogWrite(LOG_INFO,"CtiInit(%s,%s,%d) successed with Synway CTI",lpSsmCfgFileName,lpIndexCfgFileName,nCTIType);


			return 0;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiInit(%s,%s,%d) failed with Synway CTI,ErrCode=%d,ErrMsg=%s",
				lpSsmCfgFileName,lpIndexCfgFileName,nCTIType
				,SsmGetLastErrCode(),SsmGetLastErrMsgA());

			printf("CtiInit(%s,%s,%d) failed with Synway CTI,ErrCode=%d,ErrMsg=%s\n",
				lpSsmCfgFileName,lpIndexCfgFileName,nCTIType
				,SsmGetLastErrCode(),SsmGetLastErrMsgA());
			return -1;
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiInit(%s,%s,%d) failed unknown CTIType",lpSsmCfgFileName,lpIndexCfgFileName,nCTIType);
		return -1;
	}
}

//卸载板卡
int CtiUnInit()
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		if(SsmCloseCti() == 1)
		{
			LogWrite(LOG_INFO,"CtiUnInit() successed with Synway CTI");
			return 0;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiUnInit() failed with Synway CTI,ErrCode=%d,ErrMsg=%s",SsmGetLastErrCode(),SsmGetLastErrMsgA());
			return -1;
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiUnInit() failed unknown CTIType");
		return -1;
	}
}

/******************************************************************************
 *	CtiGetSipStackErrCount
 * ----------------------------------------------------------------------------
 *	General: 获取sip协议栈异常消息统计信息。
 *
 *
 *	return:	 异常消息个数
 *****************************************************************************/
int CtiGetSipStackErrCount(int nType)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetSipStackErrCount(nType);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetSipStackErrCount() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiSipStackCleanErrCount
 * ----------------------------------------------------------------------------
 *	General: 清除sip协议栈异常消息统计信息。
 *
 *
 *	return:	 异常消息个数
 *****************************************************************************/
int CtiSipStackCleanErrCount(int nType)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmSipStackCleanErrCount(nType);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipStackCleanErrCount() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiGetSipStackIDSInfo
 * ----------------------------------------------------------------------------
 *	General: 获取sip协议栈IDS信息。
 *
 *
 *	return:	 void*
 *****************************************************************************/
void * CtiGetSipStackIDSInfo()
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetSipStackIDSInfo();
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetSipStackIDSInfo() failed unknown CTIType!");
		return NULL;
	}
}

/******************************************************************************
 *	CtiSipMsgSetDefaultAudioSDP
 * ----------------------------------------------------------------------------
 *	General: 设置默认sdp信息。
 *
 *
 *	return:	 int
 *****************************************************************************/
int CtiSipMsgSetDefaultAudioSDP(int nCh,LPVOID pMsg,
	const char* addr, ULONG port, BOOL bUseSrtpInOffer, int nSrtpCryptoSize, LPVOID srtpcrypto_generate)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmSipMsgSetDefaultAudioSDP(nCh, pMsg, addr, port, bUseSrtpInOffer, nSrtpCryptoSize, srtpcrypto_generate);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipMsgSetDefaultAudioSDP() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiStartMediaStreamsForOther
 * ----------------------------------------------------------------------------
 *	General: 开启媒体流。
 *
 *
 *	return:	 int
 *****************************************************************************/
int CtiStartMediaStreamsForOther(int nSiptrunkId, int chID, char * strremotesdp, char* strlocalsdp, UCHAR enc_flag, UCHAR enc11_value, UCHAR sdp_flag)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmStartMediaStreamsForOther(nSiptrunkId, chID, strremotesdp, strlocalsdp, enc_flag, enc11_value, sdp_flag);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStartMediaStreamsForOther() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiStopMediaStreamsForOther
 * ----------------------------------------------------------------------------
 *	General: 关闭媒体流。
 *
 *
 *	return:	 int 
 *****************************************************************************/
int CtiStopMediaStreamsForOther(int chID)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmStopMediaStreamsForOther(chID);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStopMediaStreamsForOther() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiSipGetRtpCount
 * ----------------------------------------------------------------------------
 *	General: A3层获取rtp统计。
 *
 *
 *	return:	 int 
 *****************************************************************************/
int CtiSipGetRtpCount(int chID)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmSipGetRtpCount(chID);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipGetRtpCount() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiIsSDPSupportPayload
 * ----------------------------------------------------------------------------
 *	General: 判断编码格式是否支持
 *
 *
 *	return:	 int 
 *****************************************************************************/
BOOL CtiIsSDPSupportPayload(void *pRequestMsg, int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmIsSDPSupportPayload(pRequestMsg, nCh);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiIsSDPSupportPayload() failed unknown CTIType!");
		return -1;
	}
}

/******************************************************************************
 *	CtiGetChType
 * ----------------------------------------------------------------------------
 *	General: 获取通道类型。
 *
 *	nCh: 需要查询的通道号
 *
 *	return:	 CTI_CH_TYPE
 *****************************************************************************/
int CtiGetChType(int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		int nChType = SsmGetChType(nCh);
		LogWrite(LOG_INFO,"CtiGetChType(%d)=%d with Synway CTI",nCh,nChType);
		return nChType;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetChType(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

/******************************************************************************
 *	CtiGetChState
 * ----------------------------------------------------------------------------
 *	General: 获取通道状态。
 *
 *	nCh: 需要查询的通道号
 *
 *	return:	 CTI_CH_CALL_STATE
 *****************************************************************************/
int CtiGetChState(int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		int nChState = SsmGetChState(nCh);
		//LogWrite(LOG_INFO,"CtiGetChState(%d)=%d with Synway CTI",nCh,nChState);
		return nChState;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetChState(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

/******************************************************************************
 *	CtiCheckValidVersion
 * ----------------------------------------------------------------------------
 *	General: 检测是否为有效驱动版本呢。
 *
 *	lpAuthFileName: 授权文件名称
 *
 *	return:	 TRUE有效版本，FALSE无效版本
 *****************************************************************************/
typedef struct _tagCardInfo
{
	char szCardName[64];	//卡名称
	char szCardSeq[64];		//卡序列号
}CARDINFO,*PCARDINFO;

int compare( const void *arg1, const void *arg2 )
{
	char szTemp1[256];
	PCARDINFO pci1 = (PCARDINFO)arg1;
	strcpy(szTemp1,pci1->szCardName);
	strcat(szTemp1,pci1->szCardSeq);
	char szTemp2[256];
	PCARDINFO pci2 = (PCARDINFO)arg2;
	strcpy(szTemp2,pci2->szCardName);
	strcat(szTemp2,pci2->szCardSeq);
	return strcmp( szTemp1, szTemp2);
}

// BOOL CtiCheckValidVersion(LPSTR lpAuthFileName)
// {
// 	int i;
// 	unsigned char  ucSrcData[4096];
// 	unsigned char	ucAuthMD5[16];
// 	char szAuthData[512];
// 	MD5Context context;
// 	char szAuthINI[512];	//INI文件中的授权号
// 	CARDINFO ciArray[64];
// 	memset(ciArray,0,sizeof(ciArray));
// 	memset(ucSrcData,0x7e,sizeof(ucSrcData));
// 	char szAbsPath[MAX_PATH];
// 	SetAbsPath(lpAuthFileName,szAbsPath);
// 	GetPrivateProfileString("Authorize","RECORDER","-1",szAuthINI,MAX_PATH,szAbsPath);
// 	if(strcmp(szAuthINI,"-1") == 0)
// 	{
// 		LogWrite(LOG_ERROR,"CtiCheckValidVersion() failed with wrong authorize number -1");
// 		return FALSE;
// 	}
// 	if(g_nCTIType == CTI_SYNWAY)
// 	{
// 		//读取板卡信息
// 		int nMaxBoard = SsmGetMaxCfgBoard();
// 
// 		//先存入map，进行排序
// 		for(i = 0; i < nMaxBoard; i++)
// 		{
// 			if(SsmGetBoardName(i,ciArray[i].szCardName) == -1)
// 			{
// 				LogWrite(LOG_ERROR,"CtiCheckValidVersion() failed with Synway CTI SsmGetMaxCfgBoard(%d),ErrCode=%d,ErrMsg=%s",i,SsmGetLastErrCode(),SsmGetLastErrMsgA());
// 				return FALSE;
// 			}			
// 			DWORD dwBoardSerialNO = SsmGetPciSerialNo(i);
// 			sprintf(ciArray[i].szCardSeq,"%d",dwBoardSerialNO);
// 			LogWrite(LOG_ERROR,"CtiCheckValidVersion() boardName %s Seri %s",ciArray[i].szCardName,ciArray[i].szCardSeq);
// //			if(SsmGetBoardName(i,(char*)(ucSrcData + i * 128)) == -1)
// //			{
// //				LogWrite(LOG_ERROR,"CtiCheckValidVersion() failed with Synway CTI SsmGetMaxCfgBoard(%d),ErrCode=%d,ErrMsg=%s",i,SsmGetLastErrCode(),SsmGetLastErrMsgA());
// //				return FALSE;
// //			}
// //
// //			DWORD dwBoardSerialNO = SsmGetPciSerialNo(i);
// // 			sprintf((char*)(ucSrcData + i * 128 + 64),"%d",dwBoardSerialNO);
// 		}
// 
// 		//在将排序后的数据放入统一容器
// 		qsort( (void *)&ciArray, nMaxBoard, sizeof(CARDINFO), compare );
// 
// 		//并将临时的MAP删除
// 		for(i = 0; i < nMaxBoard; i++)
// 		{
// 			PCARDINFO pTempInfo = &ciArray[i];
// 			memcpy((char*)(ucSrcData + i * 128),pTempInfo->szCardName,64);
// 			memcpy((char*)(ucSrcData + i * 128 + 64),pTempInfo->szCardSeq,64);
// 		}
// 
// 		//再进行MD5加密
// 		MD5_Init (&context);
// 
// 		MD5_Update (&context, ucSrcData, 4096);
// 
// 		memset(ucAuthMD5,0,sizeof(ucAuthMD5));
// 
// 		MD5_Final(&context,ucAuthMD5);
// 
// 		sprintf(szAuthData,"%.2x%.2x%.2x%.2x-%.2x%.2x%.2x%.2x-%.2x%.2x%.2x%.2x-%.2x%.2x%.2x%.2x",
// 			ucAuthMD5[0],ucAuthMD5[1],ucAuthMD5[2],ucAuthMD5[3],
// 			ucAuthMD5[3],ucAuthMD5[5],ucAuthMD5[6],ucAuthMD5[7],
// 			ucAuthMD5[8],ucAuthMD5[9],ucAuthMD5[10],ucAuthMD5[11],
// 			ucAuthMD5[12],ucAuthMD5[13],ucAuthMD5[14],ucAuthMD5[15]
// 			);
// LogWrite(LOG_ERROR,"CtiCheckValidVersion() szAuthData %s",szAuthData);
// 		//对比授权号
// 		if(strcmp(szAuthData,szAuthINI) == 0)
// 		{
// 			LogWrite(LOG_INFO,"CtiCheckValidVersion() successed with Synway CTI");
// 			return TRUE;
// 		}
// 		else
// 		{
// 			LogWrite(LOG_ERROR,"CtiCheckValidVersion() failed with wrong authorize number %s",szAuthINI);
// 			return FALSE;
// 		}
// 
// 	}
// 	else
// 	{
// 		LogWrite(LOG_ERROR,"CtiCheckValidVersion() failed unknown CTIType");
// 		return FALSE;
// 	}	
// }
int CtiGetMaxPcm()
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetMaxPcm();
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetMaxPcm() failed unknown CTIType");
		return NULL;
	}	
}
#ifdef DIGITAL_GW
int CtiGetDeviceMaxPcm(int nBid)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetDeviceMaxPcm(nBid);
		if (nRslt > 0)
		{
			LogWrite(LOG_ERROR,"SsmGetDeviceMaxPcm(%d) success. PcmNumber = %d",nBid,nRslt);
		}
		else
		{
			LogWrite(LOG_ERROR,"SsmGetDeviceMaxPcm(%d) faile. PcmNumber = %d",nBid,nRslt);
		}
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetDeviceMaxPcm(%d) failed unknown CTIType",nBid);
		return NULL;
	}	
}

int CtiSetIPOctId(int nCh,int nDGTCh)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetIPOctId(nCh, nDGTCh);
		if (nRslt == 0)
		{
			LogWrite(LOG_ERROR, "CtiSetIPOctId(chid=%04d,chid=%04d) success.", nCh, nDGTCh);
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSetIPOctId(chid=%04d,chid=%04d) failed.", nCh, nDGTCh);
		}
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR, "CtiSetIPOctId(%d,%d) failed unknown CTIType", nCh, nDGTCh);
		return NULL;
	}
}
#endif

int CtiSipChHold(int ch, BOOL bHold)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipChHold(ch, bHold);
		if (nRslt == 0)
		{
			LogWrite(LOG_ERROR, "CtiSipChHold(chid=%04d,chid=%04d) success.", ch, bHold);
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSipChHold(chid=%04d,chid=%04d) failed.", ch, bHold);
		}
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR, "CtiSipChHold(%d,%d) failed unknown CTIType", ch, bHold);
		return NULL;
	}
}

//nIPId 取值范围：0:网口1 ， 1：网口2 nSipTransportProtocol  0:UDP 1:TCP
int CtiSetChIPId(int nCh, int nIPId, int nPortId, int nSipTransportProtocol, BOOL bUseSrtpInOffer, BOOL bIms, char *szOutBoundIP, int nOutBoundPort)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetChIPId(nCh, nIPId, nPortId, nSipTransportProtocol, bUseSrtpInOffer, bIms, szOutBoundIP, nOutBoundPort);
		if (nRslt == 0)
		{
			LogWrite(LOG_ERROR, "CtiSetChIPId(chid=%04d,ipid=%d,nPortId=%d,transport=%d,bUseSrtpInOffer=%d,bIms=%d, szOutBoundIP %s:%d) success.", nCh, nIPId, nPortId, nSipTransportProtocol, bUseSrtpInOffer, bIms, szOutBoundIP, nOutBoundPort);
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSetChIPId(chid=%04d,ipid=%d,nPortId=%d,transport=%d,bUseSrtpInOffer=%d,bIms=%d, szOutBoundIP %s:%d) failed.", nCh, nIPId, nPortId, nSipTransportProtocol, bUseSrtpInOffer, bIms, szOutBoundIP, nOutBoundPort);
		}
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR, "CtiSetChIPId(%d,%d,%d,%d,%d,%d) failed unknown CTIType", nCh, nIPId, nPortId, nSipTransportProtocol, bUseSrtpInOffer, bIms);
		return NULL;
	}
}


int CtiGetPcmInfoEx(int nPcmNo, int* pnSSxMode,  int* pnUsePcmTS16,int *pnStartAppCh,int *pnEndAppCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetPcmInfoEx(nPcmNo,pnSSxMode,pnUsePcmTS16,pnStartAppCh,pnEndAppCh);
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetPcmInfoEx(%d) failed unknown CTIType",nPcmNo);
		return NULL;
	}
}

int CtiPcmTsToCh(int nLocalPcmNo, int nTs)
{
	if (g_nCTIType == CTI_SYNWAY)
	{
		return SsmPcmTsToCh(nLocalPcmNo, nTs);
	}
	else
	{
		LogWrite(LOG_ERROR, "SsmPcmTsToCh(%d) failed unknown CTIType", nLocalPcmNo);
		return NULL;
	}
}
int CtiChToPcmTs(int ch, int* pnLocalPcmNo, int* pnTs)
{
	if (g_nCTIType == CTI_SYNWAY)
	{
		return SsmChToPcmTs(ch, pnLocalPcmNo, pnTs);
	}
	else
	{
		LogWrite(LOG_ERROR, "SsmChToPcmTs(%d,%d,%d) failed unknown CTIType", ch, *pnLocalPcmNo, *pnTs);
		return -1;
	}
}
int CtiEnableRxDtmf(int ch, BOOL bRun)
{
	if (g_nCTIType == CTI_SYNWAY)
	{
		return SsmEnableRxDtmf(ch, bRun);
	}
	else
	{
		LogWrite(LOG_ERROR, "SsmEnableRxDtmf(%d,%d) failed unknown CTIType", ch, bRun);
		return -1;
	}
}
char* CtiGetCallerIdA(int ch)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetCallerIdA(ch);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetCallerIdA(%d) failed unknown CTIType",ch);
		return NULL;
	}	
}
char* CtiGet1stPhoNumStrA(int ch)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGet1stPhoNumStrA(ch);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGet1stPhoNumStrA(%d) failed unknown CTIType",ch);
		return NULL;
	}	
}
int CtiTxInfo(int nCh, int cor_enable)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmTxInfo(nCh,cor_enable);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiTxInfo(chid=%04d,%d) successed with Synway CTI",nCh,cor_enable);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiTxInfo(chid=%04d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,cor_enable,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiTxDtmf(%d,%d) failed unknown CTIType",nCh,cor_enable);
		return -1;
	}
}
int CtiTxDtmf(int nCh, LPCSTR pszDtmf, int nSpecifyDtmfType)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmTxDtmf(nCh,pszDtmf,nSpecifyDtmfType);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiTxDtmf(chid=%04d,%s,%d) successed with Synway CTI",nCh,pszDtmf,nSpecifyDtmfType);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiTxDtmf(chid=%04d,%s,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszDtmf,nSpecifyDtmfType,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiTxDtmf(%d,%s) failed unknown CTIType",nCh,pszDtmf);
		return -1;
	}	
}

int CtiTxFlash(int nCh,WORD wTime)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmTxFlash(nCh,wTime);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiTxFlash(chid=%04d,%d) successed with Synway CTI",nCh,wTime);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiTxFlash(chid=%04d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,wTime,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiTxFlash(%d,%d) failed unknown CTIType",nCh,wTime);
		return -1;
	}	
}
int CtiSendTone(int nCh, int nToneType)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		SsmStopSendTone(nCh);
		nRslt = SsmSendTone(nCh,nToneType);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSendTone(chid=%04d,%d) successed with Synway CTI",nCh,nToneType);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSendTone(chid=%04d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,nToneType,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSendTone(%d,%d) failed unknown CTIType",nCh,nToneType);
		return -1;
	}
}
int CtiStopSendTone(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		SsmStopRing(nCh);
		nRslt = SsmStopSendTone(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStopSendTone(chid=%04d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiStopSendTone(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStopSendTone(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
int CtiStartRingWithCIDStr(int nCh, LPSTR pBuf, DWORD dwLen, DWORD dw1stRingOffDelay)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmStartRingWithCIDStr(nCh,pBuf,dwLen,dw1stRingOffDelay);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStartRingWithCIDStr(%d,%s,%d,%d) successed with Synway CTI",nCh,pBuf,dwLen,dw1stRingOffDelay);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiStartRingWithCIDStr(%d,%s,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pBuf,dwLen,dw1stRingOffDelay,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStartRingWithCIDStr(%d,%s,%d,%d) failed unknown CTIType",nCh,pBuf,dwLen,dw1stRingOffDelay);
		return -1;
	}
}
int CtiStartRing(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmStartRing(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStartRing(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiStartRing(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStartRing(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
int CtiSetKB(int nCh, BYTE btSigKB)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetKB(nCh,btSigKB);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetKB(chid=%04d,%d) successed with Synway CTI",nCh,btSigKB);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetKB(chid=%04d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,btSigKB,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetKB(%d,%d) failed unknown CTIType",nCh,btSigKB);
		return -1;
	}
}
int CtiStopRing(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmStopRing(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStopRing(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiStopRing(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStopRing(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
int CtiIsHaveCpg(int ch)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmIsHaveCpg(ch);
		if (nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiIsHaveCpg(%d) successed with Synway CTI! nRslt = %d",ch, nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiIsHaveCpg(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiIsHaveCpg(%d) failed unknown CTIType",ch);
		return -1;
	}
}

int CtiGetCpg(int ch, char* szmsg, int* msglen)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetCpg(ch, szmsg, msglen);
		if (nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetCpg(%d, %s, %d) successed with Synway CTI! nRslt = %d",ch,szmsg,*msglen, nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetCpg(%d,%s,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,szmsg,*msglen,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetCpg(%d,%s,%d) failed unknown CTIType",ch,szmsg,*msglen);
		return -1;
	}
}
int CtiIpInitiateTransfer(int ch, LPSTR pszTransferTo)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmIpInitiateTransfer(ch,pszTransferTo);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiIpInitiateTransfer(%d,%s) successed with Synway CTI",ch,pszTransferTo);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiIpInitiateTransfer(%d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,pszTransferTo,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiIpInitiateTransfer(%d,%s) failed unknown CTIType",ch,pszTransferTo);
		return -1;
	}
}
int CtiSipGetReferStatus(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipGetReferStatus(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSipGetReferStatus(%d) successed with Synway CTI %d",nCh,nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipGetReferStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipGetReferStatus(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
int CtiSipGetRegStatus(int nRegId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipGetRegStatus(nRegId);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiSipGetRegStatus(%d) successed with Synway CTI Rtn(%d)",nRegId,nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiSipGetRegStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nRegId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipGetRegStatus(%d) failed unknown CTIType",nRegId);
		return -1;
	}
}
int CtiSipSetRegInfo(int nCh,LPCSTR szRegSrvAddr,int nRegId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipSetRegisterInfo(nCh, szRegSrvAddr, nRegId);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSipSetRegInfo(%d,%s,%d) successed with Synway CTI",nCh, szRegSrvAddr, nRegId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipSetRegInfo(%d,%s,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh, szRegSrvAddr, nRegId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipSetRegInfo(%d,%s,%d) failed unknown CTIType",nCh, szRegSrvAddr, nRegId);
		return -1;
	}
}

#ifdef DIGITAL_GW
int CtiSipSetInviteInfo(int nCh,LPCSTR szSipName,LPCSTR szSipValue)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipSetInviteInfo(nCh, szSipName, szSipValue);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSipSetInviteInfo(chid=%04d,%s,%s) successed with Synway CTI",nCh, szSipName, szSipValue);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipSetInviteInfo(chid=%04d,%s,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh, szSipName, szSipValue,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipSetInviteInfo(%d,%s,%s)  failed unknown CTIType",nCh, szSipName, szSipValue);
		return -1;
	}
}
#endif

int CtiAutoDialEx(int ch, LPCSTR szPhoNum, int nParam)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmAutoDialEx(ch, szPhoNum, nParam);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiAutoDialEx(chid=%04d,%s,%d) successed with Synway CTI",ch, szPhoNum, nParam);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiAutoDialEx(chid=%04d,%s,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch, szPhoNum, nParam,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiAutoDialEx(%d,%s,%d) failed unknown CTIType",ch, szPhoNum, nParam);
		return -1;
	}
}

int CtiGetHangupReasonType(int nCh)
{
	int nRslt = 0;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetHangupReasonType(nCh);
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetHangupReasonType(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiSetHangupRzn(int nCh,int nReason,int nShaihaoResult)
{
	int nRslt = -1;
	ISUP_RIREL isupRirel;
	if(g_nCTIType == CTI_SYNWAY)
	{
		int nChType = SsmGetChType(nCh);
		if(nChType == CTI_SIP_CH)
			nRslt = SsmSetHangupReasonEx(nCh, nReason, nShaihaoResult);
		else  if(nChType == CTI_ISDN_USER_CH || nChType == CTI_ISDN_NET_CH || nChType == CTI_SS1_CH)
			nRslt = SsmISDNSetHangupRzn(nCh,nReason);
		else if(nChType == CTI_ISUP_CH)
		{
			nRslt = SsmSetIsupFlag(nCh,ISUP_REL_DENY_SetToOther,nReason,&isupRirel);
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetHangupRzn(chid=%04d,%d) failed with Synway CTI,unsupport ch type(%d)",nCh,nReason,nChType);
			return nRslt;
		}

		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetHangupRzn(chid=%04d,%d) successed with Synway CTI",nCh,nReason);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetHangupRzn(chid=%04d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,nReason,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetHangupRzn(%d,%d) failed unknown CTIType",nCh,nReason);
		return -1;
	}
}
int CtiIpGetMessageFieldA(int ch, LPSTR szType, LPSTR szBuffer, int *pSize)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		int nRslt = SsmIpGetMessageFieldA(ch,szType,szBuffer,pSize);

		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiIpGetMessageFieldA(chid=%04d,%s,%s,%d) successed with Synway CTI",
						ch,szType,szBuffer,*pSize);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiIpGetMessageFieldA(chid=%04d,%s,%s,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,szType,szBuffer,*pSize,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiIpGetMessageFieldA(%d,%s,%s,%d) failed unknown CTIType",ch,szType,szBuffer,*pSize);
		return -1;
	}
}
int CtiSipRegisterIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nPortId, int nSipTransportProtocol, int siptrunkIndex)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipRegisterIgnoreBId(bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nPortId, nSipTransportProtocol, siptrunkIndex);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO, "CtiSipRegisterIgnoreBId(%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d) successed with Synway CTI", bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nPortId, nSipTransportProtocol, siptrunkIndex, nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipRegisterIgnoreBId(%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nPortId, nSipTransportProtocol,siptrunkIndex,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipRegisterIgnoreBId(%d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%d,%d) failed unknown CTIType",bOnlyAddAuth,szRegSrvAddr,szOutBoundAddr,szUserName,szAuthUserName,szPasswd,szRealm,nExpires, bImsNet, nIPId, nPortId, nSipTransportProtocol, siptrunkIndex);
		return -1;
	}
}
int CtiSipSendAbrogateRegIgnoreBId(BOOL bOnlyAddAuth, LPCSTR szRegSrvAddr, LPCSTR szOutBoundAddr, LPCSTR szUserName, LPCSTR szCallID, LPCSTR szFromTag, LPCSTR szAuthUserName, LPCSTR szPasswd, LPCSTR szRealm, int nExpires, BOOL bImsNet, int nIPId, int nSipTransportProtocol, int siptrunkIndex)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipSendAbrogateRegIgnoreBId(bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szCallID, szFromTag, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nSipTransportProtocol, siptrunkIndex);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO, "CtiSipRegisterIgnoreBId(%d,%s,%s,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d) successed with Synway CTI", bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szCallID, szFromTag, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nSipTransportProtocol);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipRegisterIgnoreBId(%d,%s,%s,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				bOnlyAddAuth, szRegSrvAddr, szOutBoundAddr, szUserName, szCallID, szFromTag, szAuthUserName, szPasswd, szRealm, nExpires, bImsNet, nIPId, nSipTransportProtocol,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipRegisterIgnoreBId(%d,%s,%s,%s,%s,%s,%s,%s,%s, %d,%d,%d,%d) failed unknown CTIType",bOnlyAddAuth,szRegSrvAddr,szOutBoundAddr,szUserName, szCallID, szFromTag,szAuthUserName,szPasswd,szRealm,nExpires, bImsNet, nIPId, nSipTransportProtocol);
		return -1;
	}
}
int CtiSetTxCallerId(int nCh, LPCSTR pszTxCallerId,LPCSTR pszUserName)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		if(SsmGetChType(nCh) == 16)
		{//如果是IP卡，得用专用函数
			SsmSetTxCallerId(nCh,pszTxCallerId);
			nRslt = SsmSipSetTxUserName(nCh,pszUserName);
		}
		else
		{
			nRslt = SsmSetTxCallerId(nCh,pszTxCallerId);
		}

		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetTxCallerId(chid=%04d,%s,%s) successed with Synway CTI",nCh,pszTxCallerId,pszUserName);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetTxCallerId(chid=%04d,%s,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszTxCallerId,pszUserName,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetTxCallerId(%d,%s,%s) failed unknown CTIType",nCh,pszTxCallerId,pszUserName);
		return -1;
	}	
}

int CtiSetTxOriginalCallerID(int nCh, LPCSTR pszTxCallerId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetTxOriginalCallerID(nCh,(BYTE*)pszTxCallerId);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetTxOriginalCallerID(chid=%04d,%s) successed with Synway CTI",nCh,pszTxCallerId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetTxOriginalCallerID(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszTxCallerId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetTxOriginalCallerID(%d,%s) failed unknown CTIType",nCh,pszTxCallerId);
		return -1;
	}	
}

int CtiSetTxRedirectingNum(int nCh, LPCSTR pszTxRedirectingNum)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetTxRedirectingNum(nCh,(BYTE*)pszTxRedirectingNum);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetTxRedirectingNum(chid=%04d,%s) successed with Synway CTI",nCh,pszTxRedirectingNum);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetTxRedirectingNum(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszTxRedirectingNum,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetTxRedirectingNum(%d,%s) failed unknown CTIType",nCh,pszTxRedirectingNum);
		return -1;
	}	
}

#ifdef ANALOG_GW
int CtiSetSendNotify(int ch, int nId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipSendNotify(ch,nId);
		if(nRslt >= 0)
		{			
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetSendNotify(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,nId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetSendNotify(%d,%d) failed unknown CTIType",ch,nId);
		return -1;
	}
}
int CtiSetUnDoRefer(int ch, BOOL bUnDoRefer)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipSetUnDoRefer(ch,bUnDoRefer);
		if(nRslt >= 0)
		{			
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetUnDoRefer(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,bUnDoRefer,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetUnDoRefer(%d,%d) failed unknown CTIType",ch,bUnDoRefer);
		return -1;
	}
}

int CtiGetReferId(int ch, LPSTR pszReferId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSipGetReferId(ch,pszReferId);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetReferId(%d,%s) successed with Synway CTI",ch,pszReferId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetReferId(%d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,pszReferId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetReferId(%d,%s) failed unknown CTIType",ch,pszReferId);
		return -1;
	}
}
#endif
int CtiGetTxCallerId(int nCh, LPSTR pszTxCallerId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetTxCallerId(nCh,pszTxCallerId);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiGetTxCallerId(%d,%s) successed with Synway CTI",nCh,pszTxCallerId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetTxCallerId(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszTxCallerId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetTxCallerId(%d,%s) failed unknown CTIType",nCh,pszTxCallerId);
		return -1;
	}
}

int CtiGetRemoteUri(int nCh, LPSTR pszRemoteUri)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetRemoteUri(nCh,pszRemoteUri);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiGetTxCallerId(%d,%s) successed with Synway CTI",nCh,pszTxCallerId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetRemoteUri(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszRemoteUri,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetRemoteUri(%d,%s) failed unknown CTIType",nCh,pszRemoteUri);
		return -1;
	}
}

int CtiGetLocalPortFromRequestURI(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetLocalPortFromRequestURI(nCh);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetLocalPortFromRequestURI(chid=%04d) failed with Synway CTI!", nCh);
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetLocalPortFromRequestURI(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200) ||defined(SBC60)
int CtiSetSipEventCallback(LPVOID lpfnCallback, LPVOID* lppfnSendRawMsg, LPVOID* lppfnSipStackMessAddAuthenticationInformEx)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetSipEventCallback(lpfnCallback, lppfnSendRawMsg, lppfnSipStackMessAddAuthenticationInformEx);
		if (nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSetSipEventCallback(%x,%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				lpfnCallback,
				lppfnSendRawMsg,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		return -1;
	}
}
#endif

int CtiGetVos11KeyCallback(LPVOID lpfnCallback)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetVos11KeyCallback(lpfnCallback);
		if (nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiGetVos11KeyCallback(%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				lpfnCallback,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		return -1;
	}
}

/***********************************\
 * 获取sip中继中注册的用户信息
 * 用户名 远端地址 端口等
 *-----------------------------------
 * 
\***********************************/
int CtiGetSipTrunkRegUserInfo(LPVOID lpfnCallback)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetSipTrunkRegUserInfoCallback(lpfnCallback);
		if (nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiGetSipTrunkRegUserInfo(%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				lpfnCallback,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		return -1;
	}
}

int CtiDeviceIOCmd2(int nBId, PWORD cmdBuffer)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmDeviceIOCmd2(nBId, cmdBuffer);
		if (nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiDeviceIOCmd2 successed with Synway CTI");
			return nRslt;
		}
		else
		{
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR, "CtiDeviceIOCmd2 failed unknown CTIType");
		return -1;
	}
}

int CtiDeviceIOSDHLoopBack(int nBId, int nMode)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmDeviceIOSDHLoopBack(nBId, nMode);
		if (nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiDeviceIOCmd2 successed with Synway CTI");
			return nRslt;
		}
		else
		{
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR, "SsmDeviceIOSDHLoopBack failed unknown CTIType");
		return -1;
	}
}

int CtiGetContactId(int nCh, LPSTR pszContactId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		int nSize = 256;
		nRslt = SsmIpGetMessageField(nCh,1,pszContactId,&nSize);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiGetContactId(%d,%s) successed with Synway CTI",nCh,pszContactId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetContactId(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszContactId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetContactId(%d,%s) failed unknown CTIType",nCh,pszContactId);
		return -1;
	}
}


int CtiGetCallerIdEx(int nCh, LPSTR pszCallerId)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		//点对点呼叫时from字段中没有端口，注册时才有端口，这里获取来源的ip地址和端口
		//先获取from字段，如果没有端口再获取contact字段
		char szTempbuf[1200] = {0};
		nRslt = SsmGetCallerIdEx(nCh,szTempbuf);
		if(strlen(szTempbuf) > 255)
			szTempbuf[255] = '\0';
		strcpy(pszCallerId,szTempbuf);
#if 0
		char * pTemp = NULL;
		pTemp = strchr(pszCallerId,':');
		if (pTemp != NULL)
		{
			if (strchr(pTemp+1,':') == NULL)
			{
				int nSize = 256;
				nRslt = SsmIpGetMessageField(nCh,1,pszCallerId,&nSize);
			}
		}
#endif
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiGetCallerIdEx(%d,%s) successed with Synway CTI",nCh,pszCallerId);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetCallerIdEx(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszCallerId,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetCallerIdEx(%d,%s) failed unknown CTIType",nCh,pszCallerId);
		return -1;
	}
}
//	通道绑定，封装SsmTalkWith，参数、返回值亦与之相同
int CtiTalkWith(int nCh1,int nCh2)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmTalkWith(nCh1,nCh2);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiTalkWith(chid=%04d,chid=%04d) successed with Synway CTI",nCh1,nCh2);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiTalkWith(chid=%04d,chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh1,nCh2,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiTalkWith(%d,%d) failed unknown CTIType",nCh1,nCh2);
		return -1;
	}	
}
//	取消通道绑定，封装SsmStopTalkWith，参数、返回值亦与之相同
int CtiStopTalkWith(int nCh1,int nCh2)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		LogWrite(LOG_INFO, "CtiStopTalkWith(chid=%04d,chid=%04d) with Synway CTI", nCh1, nCh2);
		nRslt = SsmStopTalkWith(nCh1,nCh2);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStopTalkWith(chid=%04d,chid=%04d) successed with Synway CTI",nCh1,nCh2);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiStopTalkWith(chid=%04d,chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh1,nCh2,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStopTalkWith(%d,%d) failed unknown CTIType",nCh1,nCh2);
		return -1;
	}	
}
//	通道绑定，封装SsmTalkWithEx，参数、返回值亦与之相同
int CtiTalkWithEx(int nCh1,int nVlm1,int nCh2,int nVlm2)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmTalkWithEx(nCh1,nVlm1,nCh2,nVlm2);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiTalkWithEx(chid=%04d,%d,chid=%04d,%d) successed with Synway CTI",nCh1,nVlm1,nCh2,nVlm2);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiTalkWithEx(chid=%04d,%d,chid=%04d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh1,nVlm1,nCh2,nVlm2,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiTalkWithEx(%d,%d,%d,%d) failed unknown CTIType",nCh1,nVlm1,nCh2,nVlm2);
		return -1;
	}	
}
//	录音到文件按，封装SsmRecToFile，参数、返回值亦与之相同
int CtiRecToFile(int nCh, LPSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmRecToFile(nCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiRecToFile(%d,%s,%d,%d,%d,%d,%d) successed with Synway CTI",
				nCh, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask
				);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiRecToFile(%d,%s,%d,%d,%d,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiRecToFile(%d,%s,%d,%d,%d,%d,%d) failed unknown CTIType",
			nCh, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask);
		return -1;
	}
}
//	录音到文件，封装SsmRecToFileB，参数、返回值亦与之相同
int CtiRecToFileB(int nCh,LPSTR pszFileName,int nFormat,DWORD dwStartPos,DWORD dwBytes,DWORD dwTime,int nMask,pfnRecFileCallbackB pfnCallbackB, PVOID pVoid)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmRecToFileB(nCh,pszFileName,nFormat,dwStartPos,dwBytes,dwTime,nMask,pfnCallbackB,pVoid);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiRecToFileB(%d,%s,%d,%d,%d,%d,%d,0x%x,0x%x) successed with Synway CTI",
				nCh, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask,pfnCallbackB,pVoid
				);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiRecToFileB(%d,%s,%d,%d,%d,%d,%d,0x%x,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask,pfnCallbackB,pVoid,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiRecToFile(%d,%s,%d,%d,%d,%d,%d,0x%x,0x%x) failed unknown CTIType",
			nCh, pszFileName, nFormat, dwStartPos, dwBytes, dwTime, nMask,pfnCallbackB,pVoid);
		return -1;
	}
}
//	CtiStopRecToFile	停止录音到文件，封装SsmStopRecToFile，参数、返回值亦与之相同
int CtiStopRecToFile(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmStopRecToFile(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStopRecToFile(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiStopRecToFile(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStopRecToFile(%d) failed unknown CTIType",nCh);
		return -1;
	}	
}
//	录音到文件按，封装SsmRecToMem，参数、返回值亦与之相同
int CtiRecToMem(int nCh, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmRecToMem(nCh,nFormat,pBuf,dwBufSize,dwStartOffset);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiRecToMem(%d,%d,pBuf,%d,%d) successed with Synway CTI",
				nCh,nFormat,dwBufSize,dwStartOffset
				);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiRecToMem(%d,%d,pBuf,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,nFormat,dwBufSize,dwStartOffset,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiRecToMem(%d,%d,pBuf,%d,%d) failed unknown CTIType",
			nCh,nFormat,dwBufSize,dwStartOffset);
		return -1;
	}
}
//	停止录音到文件，封装SsmStopRecToFile，参数、返回值亦与之相同
int CtiStopRecToMem(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmStopRecToMem(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiStopRecToMem(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiStopRecToMem(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiStopRecToMem(%d) failed unknown CTIType",nCh);
		return -1;
	}	
}

#include<ctype.h>
char* strlwr( char* str )
{
	char* orig = str;
	// process the string
	for ( ; *str != '\0'; str++ )
	*str = tolower(*str);
	return orig;
}

int CtiGetIsdnRmtChNo(int nCh)
{
	int nRslt = -1;

	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetIsdnRmtChNo(nCh);
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetIsdnRmtChNo(%d) failed unknown CTIType", nCh);
		return -1;
	}
}

//	获取主叫信息，封装SsmGetCallerId，参数、返回值亦与之相同
int CtiGetCallerId(int nCh, LPSTR szCallerId, int nGetPlace)
{
	int nRslt = -1;
	int nIndex = 0;
	if(g_nCTIType == CTI_SYNWAY)
	{
		char szTempbuf[1200] = {0};
		nRslt = SsmGetCallerId(nCh,szTempbuf, nGetPlace);
		if(strlen(szTempbuf) > 255)
			szTempbuf[255] = '\0';
		strcpy(szCallerId,szTempbuf);
		//如果是IP卡，将USER部分剥离出来
		if(SsmGetChType(nCh) == 16)
		{
			char szTmpCallerId[256];
			char szBackUpCallerId[256];
			char* pStartStr = NULL;
			int nPassStr = 4;
			char* pEndStr = NULL;
			memset(szBackUpCallerId, 0, sizeof(szBackUpCallerId));

			strcpy(szBackUpCallerId,szCallerId);
			strcpy(szTmpCallerId,szCallerId);

			if (nGetPlace == 0 || nGetPlace == 2 || nGetPlace == 3)
			{//取user Name 作为主叫
				GetSIPUserName(szTmpCallerId, szCallerId);
			}
			else if (nGetPlace == 1)
			{//取displayname作为主叫
				char *pTmpEndStr = NULL;

				nPassStr = 1;
				if((pTmpEndStr = strstr(szTmpCallerId,"sip:")) == NULL)
				{
					if((pTmpEndStr = strstr(szTmpCallerId,"sips:")) == NULL)
					{
						if((pTmpEndStr = strstr(szTmpCallerId,"tel:")) == NULL)
						{
							LogWrite(LOG_INFO,"Ch %d CtiGetCallerId(chid=%04d) failed with Synway CTI",nCh,nCh);
							nRslt = -1;
							return nRslt;
						}
					}
				}
				nIndex=pTmpEndStr-szTmpCallerId>=0?pTmpEndStr-szTmpCallerId:0;
				pTmpEndStr=szBackUpCallerId+nIndex;
				pStartStr = strchr(szBackUpCallerId,'\"');
				if (pStartStr)
				{
					pStartStr += nPassStr;
					pEndStr = strchr(pStartStr,'\"');
					//"后面还有字符
					if (pEndStr && (pEndStr < pTmpEndStr))
					{
						strncpy(szCallerId,pStartStr,pEndStr - pStartStr);
						szCallerId[pEndStr - pStartStr] = 0;
					}
					else //单"肯定是有问题的
					{						
						LogWrite(LOG_INFO,"Ch %d CtiGetCallerId(chid=%04d) failed with Synway CTI",nCh,nCh);
						nRslt = -1;
						return nRslt;
					}
				}
				else //没有displayname
				{
					LogWrite(LOG_INFO,"Ch %d CtiGetCallerId(chid=%04d)) not found callerid!",nCh,nCh);
					memset(szCallerId,0,sizeof(szCallerId));
					strcpy(szCallerId,"unknown");
				}				
				nRslt = 0;
			}
		}
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO, "CtiGetCallerId(%d,%s,%d) successed with Synway CTI", nCh, szCallerId, nGetPlace);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetCallerId(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetCallerId(%d) failed unknown CTIType",nCh);
		return -1;
	}	
}

//	获取usertouser 字段信息
int CtiGetUsertoUserInfo(int nCh, LPSTR szUsertoUserInfo)
{
	int nRslt = -1;
	WORD wUsertoUserInfoLen = 0;
	if(g_nCTIType == CTI_SYNWAY)
	{
		char szTempbuf[1200] = {0};
		nRslt = SsmGetUsertoUserInfo(nCh, szTempbuf, &wUsertoUserInfoLen);
		if(wUsertoUserInfoLen > 272)
		{
			wUsertoUserInfoLen = 272;
		}
		strncpy(szUsertoUserInfo, szTempbuf, wUsertoUserInfoLen);

		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetUsertoUserInfo(%d) failed unknown CTIType", nCh);
		return -1;
	}	
}

//获取对端交换机发送给本端的isup消息中的可选字段 
int CtiGetIsupParameter(int nCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
                       PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetIsupParameter(nCh, ucMsgTypeCode, ucParamTypeCode, pucContent, wNumberOfBytesToWrite, lpNumberOfBytesWritten);
		if (0 == nRslt)
		{
			LogWrite(LOG_INFO,"CtiGetIsupParameter(chid=%04d,0x%08lx,0x%08lx,0x%08lx,%d,0x%08lx) successed with Synway CTI!",
				nCh,
				ucMsgTypeCode,
				ucParamTypeCode,
				pucContent,
				wNumberOfBytesToWrite,
				lpNumberOfBytesWritten);
			return nRslt;	
		}
		else 
		{
			LogWrite(LOG_WARNING,"CtiGetIsupParameter(chid=%04d,0x%08lx,0x%08lx,0x%08lx,%d,0x%08lx) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				ucMsgTypeCode,
				ucParamTypeCode,
				pucContent,
				wNumberOfBytesToWrite,
				lpNumberOfBytesWritten,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;	
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetIsupParameter(chid=%04d,0x%08lx,0x%08lx,0x%08lx,%d,0x%08lx) failed unknown CTIType",
			nCh,
			ucMsgTypeCode,
			ucParamTypeCode,
			pucContent,
			wNumberOfBytesToWrite,
			lpNumberOfBytesWritten);
		return -1;
	}
}

int GetSIPDisplayName(LPSTR pszURL, LPSTR szDisplayName)
{
	char szTmpCallerId[256];
	char* pStartStr = NULL;
	int nPassStr = 4;
	char* pEndStr = NULL;
	int nRslt = -1;
	strcpy(szTmpCallerId, strlwr(pszURL));

	char *pTmpEndStr = NULL;

	nPassStr = 1;
	if ((pTmpEndStr = strstr(szTmpCallerId, "sip:")) == NULL)
	{
		if ((pTmpEndStr = strstr(szTmpCallerId, "sips:")) == NULL)
		{
			nRslt = -1;
			return nRslt;
		}
	}
	pStartStr = strchr(szTmpCallerId, '\"');
	if (pStartStr)
	{
		pStartStr += nPassStr;
		pEndStr = strchr(pStartStr, '\"');
		//"后面还有字符
		if (pEndStr && (pEndStr < pTmpEndStr))
		{
			strncpy(szDisplayName, pStartStr, pEndStr - pStartStr);
			szDisplayName[pEndStr - pStartStr] = 0;
		}
		else //单"肯定是有问题的
		{
			nRslt = -1;
			return nRslt;
		}
	}
	else //没有displayname
	{
		memset(szDisplayName, 0, sizeof(szDisplayName));
		strcpy(szDisplayName, "unknown");
	}
	nRslt = 0;

	return nRslt;
}

int GetSIPUserName(LPSTR pszURL,LPSTR szUserName)
{
	char szTmpCallerId[256];
	char* pStartStr = NULL;
	int nPassStr = 4;
	char* pIndex = NULL;
	char* pEndStr = NULL;
	int nIndex = 0;
	char szBackUpCallerId[256];
	memset(szBackUpCallerId,0,sizeof(szBackUpCallerId));

	if (strlen(pszURL) > 255)
	{
		strncpy(szBackUpCallerId, pszURL,255);
		szBackUpCallerId[255] = 0;
		strncpy(szTmpCallerId, strlwr(pszURL),255);
		szTmpCallerId[255] = 0;
	}
	else
	{
	strcpy(szBackUpCallerId,pszURL);
	strcpy(szTmpCallerId,strlwr(pszURL));
	}

	if((pStartStr = strstr(szTmpCallerId,"sip:")) == NULL && (pStartStr = strstr(szTmpCallerId,"tel:")) == NULL)
	{
		if((pStartStr = strstr(szTmpCallerId,"sips:")) == NULL)
		{
			LogWrite(LOG_INFO,"GetSIPUserName(%s,%s) failed with Synway CTI",pszURL,pszURL);
			return -1;
		}
		nPassStr = 5;
	}
	//既然存在sip或者sips相关标志，指向原来的缓冲区
	nIndex=pStartStr-szTmpCallerId;
	pStartStr=szBackUpCallerId;
	pStartStr += nPassStr+nIndex;
	if((pEndStr = strrchr(pStartStr,'@')) == NULL)
	{
		memset(szUserName,0,sizeof(szUserName));
		if(strstr(szTmpCallerId,"tel:") != NULL || strstr(szTmpCallerId,"sip:") != NULL)
		{
			if ((pIndex=strchr(pStartStr,';')) != NULL)
			{
				memcpy(szUserName, pStartStr, pIndex-pStartStr);
				szUserName[pIndex-pStartStr] = 0;
				return 0;
			}
			else
			{
				strcpy(szUserName, pStartStr);
				return 0;
			}
		}

		LogWrite(LOG_INFO,"GetSIPUserName(%s,%s) not found username!",pszURL,pszURL);
		memset(szUserName,0,sizeof(szUserName));
		strcpy(szUserName,"unknown");
	}
	else
	{
		strncpy(szUserName,pStartStr,pEndStr - pStartStr);
		szUserName[pEndStr - pStartStr] = 0;
	}
	return 0;
}
//	获取被叫方号码信息，封装SsmGetPhoNumStr，参数、返回值亦与之相同
int CtiGetPhoNumStr(int nCh, LPSTR pszPhoNum,int nGetPlace)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		//如果是IP卡，将USER部分剥离出来
		if(SsmGetChType(nCh) == 16)
		{
			char szToLine[1200] = {0};
			if(nGetPlace == 0)
			{
				SsmGetPhoNumStr(nCh,szToLine);
				nRslt = GetSIPUserName(szToLine,pszPhoNum);
			}
			else
			{
				char szRequestLine[256] = {0};
				int nLen = 255;
				if(SsmIpGetMessageFieldA(nCh,"REQUEST",szRequestLine,&nLen) == -1)
				{
					LogWrite(LOG_INFO,"CtiGetPhoNumStr(chid=%04d,%s,%d) failed with Synway CTI",
						nCh,pszPhoNum,nGetPlace,
						SsmGetLastErrCode(),
						SsmGetLastErrMsgA()						
						);
					return -1;
				}
				nRslt = GetSIPUserName(szRequestLine,pszPhoNum);
			}
		}
		else
		{
			nRslt = SsmGetPhoNumStr(nCh,pszPhoNum);
		}

		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetPhoNumStr(%d,%s,%d) successed with Synway CTI",nCh,pszPhoNum,nGetPlace);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetPhoNumStr(chid=%04d,%s,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,pszPhoNum,nGetPlace,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetPhoNumStr(%d,%s,%d) failed unknown CTIType",nCh,pszPhoNum,nGetPlace);
		return -1;
	}
}
int CtiSearchIdleCallOutCh(WORD wSearchMode, DWORD dwPrecedence)
{
	int nRslt = -1;
	int nDirection = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSearchIdleCallOutCh(wSearchMode,dwPrecedence);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"SsmSearchIdleCallOutCh(%d,%d) successed with Synway CTI",wSearchMode,dwPrecedence);
			/* ++++ start +++++ add by gb 问题单号：OS-6948  SS1 双向呼叫*/	
			if(wSearchMode > 0x100) 
			{
				SsmGetAutoCallDirection(nRslt, &nDirection);
				if(nDirection == 0)
				{
					LogWrite(LOG_INFO, "SsmSetAutoCallDirection(chid=%04d,%d)", nRslt, 1);
					SsmSetAutoCallDirection(nRslt,TRUE,1);
				}
			}
			/* ++++ end +++++ add by gb 问题单号：OS-6948  SS1 双向呼叫*/
			return nRslt;
		}
		else
		{
			//LogWrite(LOG_INFO,"SsmSearchIdleCallOutCh(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
			//	wSearchMode,dwPrecedence,
			//	SsmGetLastErrCode(),
			//	SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"SsmSearchIdleCallOutCh(%d,%d) failed unknown CTIType",wSearchMode,dwPrecedence);
		return -1;
	}	
}
int CtiPickup(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmPickup(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiPickup(chid=%04d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiPickup(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiPickup(%d) failed unknown CTIType",nCh);
		return -1;
	}	
}
int CtiHangup(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmHangup(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiHangup(chid=%04d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiHangup(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiHangup(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
int CtiAutoDial(int nCh, LPCSTR szPhoNum)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmAutoDial(nCh,szPhoNum);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiAutoDial(chid=%04d,%s) successed with Synway CTI",nCh,szPhoNum);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiAutoDial(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,szPhoNum,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiAutoDial(%d,%s) failed unknown CTIType",nCh,szPhoNum);
		return -1;
	}
}

int CtiAppendPhoNum(int nCh, LPCSTR szPhoNum)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmAppendPhoNum(nCh, szPhoNum);
		if (nRslt >= 0)
		{
			LogWrite(LOG_INFO, "CtiAppendPhoNum(chid=%04d,%s) successed with Synway CTI", nCh, szPhoNum);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiAppendPhoNum(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh, szPhoNum,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR, "CtiAppendPhoNum(%d,%s) failed unknown CTIType", nCh, szPhoNum);
		return -1;
	}
}

int CtiBlockRemoteCh(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmBlockRemoteCh(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiBlockRemoteCh(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiBlockRemoteCh(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiBlockRemoteCh(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiUnblockRemoteCh(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmUnblockRemoteCh(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiUnblockRemoteCh(chid=%04d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiUnblockRemoteCh(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiUnblockRemoteCh(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiBlockLocalCh(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmBlockLocalCh(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiBlockLocalCh(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiBlockLocalCh(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiBlockLocalCh(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiUnblockLocalCh(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmUnblockLocalCh(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiUnblockLocalCh(chid=%04d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiUnblockLocalCh(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiUnblockLocalCh(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiGetRemoteChBlockStatus(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetRemoteChBlockStatus(nCh);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"SsmGetRemoteChBlockStatus(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			/*LogWrite(LOG_WARNING,"SsmGetRemoteChBlockStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());*/
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetRemoteChBlockStatus(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiGetLocalChBlockStatus(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetLocalChBlockStatus(nCh);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"SsmGetLocalChBlockStatus(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			/*LogWrite(LOG_WARNING,"SsmGetLocalChBlockStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());*/
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetLocalChBlockStatus(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiSetLoopBackPcm(int nLoopBackPcm, DWORD dwMode)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmLoopBackPCM(nLoopBackPcm,dwMode);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiLoopBack(%d,%d) successed with Synway CTI!",nLoopBackPcm,dwMode);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiLoopBack(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nLoopBackPcm,dwMode,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiLoopBack(%d,%d) failed unknown CTIType",nLoopBackPcm,dwMode);
		return -1;
	}
}

int CtiSetPTT(int nCh, int operation)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetPTT(nCh,operation);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetPTT(%d,%d) successed with Synway CTI!",nCh,operation);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiSetPTT(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,operation,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetPTT(%d,%d) failed unknown CTIType",nCh,operation);
		return -1;
	}
}

int CtiGetRTPLostPacket(u64 *pau64RTPData)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetRTPLostPacket(pau64RTPData);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetRTPLostPacket() successed with Synway CTI!");
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiGetRTPLostPacket() failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetRTPLostPacket() failed unknown CTIType");
		return -1;
	}
}



int CtiBlockRemotePcm(int nPcm, DWORD dwMode)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmBlockRemotePCM(nPcm,dwMode);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiBlockRemoteCh(%d,%d) successed with Synway CTI!",nPcm,dwMode);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiBlockRemoteCh(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nPcm,dwMode,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiBlockRemoteCh(%d,%d) failed unknown CTIType",nPcm,dwMode);
		return -1;
	}
}

int CtiUnblockRemotePcm(int nPcm, DWORD dwMode)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmUnblockRemotePCM(nPcm,dwMode);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiUnblockRemotePcm(%d,%d) successed with Synway CTI!",nPcm,dwMode);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiUnblockRemotePcm(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nPcm,dwMode,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiUnblockRemotePcm(%d,%d) failed unknown CTIType",nPcm,dwMode);
		return -1;
	}
}
#if 0
int CtiBlockLocalPcm(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmBlockLocalPCM(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiBlockLocalCh(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiBlockLocalCh(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiBlockLocalCh(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiUnblockLocalPcm(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmUnblockLocalPcm(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiUnblockLocalCh(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiUnblockLocalCh(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiUnblockLocalCh(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
#endif
int CtiGetRemotePcmBlockStatus(int nPcm, DWORD dwMode)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetRemotePCMBlockStatus(nPcm,dwMode);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"SsmGetRemoteChBlockStatus(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			/*LogWrite(LOG_WARNING,"SsmGetRemoteChBlockStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());*/
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetRemotePcmBlockStatus(%d) failed unknown CTIType",nPcm);
		return -1;
	}
}
#if 0
int CtiGetLocalPcmBlockStatus(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetLocalPcmBlockStatus(nCh);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"SsmGetLocalChBlockStatus(%d) successed with Synway CTI!",nCh);
			return nRslt;
		}
		else
		{
			/*LogWrite(LOG_WARNING,"SsmGetLocalChBlockStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());*/
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetLocalChBlockStatus(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
#endif

int CtiGetReleaseReason(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetReleaseReason(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetReleaseReason(chid=%04d) successed with Synway CTI! ReleaseReason=%d",nCh,nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiGetReleaseReason(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetReleaseReason(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiGetAutoDialFailureReason(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetAutoDialFailureReason(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetAutoDialFailureReason(chid=%04d) successed with Synway CTI!autoDialFailureReason=%d",nCh,nRslt);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiGetAutoDialFailureReason(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetAutoDialFailureReason(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiGetPendingReason(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetPendingReason(nCh);
		if(nRslt >= 0)
		{
			if (nRslt != CTI_PEND_WaitBckStpMsg)//等待用户设置被叫用户状态时先不打印挂起原因
			{
				LogWrite(LOG_INFO,"CtiGetPendingReason(chid=%04d) successed with Synway CTI!pendingReason=%d",nCh,nRslt);
			}
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiGetPendingReason(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetPendingReason(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
//	设置混音录音，封装SsmSetRecMixer，参数、返回值亦与之相同
int CtiSetRecMixer(int nCh, BOOL bEnRecMixer, int nMixerVolume)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetRecMixer(nCh,bEnRecMixer,nMixerVolume);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetRecMixer(%d,%d,%d) successed with Synway CTI",nCh,bEnRecMixer,nMixerVolume);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetRecMixer(%d,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,bEnRecMixer,nMixerVolume,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetRecMixer(%d,%d,%d) failed unknown CTIType",nCh,bEnRecMixer,nMixerVolume);
		return -1;
	}
}
//	设置录音音量，封装SsmSetRecVolume，参数、返回值亦与之相同
int CtiSetRecVolume(int nCh, int nVolume)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetRecVolume(nCh,nVolume);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiSetRecVolume(%d,%d) successed with Synway CTI",nCh,nVolume);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetRecVolume(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,nVolume,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetRecVolume(%d,%d) failed unknown CTIType",nCh,nVolume);
		return -1;
	}
}
//	获取DTMF，封装SsmGet1stDtmfClr，参数、返回值亦与之相同
int CtiGetDTMF(int nCh, char* pcDtmf)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGet1stDtmfClr(nCh,pcDtmf);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetDTMF(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetDTMF(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetDTMF(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

char* CtiGetDtmfStrA(int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetDtmfStrA(nCh);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetDtmfStrA(%d) failed unknown CTIType",nCh);
		return NULL;
	}
}

int CtiTxDTMF(int nCh, char* pcDtmf)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmTxDtmf(nCh,pcDtmf,-1);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiTxDTMF(chid=%04d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiTxDTMF(chid=%04d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiTxDTMF(%d) failed unknown CTIType",nCh);
		return -1;
	}
}


//	获取DTMF，封装SsmGetLastDtmf，参数、返回值亦与之相同
int CtiGetLastDTMF(int nCh, char* pcDtmf)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetLastDtmf(nCh,pcDtmf);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetLastDTMF(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetLastDTMF(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetLastDTMF(%d) failed unknown CTIType",nCh);
		return -1;
	}	
}
//	获取最大通道数，封装SsmGetMaxCh，参数、返回值亦与之相同
int CtiGetMaxCh()
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetMaxCh();
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetMaxCh() successed with Synway CTI");
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetMaxCh() failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetMaxCh() failed unknown CTIType");
		return -1;
	}
}
//	获取信号音检测器的检测结果，封装SsmGetToneAnalyzeResult，参数、返回值亦与之相同
int CtiGetToneAnalyzeResult(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetToneAnalyzeResult(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetToneAnalyzeResult(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetToneAnalyzeResult(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetToneAnalyzeResult(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

//	清空DTMF接收缓冲区，封装SsmClearRxDtmfBuf，参数、返回值亦与之相同
int CtiClearRxDtmfBuf(int nCh)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmClearRxDtmfBuf(nCh);
		if(nRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiClearRxDtmfBuf(%d) successed with Synway CTI",nCh);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiClearRxDtmfBuf(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiClearRxDtmfBuf(%d)  failed unknown CTIType");
		return -1;
	}
}

//	获取通道在当前状态的保持时间，封装SsmGetChStateKeepTime，参数、返回值亦与之相同
long CtiGetChStateKeepTime(int nCh)
{
	long lRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		lRslt = SsmGetChStateKeepTime(nCh);
		if(lRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetChStateKeepTime(%d) successed with Synway CTI",nCh);
			return lRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiGetChStateKeepTime(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return lRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetChStateKeepTime(%d)  failed unknown CTIType");
		return -1;
	}
}
//	获取通道在持续录音的时间长度，封装SsmGetRecTime，参数、返回值亦与之相同
long CtiGetRecTime(int nCh)
{
	long lRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		lRslt = SsmGetRecTime(nCh);
		if(lRslt >= 0)
		{
			LogWrite(LOG_INFO,"CtiGetRecTime(%d) successed with Synway CTI",nCh);
			return lRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetRecTime(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return lRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetRecTime(%d)  failed unknown CTIType");
		return -1;
	}
}


const char* const CtiIPGetCallerId(int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		const char* const szCallId = SsmIPGetCallerId(nCh);
		if(szCallId)
		{
			LogWrite(LOG_INFO,"CtiIPGetCallerId(chid=%04d) successed with Synway CTI",nCh);
			return szCallId;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiIPGetCallerId(chid=%04d) failed with Synway CTI!",nCh);
			return NULL;
		}
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiIPGetCallerId(%d)  failed unknown CTIType",nCh);
		return NULL;
	}
}

void CtiSetActiveSessionInfo(int ch,bool bDontChangeState)
{
	SsmSetActiveSessionInfo(ch,bDontChangeState);
	LogWrite(LOG_INFO,"SsmSetActiveSessionInfo(%d,%d)",ch,bDontChangeState);
}

int CtiGetActiveSession(int nLine,int ch)
{
	int rtn;
	rtn = SsmGetActiveSession(ch);
	//LogWrite(LOG_INFO,"GetActiveSession(%d) = %d at line %d",ch,rtn,nLine);

	return rtn;

}

int CtiIPGetStunPublicIP(int nBid,WORD nLocalPort,int nStunServerPort,LPSTR pstrStunServer,StunAddress4 *stunServerAdd,int flag)
{
	int rtn;	
	if(g_nCTIType == CTI_SYNWAY)
	{
		rtn = SsmIPGetStunPublicIP(nBid,nLocalPort,nStunServerPort,pstrStunServer,stunServerAdd,flag);
		LogWrite(LOG_INFO,"CtiIPGetStunPublicIP(%d,%d,%d,%s,%d) successed with Synway CTI,Nat type is %d",nBid,nLocalPort,nStunServerPort,pstrStunServer,flag,rtn);		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiIPGetStunPublicIP(%d,%d,%d,%s,%d)  failed unknown CTIType",nBid,nLocalPort,nStunServerPort,pstrStunServer,flag);
		return -1;
	}
	return rtn;
}

void CtiSetSyslogLevel(int nLevel)
{
	SsmSetSyslogLevel(nLevel);
	return;
}

#ifdef DIGITAL_GW
void CtiDisplayMSUInfo(int nDisplayL32Msu,int nDisplayL23Msu,int nShowDPCOPC,int nShowSNT,int nShowSNM,int nAutoTranslate,int nMaster)
{
	SsmDisplayMSUInfo(nDisplayL32Msu,nDisplayL23Msu,nShowDPCOPC,nShowSNT,nShowSNM,nAutoTranslate,nMaster);
	return;
}
#endif

int CtiLoadIndexData(int nSegNo, LPSTR pAlias, int nCodec, LPSTR pVocFile, long lStartPos, long lLen)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmLoadIndexData(nSegNo, pAlias, nCodec, pVocFile, lStartPos, lLen);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiLoadIndexData failed unknown CTIType");
		return -1;
	}
}

int CtiFreeIndexData(int nSegNo)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmFreeIndexData(nSegNo);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiFreeIndexData failed unknown CTIType");
		return -1;
	}
}

int CtiPlayIndexString(int nCh, LPSTR pszIdxStr,BOOL bCallWait)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmPlayIndexString(nCh, pszIdxStr, bCallWait); 
		if(!res)
			LogWrite(LOG_INFO,"Ch %d CtiPlayIndexString successful pszIdxStr=%s, bCallWait=%d\n", nCh,pszIdxStr, bCallWait);
		else
			LogWrite(LOG_ERROR,"Ch %d CtiPlayIndexString failed pszIdxStr=%s,bCallWait=%d. ErrCode=%d,ErrMsg=%s\n",
				nCh,
				pszIdxStr,
				bCallWait,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiPlayIndexString failed unknown CTIType");
		return -1;
	}
}

int CtiStopPlay(int nCh)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmStopPlay(nCh); 
		if(!res)
			LogWrite(LOG_INFO,"Ch %d CtiStopPlay successful", nCh);
		else
			LogWrite(LOG_ERROR,"Ch %d CtiStopPlay failed", nCh);
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"Ch %d CtiStopPlay failed unknown CTIType",nCh);
		return -1;
	}
}

int CtiGetTermsState(int nCh)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmGetTermsState(nCh); 
		LogWrite(LOG_INFO,"Ch %d CtiGetTermsState %d", nCh,res);
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"Ch %d CtiGetTermsState failed unknown CTIType",nCh);
		return -1;
	}
}

unsigned short CtiGetCPLDVersion(int num)
{
	unsigned short message[5];
	SsmGetHardwareMessage(message);
	return message[num];
}

unsigned short CtiGetSlotNum()
{
	unsigned short message[5];
	SsmGetHardwareMessage(message);
	return message[4];   //获取SlotNum
}

//	获取数字中继线的同步状态，封装SsmGetPcmLinkStatus，参数、返回值亦与之相同
int CtiGetPcmLinkStatus(int nPcmNo, PWORD pwPcmLinkStatus)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetPcmLinkStatus(nPcmNo,pwPcmLinkStatus);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiGetPcmLinkStatus(%d) successed with Synway CTI",nPcmNo);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetPcmLinkStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nPcmNo,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetPcmLinkStatus(%d) failed unknown CTIType",nPcmNo);
		return -1;
	}
}
//获取SS7信令链路组中的64kbps信令链路的工作状态。
int CtiGetMtp2Status(int nLinkNum)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetMtp2Status(nLinkNum);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiGetMtp2Status(%d) successed with Synway CTI",nLinkNum);
			return nRslt;
		}
		else
		{
			//LogWrite(LOG_ERROR,"CtiGetMtp2Status(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
			//	nLinkNum,
			//	SsmGetLastErrCode(),
			//	SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetMtp2Status(%d) failed unknown CTIType",nLinkNum);
		return -1;
	}
}
//获取ISDN协议HDLC链路的状态
int CtiISDNGetStatus(int nPcmNo, int *pL3Start, int *pL2DStatus, int *pL2D_L3Atom, int * pL3_L2DAtom, int *pRef_ind)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmISDNGetStatus(nPcmNo,pL3Start,pL2DStatus,pL2D_L3Atom,pL3_L2DAtom,pRef_ind);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiISDNGetStatus(%d) successed with Synway CTI",nPcmNo);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiISDNGetStatus(%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nPcmNo,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiISDNGetStatus(%d) failed unknown CTIType",nPcmNo);
		return -1;
	}
}
int CtiSetIsupFlag(int ch, int nType, DWORD dwValue, PVOID pV)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetIsupFlag(ch,nType,dwValue,pV);
		if(nRslt >= 0)
		{
			//LogWrite(LOG_INFO,"CtiISDNGetStatus(%d) successed with Synway CTI",nPcmNo);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetIsupFlag(chid=%04d,%d,%d,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,nType,dwValue,pV,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetIsupFlag(%d,%d,%d,0x%x) failed unknown CTIType",ch,nType,dwValue,pV);
		return -1;
	}
}	
int CtiSetIsupParameter(int nBCh,UCHAR ucMsgTypeCode,UCHAR ucParamTypeCode,WORD wLength,PUCHAR pucContent)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetIsupParameter(nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetIsupParameter(chid=%04d,%d,%d,%d,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetIsupParameter(%d,%d,%d,%d,0x%x) failed unknown CTIType",nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent);
		return -1;
	}
}	

int CtiSetIsdnParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,
		                PUCHAR pucContent, WORD wNumberOfBytesToWrite)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetIsdnParameter(nBCh,ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetIsdnParameter(chid=%04d,%d,%d,%d,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nBCh,ucMsgTypeCode,ucParamTypeCode,wNumberOfBytesToWrite,pucContent,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetIsdnParameter(%d,%d,%d,%d,0x%x) failed unknown CTIType",nBCh,ucMsgTypeCode,ucParamTypeCode,wNumberOfBytesToWrite,pucContent);
		return -1;
	}
}	

int CtiSetRtpEncrypt(int nValue)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetRtpEncrypt(nValue);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetRtpEncrypt failed");
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetRtpEncrypt failed unknown CTIType");
		return -1;
	}
}	

int CtiPhoSendR2(int nBCh, int nType)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		SsmPhoSendR2(nBCh, nType);
		LogWrite(LOG_INFO,"SsmPhoSendR2(%d,%d) ", nBCh,nType);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSendR2(%d) failed unknown CTIType", nBCh);
		return -1;
	}
}


int CtiSetNumType(int ch, int nNumClass, int nNumType)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetNumType(ch,nNumClass,nNumType);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetNumType(chid=%04d,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,nNumClass,nNumType,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetNumType(%d,%d,%d) failed unknown CTIType",ch,nNumClass,nNumType);
		return -1;
	}
}
int CtiSetTupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode, WORD wLength, PUCHAR pucContent)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetTupParameter(nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetTupParameter(chid=%04d,%d,%d,%d,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetTupParameter(%d,%d,%d,%d,0x%x) failed unknown CTIType",nBCh,ucMsgTypeCode,ucParamTypeCode,wLength,pucContent);
		return -1;
	}
}

int CtiGetIsupFlag(int ch, int nType, DWORD* pdwValue)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetIsupFlag(ch,nType,pdwValue);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetIsupFlag(chid=%04d,%d,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,nType,pdwValue,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetIsupFlag(%d,%d,0x%x) failed unknown CTIType",ch,nType,pdwValue);
		return -1;
	}
}
int CtiGetNumType(int ch, int nNumClass, int* pnNumType)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetNumType(ch,nNumClass,pnNumType);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiGetNumType(chid=%04d,%d,0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				ch,nNumClass,pnNumType,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetNumType(%d,%d,0x%x) failed unknown CTIType",ch,nNumClass,pnNumType);
		return -1;
	}
}
int CtiGetTupParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)
{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetTupParameter(nBCh,ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite,lpNumberOfBytesWritten);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR,"SsmGetTupParameter(chid=%04d,%d,%d,%d,0x%x,%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nBCh,ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite,*lpNumberOfBytesWritten,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}
		
	}
	else
	{
		LogWrite(LOG_ERROR,"SsmGetTupParameter(%d,%d,%d,%d,0x%x,%d,%d) failed unknown CTIType",
			nBCh,ucMsgTypeCode,ucParamTypeCode,pucContent,wNumberOfBytesToWrite,*lpNumberOfBytesWritten);
		return -1;
	}
}

int CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(int nCh, int *p18xCode)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSipMsgIpSideIfSendToneByFieldPEarlyMedia(nCh, p18xCode);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia failed unknown CTIType");
		return -1;
	}		
}

int CtiSipMsgSetHeaderA(int nCh,char* h_Name,char* h_Value)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSipMsgSetHeaderA(nCh,h_Name,h_Value);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipMsgSetHeaderA failed unknown CTIType");
		return -1;
	}		
}
int CtiSetSipTrunkCodecInfo(int nIndex, char *pCodec, int *pCodecTime, char *szIP, char *szOutBoundIP, char *szRegister, char *szRealm, int nSipEnableEncrypt, unsigned char *ucEncryptkey, bool bRtpEnableEncrypt)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetSipTrunkCodecInfo(nIndex,pCodec,pCodecTime,szIP,szOutBoundIP,szRegister,szRealm,nSipEnableEncrypt,ucEncryptkey,bRtpEnableEncrypt);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetSipTrunkCodecInfo failed unknown CTIType");
		return -1;
	}		
}

int CtiSetParam(int nCh, int nSIPtrunkIndex, int nSendDTMFType, int nFaxMode, void *pstSipTrunkParam)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetParam(nCh, nSIPtrunkIndex, nSendDTMFType,nFaxMode,pstSipTrunkParam);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetParam(ch=%04d,%d,%d,%d) failed unknown CTIType", nCh, nSIPtrunkIndex, nSendDTMFType,nFaxMode);
		return -1;
	}
}

int CtiCheckSend100Rel(int nCh)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmCheckSend100Rel(nCh);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiCheckSend100Rel failed unknown CTIType");
		return -1;
	}
}

/******************************************************************************
 *	CtiTransStat
 * ----------------------------------------------------------------------------
 *	General: 将通道状态翻译成字符。
 *
 *	nState: 通道状态
 *
 *	szMsg: 翻译的字符串
 *
 *	return:	 无
 *****************************************************************************/
void CtiTransStat(int nState,char* szMsg)
{

}
//注册录音回调
void CtiRecCB(pfnCallBack cb)
{
	g_RecCb = cb;
}
inline void ChStateOp(int nCh,int nState,int nAppend,DWORD dwParam)
{
	if(g_ChStateCb)
	{
		g_ChStateCb(nCh,nState,nAppend,dwParam);
		return ;
	}
	
	//LogWrite(LOG_ERROR,"Call ChStateCb failed fun(%d,%d)=NULL",nCh,nState);
}
//注册通道状态改变回调
void CtiChStateCB(pfnCallBack cb)
{
	if(!g_ChStateCb)
	{
		g_ChStateCb = cb;
		//先把所有通道状态轮询一遍，否则会丢事件
		int i;
		int nMaxCh = SsmGetMaxCh();
		for(i = 0; i < nMaxCh; i++)
		{
			ChStateOp(i,SsmGetChState(i),CTI_CHG_ChState,SsmGetChState(i));
		}
		EVENT_SET_INFO EventMode;
		EventMode.dwWorkMode = EVENT_CALLBACK;
		EventMode.lpHandlerParam = (void *)SynwayEventCallback;
		EventMode.dwUser = NULL;
		SsmSetEvent(0xffff,-1,TRUE, &EventMode);
		SsmStartTimer(CTI_TIME_PERIOD,TIMER_PERIODIC);
	}
}
inline void RecOp(int nCh,int nState,int nAppend,DWORD dwParam)
{
	if(g_RecCb)
	{
		g_RecCb(nCh,nState,nAppend,dwParam);
		return ;
	}

	//LogWrite(LOG_ERROR,"Call RecCb failed fun(%d,%d)=NULL",nCh,nState);
}

//三汇的事件回调函数
//return -1表示退出回调功能
//NOTE:ChStateOp一定是要在RecOp前面的
int CALLBACK SynwayEventCallback(PSSM_EVENT pEvent)
{
	DWORD dwTick = GetTickCount();
	DWORD dwTick2;
	
	//LogWrite(LOG_INFO,"EventCallBack Code = 0x%x,chid=%04d,dwParam = 0x%x",pEvent->wEventCode,pEvent->nReference,pEvent->dwParam);
	
	switch(pEvent->wEventCode)
	{
	case E_CHG_ChState:	//通道状态改变
		ChStateOp(pEvent->nReference,(pEvent->dwParam & 0x0000FFFF),pEvent->wEventCode,pEvent->dwParam);		
		//LogWrite(LOG_INFO,"ch %d state change %d",pEvent->nReference,(pEvent->dwParam & 0x0000FFFF));
		break;
	case E_CHG_RcvDTMF:	//DTMF
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_SYS_TIMEOUT:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_CHG_CIDExBuf:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_CHG_FlashCount:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_PROC_SendDTMF:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_RCV_Ss7IsupCpg://收到CPG消息
		ChStateOp(pEvent->nReference, -1, pEvent->wEventCode, pEvent->dwParam);
		break;
	case E_CHG_ISUPCHBLOCK:
		ChStateOp(pEvent->nReference, -1, pEvent->wEventCode, pEvent->dwParam);
		break;
	case E_CHG_ISUPPCMBLOCK:
		ChStateOp(pEvent->nReference, -1, pEvent->wEventCode, pEvent->dwParam);
		break;
#ifdef DIGITAL_GW
	case E_CHG_BUSY:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
#else
	case E_NET_CUTOFF_ESCAPE:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
#endif
	case E_CHG_ToneAnalyze:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
#ifdef ANALOG_GW		
	case E_CHG_REDIRECT:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
#endif

	case E_RCV_PRACK:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_PROC_PlayEnd:
		ChStateOp(pEvent->nReference,-1,pEvent->wEventCode,pEvent->dwParam);
		break;
	case E_PROC_AutoDial:
		ChStateOp(pEvent->nReference, -1, pEvent->wEventCode, pEvent->dwParam);
		break;
	case E_CHG_COR:
		ChStateOp(pEvent->nReference, -1, pEvent->wEventCode, pEvent->dwParam);
		break;
	default:
		break;
	}

	dwTick2 = GetTickCount();
	if (dwTick2 - dwTick > 10)
	{
		LogWrite(LOG_INFO, "EventCallBack Code = 0x%x,chid=%04d,dwParam = 0x%x End diff=%d", pEvent->wEventCode, pEvent->nReference, pEvent->dwParam, dwTick2 - dwTick);
	}
	else
	{
		if (pEvent->wEventCode != E_SYS_TIMEOUT)
		{
		LogWrite(LOG_INFO, "EventCallBack Code = 0x%x,chid=%04d,dwParam = 0x%x End 0", pEvent->wEventCode, pEvent->nReference, pEvent->dwParam);
	}
	}


	return 0;
}

/******************************************************************************
 *	CtiGetPolarState
 * ----------------------------------------------------------------------------
 *	General: 获取通道极性。
 *
 *	nCh: 需要获取极性的通道号
 *
 *	return:	 0,1 成功 -1 失败
 *****************************************************************************/
int CtiGetPolarState(int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		int nPolarState = SsmGetPolarState(nCh);
		if(-1 == nPolarState)
			LogWrite(LOG_WARNING,"CtiGetPolarState(%d) not support",nCh);
		return nPolarState;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetChState(%d) failed unknown CTIType",nCh);
		return -1;
	}
}

/******************************************************************************
 *	CtiSetPolarState
 * ----------------------------------------------------------------------------
 *	General: 设置通道极性。
 *
 *	nCh: 需要设置极性的通道号
 *
 *	return:	 0 成功 -1 失败
 *****************************************************************************/
int CtiSetPolarState(int nCh, int nPolar)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		if(-1 == SsmSetPolarState(nCh, nPolar))
		{
			LogWrite(LOG_WARNING,"CtiSetPolarState(%d) not support",nCh);
			return -1;
		}
		return 0;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetChState(%d) failed unknown CTIType",nCh);
		return -1;
	}
}
#ifdef ANALOG_GW
/******************************************************************************
 *	CtiGetPhyLinkStat
 * ----------------------------------------------------------------------------
 *	General: 获取eth0、eth1的连接状态。
 *
 *	stat: 传下去的Link状态指针
 *
 *	return:	 0 成功 -1 失败
 *****************************************************************************/

int CtiGetPhyLinkStat(int **stat)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		SsmGetPhyLinkStat(stat); 
		return 0;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetPhyLinkStat failed unknown CTIType");
		return -1;
	}
}
#endif
/******************************************************************************
 *	CtiGetLineVoltage
 * ----------------------------------------------------------------------------
 *	General: 获取线电压。
 *
 *	nCh: 传下去的通道号
 *
 *	return:	 -1 失败
 *****************************************************************************/
int CtiGetLineVoltage(int nCh)
{
	if(g_nCTIType == CTI_SYNWAY)
	{
		return SsmGetLineVoltage(nCh); 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetLineVoltage failed unknown CTIType");
		return -1;
	}
}

/******************************************************************************
 *	CtiSetRcvRegisterCallBack
 * ----------------------------------------------------------------------------
 *	General: 设置收到注册消息后的回调函数。
 *
 *	RcvRegisterCallBack: 回调函数
 *
 *	return:	 0 成功 -1 失败
 *****************************************************************************/
int CtiSetRcvRegisterCallBack(RCVREGISTER RcvRegisterCallBack, int nSupportSipAgent)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetRcvRegisterCallBack(RcvRegisterCallBack, nSupportSipAgent);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetRcvRegisterCallBack failed unknown CTIType");
		return -1;
	}
}

int CtiRegisterToRemoteCallBack(REGISTERTOREMOTE RcvRegisterCallBack)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetRegisterToRemoteCallBack(RcvRegisterCallBack);
		return res; 
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiRegisterToRemoteCallBack failed unknown CTIType");
		return -1;
	}
}

int CtiSetSipPara(char *pName)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetSipPara(pName);
		if(!res)
		{
			//LogWrite(LOG_INFO,"CtiSetSipPara(%s) successful",pName);
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetSipPara(%s) failed",pName);
			printf("CtiSetSipPara(%s) failed",pName);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetSipPara failed unknown CTIType");
		return -1;
	}
}

int CtiSetPstnPara(char *pName)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetPstnPara(pName);
		printf("CtiSetPstnPara(%s)\n",pName);
		if(!res)
		{
			LogWrite(LOG_INFO,"CtiSetPstnPara(%s) successful",pName);
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSetPstnPara(%s) failed",pName);
			printf("CtiSetPstnPara(%s) successful",pName);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetPstnPara failed unknown CTIType");
		return -1;
	}
}

int CtiResetOctPara(int nBId)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmResetOctPara(nBId);
		printf("CtiResetOctPara(%d)\n",nBId);
		if(!res)
		{
			LogWrite(LOG_INFO,"CtiResetOctPara(%d) successful",nBId);
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiResetOctPara(%d) failed",nBId);
			printf("CtiResetOctPara(%d) successful",nBId);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiResetOctPara failed unknown CTIType");
		return -1;
	}
}

int CtiSetChRtpEncrypt(int nCh, BOOL bEnable)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetChRtpEncrypt(nCh, bEnable);
		if(!res)
		{
			LogWrite(LOG_INFO,"CtiSetChRtpEncrypt(chid=%04d,%d) successful",nCh,bEnable);
		}
		else
		{
			//LogWrite(LOG_ERROR,"CtiSetChRtpEncrypt(chid=%04d,%d) failed",nCh,bEnable);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetChRtpEncrypt failed unknown CTIType");
		return -1;
	}
}


int CtiSetBindFlag(int nCh, BOOL bFlag)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSetBindFlag(nCh, bFlag);
		if(!res)
		{
			LogWrite(LOG_INFO,"CtiSetBindFlag(chid=%04d,%d) successful",nCh,bFlag);
		}
		else
		{
			//LogWrite(LOG_ERROR,"CtiSetBindFlag(chid=%04d,%d) failed",nCh,bFlag);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSetBindFlag failed unknown CTIType");
		return -1;
	}
}


int CtiSipSendOptions(char *pRemoteAddr, int nIPId, int nPortId, char *pName, char *pData, int nSipTransportProtocol) 
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSipSendOptions(pRemoteAddr, nIPId, nPortId, pName, pData, nSipTransportProtocol);

		if(!res)
		{
			LogWrite(LOG_INFO, "CtiSipSendOptions(%s,%d,%d,%s,%s,%d) successful", pRemoteAddr, nIPId, nPortId, pName, pData, nSipTransportProtocol);
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSipSendOptions(%s,%d,%d,%s,%s,%d) failed", pRemoteAddr, nIPId, nPortId, pName, pData, nSipTransportProtocol);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipSendOptions failed unknown CTIType");
		return -1;
	}
}

int CtiSipGetRemoteStatusByOptions(char *pRemoteAddr)
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSipGetRemoteStatusByOptions(pRemoteAddr);
		if(!res)
		{
			LogWrite(LOG_INFO,"CtiSipGetRemoteStatusByOptions(%s) successful",pRemoteAddr);
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipGetRemoteStatusByOptions(%s) failed",pRemoteAddr);
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipGetRemoteStatusByOptions failed unknown CTIType");
		return -1;
	}
}

int CtiSipFreeOptionsInfo()
{
	int res;
	if(g_nCTIType == CTI_SYNWAY)
	{
		res = SsmSipFreeOptionsInfo();
		if(!res)
		{
			LogWrite(LOG_INFO,"CtiSipFreeOptionsInfo() successful");
		}
		else
		{
			LogWrite(LOG_ERROR,"CtiSipFreeOptionsInfo() failed");
		}
		return res;
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiSipFreeOptionsInfo failed unknown CTIType");
		return -1;
	}
}

//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
int CtiGetSipInviteNum(char* szRemoteHost)
{
	int nNum;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nNum = SsmGetSipInviteNum(szRemoteHost);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetSipInviteNum failed unknown CTIType");
		return -1;
	}	
	return nNum;
}
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率

//add by gb . ntype = 1 is E1 power up/down, nType = 0 is E1 backup;
int CtiSetPcmPowerDown(int nPcmNo, int nPowerMode,int nType)
{
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetPcmPowerDown(nPcmNo, nPowerMode, nType);
		if (nRslt == 0)
		{
			LogWrite(LOG_INFO, "CtiSetPcmPowerDown(%d,%d) success!", nPcmNo, nPowerMode);
			return nRslt;
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSetPcmPowerDown(%d,%d) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nPcmNo, nPowerMode,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR, "CtiSetPcmPowerDown(%d,%d) failed unknown CTIType", nPcmNo, nPowerMode);
		return -1;
	}
}

int CtiGetIPbyDomainName(char* DomainName, char *IPAddress)
{
	int nNum;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nNum = SsmGetIPbyDomainName(DomainName, IPAddress);
	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetIPbyDomainName failed unknown CTIType");
		return -1;
	}	
	return nNum;
}

#if defined(SMG3064_FR)|| defined(SBO2000_FR)
extern bool BuildBind_Recorder(int nPcm, unsigned long ulRemoteIP, unsigned short usRemotePort, int nIPId);
void BreakBind_Recorder();
#endif

int CtiSetListener(int ch, BOOL bStart, LPCSTR strListenerIP, WORD wListenerPort,int nEth)
{
#if defined(SMG3064_FR)|| defined(SBO2000_FR) //如果是前置路由，前置路由需要建立二级监听转发关系，内部地址由通道决定。端口固定为8192.ch为pcm号，用于确定与哪个内部模块建立转发关系。
	if (bStart)
	{
		in_addr remoteaddr;
		inet_aton(strListenerIP, &remoteaddr);
		BuildBind_Recorder(ch ,remoteaddr.s_addr,wListenerPort,nEth);
	}
	else
	{
		BreakBind_Recorder();
	}
#else
	int nRslt = -1;
	if (g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmSetListener(ch, bStart, strListenerIP, wListenerPort,nEth);
		if (nRslt == 0)
		{
			LogWrite(LOG_ERROR, "CtiSetListener(chid=%04d,%d,%s,%d,%d) success.", ch, bStart, strListenerIP, wListenerPort,nEth);
		}
		else
		{
			LogWrite(LOG_ERROR, "CtiSetListener(chid=%04d,%d,%s,%d,%d) failed.", ch, bStart, strListenerIP, wListenerPort,nEth);
		}
		return nRslt;
	}
	else
	{
		LogWrite(LOG_ERROR, "CtiSetListener(%d,%d) failed unknown CTIType", ch, bStart);
		return NULL;
	}
#endif
}

int CtiGetSipGroupToPhNumChange(int channel)
{
	return SsmGetSipTrunkGroupToPhNumChange(channel);
}


void* CtiGetInviteAddrFromIpLayer(int channel)
{
	return SsmGetInviteAddrFromIpLayer(channel);
}

int CtiGetIsdnParameter(int nBCh, UCHAR ucMsgTypeCode, UCHAR ucParamTypeCode,UCHAR ucParamIndex,
						PUCHAR pucContent, WORD wNumberOfBytesToWrite, LPWORD lpNumberOfBytesWritten)

{
	int nRslt = -1;
	if(g_nCTIType == CTI_SYNWAY)
	{
		nRslt = SsmGetIsdnParameter(nBCh, ucMsgTypeCode, ucParamTypeCode, ucParamIndex, pucContent, wNumberOfBytesToWrite, lpNumberOfBytesWritten);
		if(nRslt >= 0)
		{
			return nRslt;
		}
		else
		{
			LogWrite(LOG_WARNING,"CtiGetIsdnParameter(ch %d MsgType 0x%x ParamTypeCode 0x%x ParamIndex 0x%x) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nBCh, ucMsgTypeCode, ucParamTypeCode, ucParamIndex,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
			return nRslt;
		}

	}
	else
	{
		LogWrite(LOG_ERROR,"CtiGetIsdnParameter(ch %d MsgType 0x%x ParamTypeCode 0x%x ParamIndex 0x%x) failed unknown CTIType", nBCh, ucMsgTypeCode, ucParamTypeCode, ucParamIndex);
		return -1;
	}
}

#endif

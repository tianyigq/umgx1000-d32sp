

#include "SpyDASS2_Msg.h"
#include "pcm.h"
#include "shssm.h"
#include "Spy.h"
#include "hwdll.h"
//最大的数据链路数,全局,初始化=0
BYTE gDASS2MaxLinkerNum=0;
PDASS2MSGLINK g_pDass2ML[MAX_DASS2_ML_PCM][MAX_DASS2_ML_TS];

void SpyDASS2CloseAllMsgLink(void)
{
	BYTE i=0,j=0;
	for (i=0; i<gDASS2MaxLinkerNum;i++ )
	{
		for (j=0; j<MAX_DASS2_ML_TS;j++)
		{
			if (g_pDass2ML[i][j])
			{
				GlobalFree(g_pDass2ML[i][j]);
				g_pDass2ML[i][j] = NULL;
			}
		}
	}

	return ;
}

void SpyDASS2InitMsgLink(BYTE nTotalLink)
{
	BYTE i=0,j=0;
	for (i=0; i<nTotalLink;i++ )
	{
		for (j=0; j<MAX_DASS2_ML_TS;j++)
			g_pDass2ML[i][j]=(PDASS2MSGLINK)GlobalAlloc(GPTR,sizeof(DASS2MSGLINK));
	}
	gDASS2MaxLinkerNum=nTotalLink;
}

int SpyDASS2AnalyseMsg(UCHAR ucLocalPcmId, PUCHAR pucMsg_Data, WORD wMsg_Len)
{
	BYTE	ucTimeSlot=0xff;	//msg form which time slot
	BYTE	ucMsg_Type=0xff;
	BYTE	ucDirection=0xff;
	WORD	wMsg_Offset=0;
	INT		nRet=-1;
	PSPYCICINFO pSpyCicInfo;
	
	PDASS2MSGLINK pLink=NULL;
	ucDirection=*(pucMsg_Data+0);			//得到消息方向
	ucTimeSlot=*(pucMsg_Data+1);			//得到消息时隙
	wMsg_Offset+=2;
	if (ucTimeSlot<16)
	{
		int nSpyCic = pAppSpyCIC[ucTimeSlot-1].nSpyCic;
		pSpyCicInfo = &pSpyPCMInfo[ucLocalPcmId].SpyCICInfo[nSpyCic];
	}
	else
	{
		int nSpyCic = pAppSpyCIC[ucTimeSlot-2].nSpyCic;
		pSpyCicInfo = &pSpyPCMInfo[ucLocalPcmId].SpyCICInfo[nSpyCic];
		
	}
	
	pLink=g_pDass2ML[ucLocalPcmId][ucTimeSlot];
	ucMsg_Type=*(pucMsg_Data+wMsg_Offset);			//得到消息类型
	wMsg_Offset++;									//Point to next

	pLink->ucMsg_Type=ucMsg_Type;	//record msg type

	PCALL_OP p = &pSpyCicInfo->pCallInCh->CallOp;
	switch(ucMsg_Type)
	{
	case MSG_CS:
		break;
	case MSG_ICIC:
		SpyDASS2ResetLink(pLink);	//reset one link
		memset(p->ucCalled_Num,0,50);
		p->ucCalled_Num_Len = 0;
		memset(p->ucCalling_Num,0,50);
		p->ucCalling_Num_Len = 0;
		//get sic 
		nRet=SpyDASS2GetSIC(pucMsg_Data,wMsg_Len,wMsg_Offset,pLink);
		if (nRet == -1)
		{
			return -1;	//must have sic!
		}
		//get selection filed
		wMsg_Offset=nRet;
		nRet=SpyDASS2GetSelField(pucMsg_Data+wMsg_Offset,wMsg_Len-wMsg_Offset,0,pLink,p);
		if (pLink->wTotalSelSIS > 0 )
		{
			for (int i=0;i<pLink->wTotalSelSIS;i++)
			{
				SpyDASS2_ProcessSIS(pLink->szSelSIS[i],pLink,p);
			}
		}

		p->wCallStep=CALL_INITIATED;

		break;
	case MSG_ICII:
		memset(p->ucCalled_Num,0,50);
		p->ucCalled_Num_Len = 0;
		memset(p->ucCalling_Num,0,50);
		p->ucCalling_Num_Len = 0;
		SpyDASS2ResetLink(pLink);	//reset one link
		//get sic 
		nRet=SpyDASS2GetSIC(pucMsg_Data,wMsg_Len,wMsg_Offset,pLink);
		if (nRet == -1)
		{
			return -1;	//must have sic!
		}
		//get selection filed
		wMsg_Offset=nRet;
		nRet=SpyDASS2GetSelField(pucMsg_Data+wMsg_Offset,wMsg_Len-wMsg_Offset,0,pLink,p);
		if (pLink->wTotalSelSIS > 0 )
		{
			for (int i=0;i<pLink->wTotalSelSIS;i++)
			{
				SpyDASS2_ProcessSIS(pLink->szSelSIS[i],pLink,p);
			}
		}
		
		p->wCallStep=CALL_INITIATED;
		
		break;
	case MSG_SCII:
		nRet=SpyDASS2GetSelField(pucMsg_Data+3,wMsg_Len-3,0,pLink,p);
		if (pLink->wTotalSelSIS > 0 )
		{
			for (int i=0;i<pLink->wTotalSelSIS;i++)
			{
				SpyDASS2_ProcessSIS(pLink->szSelSIS[i],pLink,p);
			}
		}
		p->wCallStep=CALL_INITIATED;
		break;
	case MSG_SCIC:
		nRet=SpyDASS2GetSelField(pucMsg_Data+3,wMsg_Len-3,0,pLink,p);
		if (pLink->wTotalSelSIS > 0 )
		{
			for (int i=0;i<pLink->wTotalSelSIS;i++)
			{
				SpyDASS2_ProcessSIS(pLink->szSelSIS[i],pLink,p);
			}
		}
		p->wCallStep=CALL_INITIATED;
		break;
	case MSG_CAM:
		break;
	case MSG_CA:
		p->wCallStep=CALL_RINGING;	
		break;
	case MSG_CCM:
		p->wCallStep=CALL_TALKING;
		if (ucDirection==1)
		{
			pSpyCicInfo->pCallInCh = pSpyCicInfo->pCh[0];
		}
		if (ucDirection==0)
		{
			pSpyCicInfo->pCallInCh = pSpyCicInfo->pCh[1];
		}
		break;
	case MSG_CRM_CCF_CIM:
		memset(p->ucCalled_Num,0,50);
		p->ucCalled_Num_Len = 0;
		memset(p->ucCalling_Num,0,50);
		p->ucCalling_Num_Len = 0;
		SpyDASS2ResetLink(pLink);	//reset one link

		pLink->ucClearCause=*(pucMsg_Data+wMsg_Offset);
		wMsg_Offset++;
		//Indication field is discards
		p->wCallStep=CALL_HANGUP;
		break;
	default:
	    break;
	}

	return 0;
}

//Get SIC from msg,
//SUCCESS : return New msg offset.
//FAILED : return -1
int SpyDASS2GetSIC(PUCHAR pucMsg_Data,WORD wMsg_Len,WORD wMsg_Offset,PDASS2MSGLINK pLink)
{
	BYTE ucTemp=0;

	BOOL	b31KAudio=FALSE;
	BOOL	bExtOct2=FALSE;

	ucTemp=*(pucMsg_Data+wMsg_Offset);
	pLink->ucSicData=ucTemp&0xf;
	pLink->ucSicType=(ucTemp>>4)&0x7;
	pLink->ucSicExtBit=ucTemp>>7;
	wMsg_Offset++;

	if (pLink->ucSicExtBit)	//extend to bit 2 (SIC的长度小于1或者大于2都是无效的)
	{
		if (pLink->ucSicType == 0x01 && pLink->ucSicData == 0x08)
		{
			b31KAudio=TRUE;
		}
		if (!b31KAudio)	//not 3.1k audio
		{
				//这些信息不是很重要，就先不解析了
		}
		wMsg_Offset++;

		ucTemp=*(pucMsg_Data+wMsg_Offset);	//check next octs is have
		if (ucTemp & 0x80)
		{
			return -1;	//ext to octs 3 is invalid
		}
	}
	return wMsg_Offset;	//Success
}

//Get Selection field from msg,
//SUCCESS : return New msg offset.
//FAILED : return -1
int SpyDASS2GetSelField(PUCHAR pucMsg_Data,WORD wMsg_Len,WORD wMsg_Offset,PDASS2MSGLINK pLink,PCALL_OP p)
{
	BYTE ucTemp=0;
	
	int nStart=-1;
	WORD wEnd=0;
	WORD wItem=0;

	WORD wDAStart=0;
	for (WORD i=wMsg_Offset;i<wMsg_Len;i++)
	{
		if (pucMsg_Data[i] == SEL_SIS_START1 || pucMsg_Data[i] == SEL_SIS_START2)
		{
			if (nStart == -1)
			{
				nStart=i;
			}
			else
			{
				if (i - nStart == 1)	//mean we get '*#' or '**' start!
				{
					nStart=i;	//make new start!
				}
			}
		}
		if (pucMsg_Data[i] == SEL_SIS_END)	//include para
		{
			if (nStart != -1 && i-nStart>1)
			{
				wEnd=i;	//real end
				strncpy(pLink->szSelSIS[wItem],(PCHAR)pucMsg_Data+nStart,wEnd-nStart+1);
				wItem++;

				nStart=-1;	//clear start flag

				wDAStart=i+1;	//record the "'last" # for DA
			}
		}
	}
	
	pLink->wTotalSelSIS=wItem;


	if (wDAStart < wMsg_Len)	//have DA
	{
		memcpy(pLink->szSelDA,(PCHAR)pucMsg_Data+wDAStart,wMsg_Len-wDAStart);
//		DbgPrint("get DA,content is %s",pLink->szSelDA);
		//DA is called number
		//检查被叫号码是否已经存在，消息存在重发！
		if ((strcmp((char*)p->ucCalled_Num,pLink->szSelDA) ==0) && (p->ucCalled_Num_Len == wMsg_Len-wDAStart))
		{
			//已经获取到被叫号码，则不再获取新的被叫号码
		}
		else
		{
			strcat((char*)p->ucCalled_Num,pLink->szSelDA);
			p->ucCalled_Num_Len+=wMsg_Len-wDAStart;
		}
	}
	return wMsg_Len;	//Success,no more data
}


//Get Indication field from msg,
//SUCCESS : return New msg offset.
//FAILED : return -1
int SpyDASS2GetIndField(PUCHAR pucMsg_Data,WORD wMsg_Len,WORD wMsg_Offset,PDASS2MSGLINK pLink)
{
	BYTE ucTemp=0;
	
	int nStart=-1;
	WORD wEnd=0;
	WORD wItem=0;

	for (WORD i=wMsg_Offset;i<wMsg_Len;i++)
	{
		if (pucMsg_Data[i] == IND_SIS_START)
		{
			if (nStart == -1)
			{
				nStart=i;
			}
		}
		if (pucMsg_Data[i] == SEL_SIS_END)	//include para
		{
			if (nStart != 0 && i-nStart>1)
			{
				wEnd=i;	//real end
				strncpy(pLink->szIndSIS[wItem],(PCHAR)pucMsg_Data+nStart,wEnd-nStart+1);
				wItem++;

				nStart=-1;	//clear start flag
			}
		}
	}
	
	pLink->wTotalIndSIS=wItem;
//	DbgPrint("get ind sis = %d,first is %s",wItem,pLink->szIndSIS[0]);
	
	return wMsg_Len;	//Success,no more data
}



//Analysis sis string
//get any information it include.
int SpyDASS2_ProcessSIS(PCHAR pSis,PDASS2MSGLINK pLink,PCALL_OP p)
{
	CHAR strSisCode[MAX_SIS_CODE_LEN];
	CHAR strSisParams[MAX_PARAM_NUM][MAX_PARAM_LEN];

	WORD wSisLen=strlen(pSis);

	int nCodeStart=-1;		//-1 mean not find
	int nCodeIndex=0;

	int nPraramStart=-1;	//-1 mean not find
	int nParamIndex=0;
	int nParamItem=0;
	int i;

	//clear memory
	memset(strSisCode,0,MAX_SIS_CODE_LEN);
	for (i=0;i<MAX_PARAM_NUM;i++)
	{
		memset(strSisParams[i],0,MAX_PARAM_LEN);
	}

	//first: we get the sic and params
	for (i=0;i<wSisLen;i++)
	{
		if (pSis[i] == SEL_SIS_START1 || pSis[i] == SEL_SIS_START2)
		{
			if (nCodeStart == -1 && nPraramStart == -1)
			{
				nCodeStart=i;
			}
			else
			{
				if (pSis[i] == PARAM_SEP)	//we get param sep
				{
					if (nPraramStart != -1)	//mean there have p2...pn
					{
						nParamItem++;
					}

					nCodeStart=-1;	//stop find code
					nPraramStart=i;	//start param
				}
			}
		}
		else
		{
			if (pSis[i]!=0x58)
			{
				if (nCodeStart != -1)	//get sis code
				{
					strSisCode[nCodeIndex]=pSis[i];
					nCodeIndex++;
				}
				
				if (nPraramStart != -1)	//now this is param
				{
					strSisParams[nParamItem][nParamIndex]=pSis[i];
					nParamIndex++;
				}
			}
		}
	}

	//second:we process the sic and its params
	if (strcmp(strSisCode,"86") == 0)	//calling extension number
	{
// 		memcpy((char*)pLink->ucCalling_Num,strSisParams[0],sizeof(strSisParams[0]));		//only process p1
// 		pLink->ucCalling_Num_Len=sizeof(strSisParams[0]);
		
		memcpy(p->ucCalling_Num,strSisParams[0],sizeof(strSisParams[0]));
		p->ucCalling_Num_Len=sizeof(strSisParams[0]);
	}


	return 0;
}

int SpyDass2GetState(int nCic)
{
	PDASS2MSGLINK pLink = NULL;

	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
	PSPYCICINFO pCic = &pS->SpyCICInfo[nSpyCic];
	PCH_INFO pCh;
	PPCM_INFO p0, p1;
	p0 = &PcmInfo[pS->SingleSpyPcmInfo[0].ucLocalPcmNo ];
	p1 = &PcmInfo[pS->SingleSpyPcmInfo[1].ucLocalPcmNo ];

	if ( (p0->wTimeCnt > 80 )  || (p1->wTimeCnt >80) )
	{
		pCh = pCic->pCh[0];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }
		
		if(pCh->bEnOpTA && !pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			StartToneAnalyze(pCh,NULL);	//Start TA
		}
	
        pCh = pCic->pCh[1];

        if (!pCh->bSpyEnableRxDtmfOp)
        {
            ClearRxDtmfBuf(pCh);

            if (!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh, FALSE);

            pCh->bSpyEnableRxDtmfOp = TRUE;
        }

		if (pCh->bEnOpTA && pCh->bEnTAHandler)
		{
			ClearToneAnalyzeResult(pCh);
			CloseToneAnalyze(pCh,NULL);	//Close TA
		}
		return S_CALL_UNAVAILABLE ;
	}
	if (nSpyCic < 15)
	{
		nSpyCic+=1;	//0-14 -> 1->15 
	}
	else
	{
		nSpyCic+=2;	//15-29 -> 17->31
	}

	//pLink=g_pDass2ML[nSpyPcm][nSpyCic];	//only get the link from %2=0 link,因为%2=1的link结果是一样的!

	PCALL_OP p = &pCic->pCallInCh->CallOp;

	switch(p->wCallStep) 
	{
	case CALL_INITIATED:
		return S_SPY_RCVPHONUM;
		break;

	case CALL_RINGING:
		return S_SPY_RINGING;
		break;

	case CALL_TALKING:
		pCh = pCic->pCh[0];
		if(pCh->bSpyEnableRxDtmfOp)
		{
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,TRUE);
			pCh->bSpyEnableRxDtmfOp = FALSE;
		}
		pCh = pCic->pCh[1];
		if(pCh->bSpyEnableRxDtmfOp)
		{
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,TRUE);
			pCh->bSpyEnableRxDtmfOp = FALSE;
		}
		return S_SPY_TALKING;
		break;

	case S_CALL_UNAVAILABLE:
		return S_CALL_UNAVAILABLE;
	default:
		pCh = pCic->pCh[0];
		if(!pCh->bSpyEnableRxDtmfOp)
		{
			ClearRxDtmfBuf(pCh); 
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,FALSE);
			pCh->bSpyEnableRxDtmfOp = TRUE;
		}
		pCh = pCic->pCh[1];
		if(!pCh->bSpyEnableRxDtmfOp)
		{
			ClearRxDtmfBuf(pCh); 
			if(!pCh->ucAlwaysRxDtmf)EnableRxDtmf(pCh,FALSE);
			pCh->bSpyEnableRxDtmfOp = TRUE;
		}
		return S_SPY_STANDBY;
	}
}

//reset one link
int SpyDASS2ResetLink(PDASS2MSGLINK pLink)
{
	BYTE ucMsgType=pLink->ucMsg_Type;	//back up msg type
	memset(pLink,0,sizeof(DASS2MSGLINK));
	pLink->ucMsg_Type=ucMsgType;		//restore
	return 0;
}


int SpyDass2GetCallerId(int nCic,char *pucCId)
{
	PDASS2MSGLINK pLink = NULL;

	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
	PSPYCICINFO pCic = &pS->SpyCICInfo[nSpyCic];

	if (nSpyCic < 15)
	{
		nSpyCic+=1;	//0-14 -> 1->15 
	}
	else
	{
		nSpyCic+=2;	//15-29 -> 17->31
	}

	
	//pLink=g_pDass2ML[nSpyPcm][nSpyCic];
	
	PCALL_OP p = &pCic->pCallInCh->CallOp;
	
	if (p->ucCalling_Num_Len != 0)
	{
// 		memcpy(pucCId, pLink->ucCalling_Num,pLink->ucCalling_Num_Len);
// 		pucCId[pLink->ucCalling_Num_Len] = 0;
// 		return pLink->ucCalling_Num_Len;

		memcpy(pucCId, p->ucCalling_Num, p->ucCalling_Num_Len);
		pucCId[p->ucCalling_Num_Len] = '\0';
		return p->ucCalling_Num_Len;
	}
	

	return 0; //no caller id now.	
}


int SpyDASS2GetCalleeId(int nCic,char *pucCId)
{
	PDASS2MSGLINK pLink = NULL;

	int nSpyCic = pAppSpyCIC[nCic].nSpyCic;
	int nSpyPcm = pAppSpyCIC[nCic].nSpyPcm;
	PSPYPCMINFO pS = &pSpyPCMInfo[nSpyPcm];
	PSPYCICINFO pCic = &pS->SpyCICInfo[nSpyCic];

	if (nSpyCic < 15)
	{
		nSpyCic+=1;	//0-14 -> 1->15 
	}
	else
	{
		nSpyCic+=2;	//15-29 -> 17->31
	}

	//pLink=g_pDass2ML[nSpyPcm][nSpyCic];
	
	PCALL_OP p = &pCic->pCallInCh->CallOp;

	
	if (p->ucCalled_Num_Len != 0)
	{
// 		memcpy(pucCId, pLink->ucCalled_Num,pLink->ucCalled_Num_Len);
// 		pucCId[pLink->ucCalled_Num_Len] = 0;
// 		return pLink->ucCalled_Num_Len;

		memcpy(pucCId, p->ucCalled_Num, p->ucCalled_Num_Len);
		pucCId[p->ucCalled_Num_Len] = '\0';
		return p->ucCalled_Num_Len;
	}
	
	return 0; //no caller id now.	
}

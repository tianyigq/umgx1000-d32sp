//
//Copyright @2004, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：DigitalTelRec.cpp
//摘    要：数字电话录音实现
//

//*******************************************************************************
//修改记录：
//*******************************************************************************

#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#endif

#define _DTRC_CPP

#include "shssm.h"
#include "hwdll.h"
#include "DigitalTelRecFunc.h"

/**********************************************************************************************
 ****************************************共用部分******************************************START
 **********************************************************************************************/
void DTRCBasicProcInit(int nBId)
{
    int   ch;
    PDTRC_OP p;
    PCH_INFO pCh;

    for (ch = 0; ch < Board[nBId].nMaxBoardCh; ch++)
    {
        pCh = &Board[nBId].pCh[ch];
        //+++START+++ added by yxh for DST, 2006.6.15

        if (((pCh->ucDSTRouterFlag&CT) != CT) && ((pCh->ucDSTRouterFlag&S_CT) != S_CT))
        {
            continue;
        }

        //+++ END +++ added by yxh for DST, 2006.6.15
        p = &pCh->DTRCOp;

        //p->bHwEnOpDTRC = HwQueryOpDTRC(nBId, ch); //masked by yxh for DST, 2006.6.15
        memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN); //清空显示信息缓冲

        p->ucCurLCDEndPos = 0;

        memset(p->szDKeyInfo, 0, sizeof(char) * MAX_DKEY_LEN); //清空拨号键缓冲

        p->ucCurDKeyEndPos = 0;

        p->bIncomingCall = FALSE;        //呼入呼出标记默认为呼出

        p->ucCurAudioState = DTRC_AUDIO_CLOSE;     //Audio默认为关闭

        p->ucCurHookState = DTRC_HOOK_HANGUP;     //Hook默认为挂机

        p->ucCurRingState = DTRC_RING_CLOSE;     //Ring默认为关闭

        p->ucCurVoxState = DTRC_VOX_CLOSE;      //VOX默认为关闭

        //  p->bRcvCallerID = FALSE;        //开始接收主叫号码默认否，用于Meridian交换机 //masked by lgj for Meridian bug, 2006.03.13
        p->bAllowAudioOpen = FALSE;        //允许Audio打开默认为否，用于Tadicom交换机

        memset(p->ucCurMsg, 0, sizeof(UCHAR) * MAX_MSGBUF_LEN); //清空消息解码缓冲

        p->ucCurMsgLen = 0;

        //+++START+++ added by yxh for TOSHIBA, 2005.11.01
        p->ucRcvLCDMode = 0;

        //+++ END +++ added by yxh for TOSHIBA, 2005.11.01
        p->dwRingCount = 0; //added by yxh for NEC DTP-32D-IU, 2005.11.08

        p->bRcvLCD = FALSE;  //added by lgj for Meridian bug, 2006.03.13

        //+++START+++ added by yxh for Alcatel4300, 2005.12.27
        p->ucRcvUpCas = 0;

        p->ucPreCas = 0xff;

        //+++ END +++ added by yxh for Alcatel4300, 2005.12.27
        p->ucLampVal = 0xff; //added by lgj for kxt-7630一直振铃 bug, 2006.07.18

        //+++start+++ added by lgj for NorStar,2006.11.06
        p->bAllowRingClose = FALSE;

        p->wRingtime = 0;

        //+++ end +++ added by lgj for NorStar,2006.11.06
        //+++START+++ added by yxh for DST, 2006.6.15
        p->wCallStep = S_CALL_OFFLINE;

        //+++ END +++ added by yxh for DST, 2006.6.15
        //+++start+++ added by lgj for 24DST Release, 2007.01.15
        p->wAudioNum = 0;

        memset(p->szPhoneLcd, 0, sizeof(p->szPhoneLcd));

        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
        //+++start+++ added by lgj for 北京强讯, 2007.06.25
        p->nInitiator = 0;

        p->ucInitiatorNum = 0;

        //+++ end +++ added by lgj for 北京强讯, 2007.06.25
        //+++start+++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
        p->bHoldPrs = FALSE;

        p->bSpeakerLampOn = FALSE;

        //+++ end +++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
        p->PreLcdInfo = '\0';
		p->ucToshibaRingCnt = 0;	//added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
    }
}

//+++START+++ masked by yxh for DST, 2006.6.15
/*
   void DTRCInitCallProc(PCH_INFO pCh, BOOL bFirstTime)
   {
   PCALL_OP p = pCh->pCallOp;

   EnableRxDtmf(pCh, TRUE);
   ClearRxDtmfBuf(pCh);

   CloseToneAnalyze(pCh, NULL);
   ClearToneAnalyzeResult(pCh);
   StartToneAnalyze(pCh, NULL);

   p->wCallStep = S_CALL_OFFLINE;

   return;
   }
   */
//+++ end +++ masked by yxh for DST, 2006.6.15

//void DTRC_OnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem)	//masked by wangfeng for os-545, 2011.12.07
void DTRC_OnSysCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem, BOOL bCasLogDebug)	//added by wangfeng for os-545, 2011.12.07
{
    PCH_INFO pCh;
    PCH_INFO pChSingle = NULL; //added by lgj for 北京强讯, 2007.06.25
    UCHAR ucCmd;
    WORD wLen;
    PUCHAR pucData;
    //UCHAR uc,ucData; //added by lgj for ISDN,2006.11.06 //masked by lgj for 北京强讯, 2007.06.25
    UCHAR uc; //added by lgj for 北京强讯, 2007.06.25
	int nBoardModel;	//added by wangfeng for DST-24B Release, 2009.06.09

    pCh = &pB->pCh[pItem->Head.wPara];
    ucCmd = pItem->Head.ucCommand;
    wLen = pItem->Head.wDataLen;
    //pucData = pItem->Msg.ucN;	//masked by wangfeng for os-545, 2011.12.07
	//+++start+++	added by wangfeng for os-545, 2011.12.07
	if(bCasLogDebug)
	{
		pucData = pItem->Msg.DW1STR1UCN.ucN;
	}
	else
	{
		pucData = pItem->Msg.ucN;
	}
	//+++ end +++	added by wangfeng for os-545, 2011.12.07

    //+++START+++ masked by yxh for DST, 2006.6.15
    /*
    #ifdef SHP_A3_TRACE
    if(wLen > 0 && wLen < 255 && (Cfg.wOutputDTRRawData == 1158 || Cfg.wOutputDTRRawData == 38512))
    {
    char szPrint[1000] = "";
    char szTemp[10] = "";
    switch(ucCmd)
    {
    case SYS_DTRC_CH_STATE:
    strcpy(szTemp, "STATE");
    break;
    case SYS_DTRC_CH_UP_CAS:
    strcpy(szTemp, "UP   ");
    break;
    case SYS_DTRC_CH_DOWN_CAS:
    strcpy(szTemp, "DOWN ");
    break;
    case SYS_DTRC_CH_VOX:
    strcpy(szTemp, "VOX  ");
    break;
    default:
    break;
    }

    wsprintf(szPrint, "DTRC ch[%3d] CmdType[%s] Len[%3u] Data--> ", pCh->nAppCh, szTemp, wLen);
    for(int n=0; n<wLen; n++)
    {
    wsprintf(szTemp, "%2x ", pucData[n]);
    strcat(szPrint, szTemp);
    }
    OutputDebugString(szPrint);
    }
    #endif
    */
    //+++ END +++ masked by yxh for DST, 2006.6.15

    switch (pCh->wPBXType)
    {
    case ALCATEL:
        //AlctelCmdAnalyze(pCh, ucCmd, wLen, pucData); //masked by lgj for Alcatel OXE+4029 new,2006.03.17

        //+++start+++ added by lgj for Alcatel OXE+4029 new,2006.03.17

        switch (pCh->ucPhoneType)
        {
        case 0:
            AlctelCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 1:
            Alctel4029CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++start+++ added by lgj for Alcatel 4400+4059 new,2006.03.21
        case 2:
            Alctel4059CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for Alcatel 4400+4059 new,2006.03.21
            //+++start+++ added by lgj for Alcatel 4400+4049 new,2006.05.11
        case 3:
            Alcatel4049CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for Alcatel 4400+4049 new,2006.05.11
            //+++start+++ added by lgj for Alcatel OXE+4011 new,2006.06.29
        case 4:
            Alcatel4011CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for Alcatel OXE+4011 new,2006.06.29
        default:
            break;
        }

        //+++ end +++ added by lgj for Alcatel OXE+4029 new,2006.03.17
        break;

        //case SIEMENS: //masked by yxh for DST, 2006.7.14
    case SiemensHicomHipath: //added by yxh for DST, 2006.7.14
        //+++start+++ added by lgj for 24DST Release, 2007.01.15
        if (ucCmd == SYS_DTRC_CH_UP_CAS || ucCmd == SYS_DTRC_CH_DOWN_CAS)
        {
            if (wLen <= 3)
            {
                break;
            }

            wLen = wLen - 3;

            pucData++;
        }

        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
        switch (pCh->ucPhoneType)
        {
        case 0:
            SiemensCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 1:
            SiemensACCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 2:
            SiemensACWINCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 3:
            SiemensACWIN5CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case MERIDIAN:

        switch (pCh->ucPhoneType)
        {
        case 0:
        case 9:  //added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
            MeridianCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 1:

            if (pItem->Head.wPara % 2 == 1)
            {
                pCh = &pB->pCh[pItem->Head.wPara - 1];
            }

            Meridian2250CmdAnalyze(pCh, ucCmd, wLen, pucData);

            break;
        case 2:
            Meridian2616CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++start+++ added by lgj for Merdian C11+2216, 2006.11.17
        case 3:
            MeridianC11CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for Merdian C11+2216, 2006.11.17
        default:
            break;
        }

        break;

    case TADICOM:
        //TadicomCmdAnalyze(pCh, ucCmd, wLen, pucData);		//masked by wangfeng for sc-3752, 2009.10.30
		//+++start+++	added by wangfeng for sc-3752, 2009.10.30
		switch(pCh->ucPhoneType) 
		{
		case 1:
			TadicomCmdAnalyze(pCh, ucCmd, wLen, pucData);	
			break;
		default:
			break;
		}
		//+++ end +++	added by wangfeng for sc-3752, 2009.10.30
        break;
    case AVAYA_2:
        //+++start+++ added by lgj for 24DST Release, 2007.01.15

        if (ucCmd == SYS_DTRC_CH_UP_CAS || ucCmd == SYS_DTRC_CH_DOWN_CAS)
        {
            if (wLen <= 2)
            {
                break;
            }

            wLen = wLen - 2;
        }

        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
        AvayaCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

    case PANASONIC:
        //PanasonicCmdAnalyze(pCh, ucCmd, wLen, pucData); //masked by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24

        //+++START+++ added by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24
        switch (pCh->ucPhoneType)
        {
        case 0:
            Panasonic7665CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 1:
            PanasonicCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++start+++ added by lgj for Panasonic KXTDA100+KXT7433 new,2006.06.29
        case 2:
            Panasonic7433CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for Panasonic KXTDA100+KXT7433 new,2006.06.29
        default:
            break;
        }

        //+++ END +++ added by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24
        break;

    case ERICSSON:
        //+++start+++ added by lgj for 24DST Release, 2007.01.15
        if (ucCmd == SYS_DTRC_CH_UP_CAS || ucCmd == SYS_DTRC_CH_DOWN_CAS)
        {
            if (wLen < 3)
            {
                break;
            }
			//+++start+++	masked by wangfeng for sc-3100, 2009.07.15
			/*
            wLen = wLen - 2;

            pucData++;
			*/
			//+++ end +++	masked by wangfeng for sc-3100, 2009.07.15
			//+++start+++	added by wangfeng for sc-3100, 2009.07.15
			if(pucData[0] == 0x80)
			{
				wLen = wLen - 3;
				pucData += 2;
			}
			else
			{
				wLen = wLen - 2;	
				pucData++;
			}
			//+++ end +++	added by wangfeng for sc-3100, 2009.07.15
        }

        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
        switch (pCh->ucPhoneType)
        {
        case 0:
            EricssonCmdAnalyze(pCh, ucCmd, wLen, pucData);  //3201/3211
            break;
        case 1:
            Ericsson4222CmdAnalyze(pCh, ucCmd, wLen, pucData); //4222
            break;
            //+++START+++ added by yxh for Ericsson MD150+4223/4224, 2005.11.23
        case 2:
            EricssonMD150L4223CmdAnalyze(pCh, ucCmd, wLen, pucData); //MD150+4223
            break;
        case 3:
            EricssonMD150L4224CmdAnalyze(pCh, ucCmd, wLen, pucData); //MD150+4224
            break;
            //+++ END +++ added by yxh for Ericsson MD150+4223/4224, 2005.11.23
            //+++start+++ added by lgj for MD110+4224, 2006.09.22
        case 4:
            EricssonMD110P4224CmdAnalyze(pCh, ucCmd, wLen, pucData); //MD110+4224
            break;
            //+++ end +++ added by lgj for MD110+4224, 2006.09.22
            //+++start+++ added by lgj for MxOne, 2008.01.31
        case 5:
            EricssonMxOneCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for MxOne, 2008.01.31
        default:
            break;
        }

        break;

    case NEC:
        //NecCmdAnalyze(pCh, ucCmd, wLen, pucData); //masked by yxh for NEC DTP-32D-IU, 2005.11.08
        //+++START+++ added by yxh for NEC DTP-32D-IU, 2005.11.08

        switch (pCh->ucPhoneType)
        {
        case 0:
        case 1:  //added by lgj for 24DST Release, 2007.01.15
            NecCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++start+++ masked by lgj for 24DST Release, 2007.01.15
            /*
               case 1:
               NecDTP32DIUCmdAnalyze(pCh, ucCmd, wLen, pucData);
               break;
               */
            //+++ end +++ masked by lgj for 24DST Release, 2007.01.15
            //+++start+++ masked by lgj for NEC AspilaEx, 2007.06.26
            /*
            //+++start+++ added by lgj for NEC Aspila EX, 2006.04.29
            case 2:
            NecIP1WW12TXHCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            //+++ end +++ added by lgj for NEC Aspila EX, 2006.04.29
            */
            //+++ end +++ masked by lgj for NEC AspilaEx, 2007.06.26
        default:
            break;
        }

        //+++ END +++ added by yxh for NEC DTP-32D-IU, 2005.11.08
        break;

    case EON:
        EonCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++START+++ added by yxh for HARRIS, 2005.10.18
    case HARRIS:
        //HarrisCmdAnalyze(pCh, ucCmd, wLen, pucData);  //masked by lgj for HARRIS H-2020, 2006.06.29
        //+++start+++ added by lgj for HARRIS H-2020, 2006.06.29
        if (ucCmd == SYS_DTRC_CH_UP_CAS || ucCmd == SYS_DTRC_CH_DOWN_CAS)
        {
            if (wLen < 2)
            {
                break;
            }

            wLen = wLen - 2;

            pucData = pucData + 2;
        }

        switch (pCh->ucPhoneType)
        {
        case 0:
            HarrisCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        case 1:
            HarrisOptic1CmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
        default:
            break;
        }

        //+++ end +++ added by lgj for HARRIS H-2020, 2006.06.29
        break;

        //+++ END +++ added by yxh for HARRIS, 2005.10.18
        //+++START+++ added by yxh for TOSHIBA, 2005.11.01
    case TOSHIBA:
        //ToshibaCmdAnalyze(pCh, ucCmd, wLen, pucData);  //masked by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29
        //+++START+++ added by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29
        switch (pCh->ucPhoneType)
        {
        case 0:
            ToshibaCmdAnalyze(pCh, ucCmd, wLen, pucData);
            break;
            // case 1:
            //  ToshibaCTX670CmdAnalyze(pCh, ucCmd, wLen, pucData);
            //  break;
        default:
            break;
        }

        //+++ END +++ added by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29
        break;

        //+++ END +++ added by yxh for TOSHIBA, 2005.11.01
        //+++START+++ added by lgj for Philips 两线, 2006.03.15
    case PHILIPS_2:
        //PhilipsD325CmdAnalyze(pCh, ucCmd, wLen, pucData);		//masked by wangfeng for DST-24B Release, 2009.06.09
		//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
		nBoardModel = SsmGetBoardModel(pCh->nBId);
		if(nBoardModel == 0x69 || nBoardModel == 0x6e || nBoardModel == 0x8b || nBoardModel == 0x8c)
			pucData += 1;
		PhilipsD325CmdAnalyze(pCh, ucCmd, wLen, pucData);
		//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09

        break;

        //+++END+++ added by lgj for Philips 两线, 2006.03.15
        //+++START+++ added by lgj for Philips 四线, 2006.04.10
    case PHILIPS_4:
        PhilipsD330CmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ END +++ added by lgj for Philips 四线, 2006.04.10
        //+++START+++ by yxh for Alcatel4300, 2005.12.27
    case ALCATEL4300:
        Alcatel4300CmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ END +++ by yxh for Alcatel4300, 2005.12.27
        //+++START+++ added by lgj for HARRIS2B, 2006.05.12
    case HARRIS2B:
        Harris2BCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ END +++ added by lgj for HARRIS2B, 2006.05.12
        //+++start+++ added by lgj for Iswtsu, 2006.06.29
    case IWATSU:
        IwatsuCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ end +++ added by lgj for Iswtsu, 2006.06.29
        //+++start+++ added by lgj for Tecom,2006.06.29
    case TECOM:
        TecomCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ end +++ added by lgj for Tecom,2006.06.29
        //+++start+++ added by lgj for ISDN,2006.11.06
    case ISDN_BRI:
        //+++start+++ masked by lgj for 北京强讯, 2007.06.25
        /*
           for(uc=2; uc<wLen; uc++)
           {
           if(pucData[uc] == 0x8 && pucData[uc+1] == 0x1)
           {
           ucData = pucData[uc+2] & 0x0f;
           if(ucData  == 0x1 && pItem->Head.wPara%2 == 0)
           {
           IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
           }
           else if(ucData  == 0x2 && pItem->Head.wPara%2 == 1)
           {
           IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
           }
           return;
           }
           }
           */
        //+++ end +++ masked by lgj for 北京强讯, 2007.06.25
        //+++start+++ added by lgj for 北京强讯, 2007.06.25
        if (wLen > 1)
        {
            if (pItem->Head.wPara % 2 == 0)
            {
                for (uc = 2; uc < wLen; uc++)
                {
                    if (pucData[uc] == 0x8 && pucData[uc+1] == 0x1)
                    {
                        pChSingle = &pB->pCh[pItem->Head.wPara+1];

                        if (pucData[uc+2] == 1 || pucData[uc+2] == 2)
                        {
                            if (pCh->DTRCOp.nInitiator == 0)
                            {
                                if (ucCmd == SYS_DTRC_CH_UP_CAS)
                                {
                                    switch (pChSingle->DTRCOp.nInitiator)
                                    {
                                    case -1:

                                        if (pChSingle->DTRCOp.ucInitiatorNum == pucData[uc+2])
                                        {
                                            IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                        }

                                        break;

                                    case 0:
                                        pCh->DTRCOp.nInitiator = -1;
                                        pCh->DTRCOp.ucInitiatorNum = pucData[uc+2];
                                        IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
                                        break;
                                    case 1:
                                        break;
                                    default:
                                        break;
                                    }
                                }
                                else if (ucCmd == SYS_DTRC_CH_DOWN_CAS)
                                {
                                    switch (pChSingle->DTRCOp.nInitiator)
                                    {
                                    case -1:
                                        break;
                                    case 0:
                                        pCh->DTRCOp.nInitiator = 1;
                                        pCh->DTRCOp.ucInitiatorNum = pucData[uc+2];
                                        IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
                                        break;
                                    case 1:

                                        if (pChSingle->DTRCOp.ucInitiatorNum == pucData[uc+2])
                                        {
                                            IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                        }

                                        break;

                                    default:
                                        break;
                                    }
                                }
                            }
                            else if (pCh->DTRCOp.nInitiator == -1)
                            {
                                if (ucCmd == SYS_DTRC_CH_UP_CAS)
                                {
                                    if (pCh->DTRCOp.ucInitiatorNum == pucData[uc+2])
                                    {
                                        IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
                                    }
                                    else
                                    {
                                        switch (pChSingle->DTRCOp.nInitiator)
                                        {
                                        case -1:
                                            IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                            break;
                                        case 0:
                                            pChSingle->DTRCOp.nInitiator = -1;
                                            pChSingle->DTRCOp.ucInitiatorNum = pucData[uc+2];
                                            IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                            break;
                                        case 1:
                                            break;
                                        default:
                                            break;
                                        }
                                    }
                                }
                                else if (ucCmd == SYS_DTRC_CH_DOWN_CAS)
                                {
                                    switch (pChSingle->DTRCOp.nInitiator)
                                    {
                                    case -1:
                                        break;
                                    case 0:
                                        pChSingle->DTRCOp.nInitiator = 1;
                                        pChSingle->DTRCOp.ucInitiatorNum = pucData[uc+2];
                                        IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                        break;
                                    case 1:
                                        IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                        break;
                                    default:
                                        break;
                                    }
                                }
                            }
                            else if (pCh->DTRCOp.nInitiator == 1)
                            {
                                if (ucCmd == SYS_DTRC_CH_UP_CAS)
                                {
                                    switch (pChSingle->DTRCOp.nInitiator)
                                    {
                                    case -1:
                                        IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                        break;
                                    case 0:
                                        pChSingle->DTRCOp.nInitiator = -1;
                                        pChSingle->DTRCOp.ucInitiatorNum = pucData[uc+2];
                                        IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                        break;
                                    case 1:
                                        break;
                                    default:
                                        break;
                                    }
                                }
                                else if (ucCmd == SYS_DTRC_CH_DOWN_CAS)
                                {
                                    if (pCh->DTRCOp.ucInitiatorNum == pucData[uc+2])
                                    {
                                        IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
                                    }
                                    else
                                    {
                                        switch (pChSingle->DTRCOp.nInitiator)
                                        {
                                        case -1:
                                            break;
                                        case 0:
                                            pChSingle->DTRCOp.nInitiator = 1;
                                            pChSingle->DTRCOp.ucInitiatorNum = pucData[uc+2];
                                            IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                            break;
                                        case 1:
                                            IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                            break;
                                        default:
                                            break;
                                        }
                                    }
                                }
                            }
                        }
                        else if (pucData[uc+2] == 0x81 || pucData[uc+2] == 0x82)
                        {
                            if (ucCmd == SYS_DTRC_CH_UP_CAS)
                            {
                                if (pCh->DTRCOp.nInitiator == 1 && pCh->DTRCOp.ucInitiatorNum == (pucData[uc+2]&0x0f))
                                {
                                    IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
                                }
                                else if (pChSingle->DTRCOp.nInitiator == 1 && pChSingle->DTRCOp.ucInitiatorNum == (pucData[uc+2]&0x0f))
                                {
                                    IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                }
                            }
                            else if (ucCmd == SYS_DTRC_CH_DOWN_CAS)
                            {
                                if (pCh->DTRCOp.nInitiator == -1 && pCh->DTRCOp.ucInitiatorNum == (pucData[uc+2]&0x0f))
                                {
                                    IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
                                }
                                else if (pChSingle->DTRCOp.nInitiator == -1 && pChSingle->DTRCOp.ucInitiatorNum == (pucData[uc+2]&0x0f))
                                {
                                    IsdnCmdAnalyze(pChSingle, ucCmd, wLen, pucData);
                                }
                            }
                        }
                    }
                }
            }
        }
        else
        {
            IsdnCmdAnalyze(pCh, ucCmd, wLen, pucData);
        }

        //+++ end +++ added by lgj for 北京强讯, 2007.06.25
        break;

        //+++ end +++ added by lgj for ISDN,2006.11.06
        //+++start+++ added by lgj for Samsung,2006.11.06
        //case SAMSUNG:
    case SAMSUNG_DCS_828:
        SamSungCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ end +++ added by lgj for Samsung,2006.11.06
        //+++start+++ added by lgj for NorStar,2006.11.06
    case NORSTAR:
        NorStarCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

        //+++ end +++ added by lgj for NorStar,2006.11.06
	//+++start+++ masked by xudong for sc-6280, 2011.05.25
	/*
        //+++start+++ added by lgj for NEC AspilaEx, 2007.06.26
    case NEC_ASPILAEX:
        NecIP1WW12TXHCmdAnalyze(pCh, ucCmd, wLen, pucData);

        break;

      //+++ end +++ added by lgj for NEC AspilaEx, 2007.06.26
	*/
	//+++ end +++ masked by xudong for sc-6280, 2011.05.25
	case INTERTEL:
		InterTelCmdAnalyze(pCh, ucCmd, wLen, pucData);
		break;
		
    default:
        break;
    }

    return;
}

//+++START+++ masked by yxh for DST, 2006.6.15
/*
   void DTRCToNextStep(PCH_INFO pCh, WORD wNewStep)
   {
   PCALL_OP p = pCh->pCallOp;
   DWORD dw = p->wCallStep;

   dw<<=16;
   p->dwTimeCnt = 0L;
   p->wCallStep = wNewStep;

   dw |= p->wCallStep;
   if (NO_EVENT != nEventWorkMode) {
   EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
   }
   }
   */
//+++ END +++ masked by yxh for DST, 2006.6.15

//+++START+++ added by yxh for DST, 2006.6.15
void DTRCToNextStep(PCH_INFO pCh, WORD wNewStep)
{
    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP p = pCh->pCallOp;
        DWORD dw = p->wCallStep;

        //+++START+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04

        if (p->wCallStep != wNewStep)
        {
            dw <<= 16;
            p->dwTimeCnt = 0L;
            p->wCallStep = wNewStep;

            dw |= p->wCallStep;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
            }
        }

        //+++END+++added by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
        //+++START+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
        /*
        dw<<=16;
        p->dwTimeCnt = 0L;
        p->wCallStep = wNewStep;

        dw |= p->wCallStep;
        if (NO_EVENT != nEventWorkMode) {
         EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
        }
        */
        //+++END+++masked by gaoliang for SC-1050 7号信令卡通道状态没有发生变化,却抛出了事件E_CHG_ChState,2008/07/04
    }
    else
    {
        PDTRC_OP pDTRCOp = &pCh->DTRCOp;
        pDTRCOp->wCallStep = wNewStep;

        //+++start+++ masked by lgj for NEC AspilaEx, 2007.06.26
        /*
           if(wNewStep == S_CALL_STANDBY || wNewStep == S_CALL_OFFLINE)
           {
           PCALL_OP p = pCh->pCallOp;
           DWORD dw = p->wCallStep;

           dw<<=16;
           p->dwTimeCnt = 0L;
           p->wCallStep = wNewStep;

           dw |= p->wCallStep;
           if (NO_EVENT != nEventWorkMode) {
           EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
           }
           }
           */
        //+++ end +++ masked by lgj for NEC AspilaEx, 2007.06.26
    }
}

//+++ END +++ added by yxh for DST, 2006.6.15

//RETURN:
// length of LCD chars
//NOTE:
// Caller of this function must supply enough storage space for parameter 'pc'.
//WORD GetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr) //masked by yxh for DST, 2006.6.15
int DTRCGetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr) //added by yxh for DST, 2006.6.15
{
    UCHAR ucPos;
    PDTRC_OP p = &pCh->DTRCOp;

    for (ucPos = 0; ucPos <= p->ucCurLCDEndPos; ucPos++)
    {
        pszLCDStr[ucPos] = p->szLCDInfo[ucPos];
    }

    return p->ucCurLCDEndPos;
}

//+++START+++ added by yxh for DST, 2006.6.15
char* DTRCGetLCDStrA(PCH_INFO pCh)
{
    PDTRC_OP p = &pCh->DTRCOp;

    return p->szLCDInfo;
}

//+++ END +++ added by yxh for DST, 2006.6.15

//+++START+++ masked by yxh for DST, 2006.6.15
/*
   BOOL SendRawData2A3(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
   {
   PBOARD_INFO pB = &Board[pCh->nBId];
   FIFOMSGITEM Item;

   if(Cfg.wOutputDTRRawData == 38512 && wLen <= MAX_MSGBYTES && wLen > 0)
   {
   Item.Head.wPara = pCh->nBCh;
   Item.Head.ucCommand = ucCmd;
   Item.Head.wDataLen = wLen;
   memcpy(Item.Msg.ucN, pucData, wLen);
   DTRC_OnSysCmd(pB, &Item);
   }
   else
   {
   return FALSE;
   }

   return TRUE;
   }
   */
//+++ END +++ masked by yxh for DST, 2006.6.15

//RETURN:
// length of DKey chars
//NOTE:
// Caller of this function must supply enough storage space for parameter 'pc'.
//WORD GetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr) //masked by yxh for DST, 2006.6.15
int DTRCGetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr) //added by yxh for DST, 2006.6.15
{
    UCHAR ucPos;
    PDTRC_OP p = &pCh->DTRCOp;

    for (ucPos = 0; ucPos <= p->ucCurDKeyEndPos; ucPos++)
    {
        pszDKeyStr[ucPos] = p->szDKeyInfo[ucPos];
    }

    return p->ucCurDKeyEndPos;
}

//+++START+++ masked by yxh for DST, 2006.6.15
/*
//清除主叫号码信息
void DTRCClearCallingID(PCH_INFO pCh)
{
PCALL_OP p = pCh->pCallOp;

p->nRxCallerIdPos = 0;
p->nRxCallerIdLen = 0;
memset(p->szRxCallerIdBuf, 0, sizeof(char) * RxCallerIdBUFSIZE);

return;
}

//清除被叫号码信息
void DTRCClearCalledID(PCH_INFO pCh)
{
PCALL_OP p = pCh->pCallOp;

p->nRxPhoNumPos = 0;
p->nRx1stPhoNumPos = 0;
memset(p->pcRxPhoNumBuf, 0, sizeof(char) * RxPhoNumBUFSIZE);

return;
}

//取出主叫号码
void DTRCGetCallingID(PCH_INFO pCh)
{
UCHAR  ucNewEndPos, uc;
PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
PCALL_OP p = pCh->pCallOp;

DTRCClearCallingID(pCh);

ucNewEndPos = pDTRCOp->ucCurLCDEndPos >= RxCallerIdBUFSIZE ? (RxCallerIdBUFSIZE-1) : pDTRCOp->ucCurLCDEndPos;
for(uc=0; uc<ucNewEndPos; uc++)
{
p->szRxCallerIdBuf[uc] = pDTRCOp->szLCDInfo[uc];
}
p->szRxCallerIdBuf[ucNewEndPos] = '\0';
p->nRxCallerIdLen = ucNewEndPos;

return;
}

//取出被叫号码
void DTRCGetCalledID(PCH_INFO pCh)
{
UCHAR  ucNewEndPos, uc;
PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
PCALL_OP p = pCh->pCallOp;

DTRCClearCalledID(pCh);

if(pDTRCOp->ucCurLCDEndPos == 0) //没有显示信息的电话从拨号键缓冲取得被叫号码
{
ucNewEndPos = pDTRCOp->ucCurDKeyEndPos >= RxPhoNumBUFSIZE ? (RxPhoNumBUFSIZE-1) : pDTRCOp->ucCurDKeyEndPos;
for(uc=0; uc<ucNewEndPos; uc++)
{
p->pcRxPhoNumBuf[uc] = pDTRCOp->szDKeyInfo[uc];
}
}
else        //从显示消息缓冲取出被叫号码
{
ucNewEndPos = pDTRCOp->ucCurLCDEndPos >= RxPhoNumBUFSIZE ? (RxPhoNumBUFSIZE-1) : pDTRCOp->ucCurLCDEndPos;
for(uc=0; uc<ucNewEndPos; uc++)
{
p->pcRxPhoNumBuf[uc] = pDTRCOp->szLCDInfo[uc];
}
}
p->pcRxPhoNumBuf[ucNewEndPos] = '\0';
p->nRxPhoNumPos = ucNewEndPos;
if(NO_EVENT != nEventWorkMode)  //被叫号码缓冲变化
{
 EventFilter(E_CHG_RxPhoNumBuf, pCh->nAppCh, p->nRxPhoNumPos);
}

return;
}
*/
//+++ END +++ masked by yxh for DST, 2006.6.15

//+++START+++ added by yxh for DST, 2006.6.15
//清除主叫号码信息
void DTRCClearCallingID(PCH_INFO pCh)
{
    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP p = pCh->pCallOp;

        p->nRxCallerIdPos = 0;
        p->nRxCallerIdLen = 0;
        memset(p->szRxCallerIdBuf, 0, sizeof(char) * RxCallerIdBUFSIZE);
    }

    return;
}

//清除被叫号码信息
void DTRCClearCalledID(PCH_INFO pCh)
{
    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP p = pCh->pCallOp;

        p->nRxPhoNumPos = 0;
        p->nRx1stPhoNumPos = 0;
        memset(p->pcRxPhoNumBuf, 0, sizeof(char) * RxPhoNumBUFSIZE);
    }

    return;
}

//取出主叫号码
void DTRCGetCallingID(PCH_INFO pCh)
{
    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        UCHAR  ucNewEndPos, uc;
        PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
        PCALL_OP p = pCh->pCallOp;

        DTRCClearCallingID(pCh);

        ucNewEndPos = pDTRCOp->ucCurLCDEndPos >= RxCallerIdBUFSIZE ? (RxCallerIdBUFSIZE - 1) : pDTRCOp->ucCurLCDEndPos;

        for (uc = 0; uc < ucNewEndPos; uc++)
        {
            p->szRxCallerIdBuf[uc] = pDTRCOp->szLCDInfo[uc];
        }

        p->szRxCallerIdBuf[ucNewEndPos] = '\0';

        p->nRxCallerIdLen = ucNewEndPos;
    }

    return;
}

//取出被叫号码
void DTRCGetCalledID(PCH_INFO pCh)
{
    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        UCHAR  ucNewEndPos, uc;
        PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
        PCALL_OP p = pCh->pCallOp;

        DTRCClearCalledID(pCh);

		//if (pDTRCOp->ucCurLCDEndPos == 0) //没有显示信息的电话从拨号键缓冲取得被叫号码	////masked by wangfeng for 香港东芝DKT2020话机, 2009.11.05
		if((pDTRCOp->ucCurLCDEndPos == 0) || (pCh->wPBXType == TOSHIBA))	////added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
        {
            ucNewEndPos = pDTRCOp->ucCurDKeyEndPos >= RxPhoNumBUFSIZE ? (RxPhoNumBUFSIZE - 1) : pDTRCOp->ucCurDKeyEndPos;

            for (uc = 0; uc < ucNewEndPos; uc++)
            {
                p->pcRxPhoNumBuf[uc] = pDTRCOp->szDKeyInfo[uc];
            }
        }
        else        //从显示消息缓冲取出被叫号码
        {
            ucNewEndPos = pDTRCOp->ucCurLCDEndPos >= RxPhoNumBUFSIZE ? (RxPhoNumBUFSIZE - 1) : pDTRCOp->ucCurLCDEndPos;

            for (uc = 0; uc < ucNewEndPos; uc++)
            {
                p->pcRxPhoNumBuf[uc] = pDTRCOp->szLCDInfo[uc];
            }
        }

        p->pcRxPhoNumBuf[ucNewEndPos] = '\0';

        p->nRxPhoNumPos = ucNewEndPos;

        if (NO_EVENT != nEventWorkMode) //被叫号码缓冲变化
        {
            EventFilter(E_CHG_RxPhoNumBuf, pCh->nAppCh, p->nRxPhoNumPos);
        }
    }

    return;
}

void DTRCClearDKeyStr(PCH_INFO pCh)
{
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;

    memset(pDTRCOp->szDKeyInfo, 0, sizeof(char) * MAX_DKEY_LEN); //清空拨号键缓冲
    pDTRCOp->ucCurDKeyEndPos = 0;

    return;
}

//+++ END +++ added by yxh for DST, 2006.6.15

void DTRCCallProc(PCH_INFO pCh, int nEvent, WORD wLen, PUCHAR pucData)
{
    //PCALL_OP p = pCh->pCallOp; //masked by yxh for DST, 2006.6.15
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    DWORD  dw;

    //+++START+++ added by yxh for DST, 2006.6.15
    WORD wCallStep;

    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP pCallOp = pCh->pCallOp;
        wCallStep = pCallOp->wCallStep;
    }
    else
    {
        wCallStep = pDTRCOp->wCallStep;
    }

    //+++ END +++ added by yxh for DST, 2006.6.15

    switch (nEvent)
    {
        //------------------------------------8ms事件处理-----------------------------START
    case E_DTRC_8MS:       //8ms事件
        break;
        //------------------------------------8ms事件处理-------------------------------END

        //------------------------------------线路状态事件处理------------------------START
    case E_DTRC_STATE_NORMAL:     //线路正常
        //switch(p->wCallStep) //masked by yxh for DST, 2006.6.15

        switch (wCallStep) //added by yxh for DST, 2006.6.15
        {
        case S_CALL_OFFLINE:
            //线路从断线状态转移到空闲时应复位
            memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            pDTRCOp->ucCurLCDEndPos = 0;

            memset(pDTRCOp->szDKeyInfo, 0, sizeof(char) * MAX_DKEY_LEN); //清空拨号键缓冲
            pDTRCOp->ucCurDKeyEndPos = 0;

            pDTRCOp->bIncomingCall = FALSE;         //呼入呼出标记默认为呼出

            pDTRCOp->ucCurAudioState = DTRC_AUDIO_CLOSE;     //Audio默认为关闭
            pDTRCOp->ucCurHookState = DTRC_HOOK_HANGUP;      //Hook默认为挂机
            pDTRCOp->ucCurRingState = DTRC_RING_CLOSE;      //Ring默认为关闭
            pDTRCOp->ucCurVoxState = DTRC_VOX_CLOSE;      //VOX默认为关闭

            //   pDTRCOp->bRcvCallerID = FALSE;         //开始接收主叫号码默认否，用于Meridian交换机 //masked by lgj for Meridian bug, 2006.03.13
            pDTRCOp->bAllowAudioOpen = FALSE;        //允许Audio打开默认为否，用于Tadicom交换机

            memset(pDTRCOp->ucCurMsg, 0, sizeof(UCHAR) * MAX_MSGBUF_LEN); //清空消息解码缓冲
            pDTRCOp->ucCurMsgLen = 0;

            //+++START+++ added by yxh for TOSHIBA, 2005.11.01
            pDTRCOp->ucRcvLCDMode = 0;
            //+++ END +++ added by yxh for TOSHIBA, 2005.11.01

            pDTRCOp->dwRingCount = 0; //added by yxh for NEC DTP-32D-IU, 2005.11.08

            pDTRCOp->bRcvLCD = FALSE; //added by lgj for Meridian bug, 2006.03.13
            //+++START+++ added by yxh for Alcatel4300, 2005.12.27
            pDTRCOp->ucRcvUpCas = 0;
            pDTRCOp->ucPreCas = 0xff;
            //+++ END +++ added by yxh for Alcatel4300, 2005.12.27
            pDTRCOp->ucLampVal = 0xff; //added by lgj for kxt-7630一直振铃 bug, 2006.07.18
            //+++start+++ added by lgj for NorStar,2006.11.06
            pDTRCOp->bAllowRingClose = FALSE;
            pDTRCOp->wRingtime = 0;
            //+++ end +++ added by lgj for NorStar,2006.11.06
            //+++start+++ added by lgj for 24DST Release, 2007.01.15
            pDTRCOp->wAudioNum = 0;
            memset(pDTRCOp->szPhoneLcd, 0, sizeof(pDTRCOp->szPhoneLcd));
            //+++ end +++ added by lgj for 24DST Release, 2007.01.15

            //+++start+++ added by lgj for 北京强讯, 2007.06.25
            pDTRCOp->nInitiator = 0;
            pDTRCOp->ucInitiatorNum = 0;
            //+++ end +++ added by lgj for 北京强讯, 2007.06.25
            //+++start+++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
            pDTRCOp->bHoldPrs = FALSE;
            pDTRCOp->bSpeakerLampOn = FALSE;
            //+++ end +++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
            pDTRCOp->PreLcdInfo = '\0';

            DTRCToNextStep(pCh, S_CALL_STANDBY);       //线路正常后通道状态转移到空闲
            break;
        case S_CALL_STANDBY:
            break;
        case S_CALL_RINGING:
            break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }

        break;

    case E_DTRC_STATE_TEL_FAULT:    //电话机故障 //此处故意不使用break
    case E_DTRC_STATE_LINE_FAULT:    //线路故障
        //switch(p->wCallStep) //masked by yxh for DST, 2006.6.15

        switch (wCallStep) //added by yxh for DST, 2006.6.15
        {
        case S_CALL_OFFLINE:
            break;
        case S_CALL_STANDBY:     //此处故意不使用break
        case S_CALL_RINGING:
        case S_DTRC_ACTIVE:
            DTRCToNextStep(pCh, S_CALL_OFFLINE);
            break;
        default:
            break;
        }

        break;

        //------------------------------------线路状态事件处理--------------------------END

        //------------------------------------上行信令处理----------------------------START
    case E_DTRC_UP_PICKUP:      //上行：摘机

        if (pDTRCOp->ucCurHookState != DTRC_HOOK_PICKUP)
        {
            dw = 1;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_RCV_DTR_HOOK, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurHookState = DTRC_HOOK_PICKUP;
        }

        break;

    case E_DTRC_UP_HANGUP:      //上行：挂机

        if (pDTRCOp->ucCurHookState != DTRC_HOOK_HANGUP)
        {
            dw = 0;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_RCV_DTR_HOOK, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurHookState = DTRC_HOOK_HANGUP;
        }

        break;

    case E_DTRC_UP_DIAL:      //上行：拨号

        if (wLen < 1)
        {
            return;
        }

        dw = (DWORD)pucData[0]; //键值，是ANSI码

        if (NO_EVENT != nEventWorkMode) //收到DKey
        {
            EventFilter(E_RCV_DTR_DKEY, pCh->nAppCh, dw);
        }

        if (pDTRCOp->ucCurDKeyEndPos >= (MAX_DKEY_LEN - 1)) //溢出
        {
            return;
        }

        pDTRCOp->szDKeyInfo[pDTRCOp->ucCurDKeyEndPos] = pucData[0];  //键值，是ANSI码

        pDTRCOp->ucCurDKeyEndPos++;
        pDTRCOp->szDKeyInfo[pDTRCOp->ucCurDKeyEndPos] = '\0';
        break;
    case E_DTRC_UP_FUNCTION:     //上行：功能键

        if (wLen < 1)
        {
            return;
        }

        dw = (DWORD)pucData[0]; //键值，是原始值

        if (NO_EVENT != nEventWorkMode) //收到FKey
        {
            EventFilter(E_RCV_DTR_FKEY, pCh->nAppCh, dw);
        }

        break;

    case E_DTRC_UP_UNKNOW:      //上行：未知
        break;
        //------------------------------------上行信令处理------------------------------END

        //------------------------------------下行信令处理----------------------------START
    case E_DTRC_DOWN_LED:      //下行：灯信息

        if (wLen < 2)
        {
            return;
        }

        dw = (DWORD)pucData[0]; //状态

        dw = dw << 16;
        dw = dw | ((DWORD)pucData[1]); //位置

        if (NO_EVENT != nEventWorkMode) //灯状态变化
        {
            EventFilter(E_RCV_DTR_LAMP, pCh->nAppCh, dw);
        }

        break;

    case E_DTRC_DOWN_RING_OPEN:     //下行：振铃开始
        //switch(p->wCallStep) //masked by yxh for DST, 2006.6.15

        switch (wCallStep) //added by yxh for DST, 2006.6.15
        {
        case S_CALL_OFFLINE:
            break;
        case S_CALL_STANDBY:
            DTRCClearCalledID(pCh);
            DTRCClearCallingID(pCh);
            //清空拨号键信息
            //+++start+++ masked by lgj for ISDN,2006.11.06
            /*
               memset(pDTRCOp->szDKeyInfo, 0, MAX_DKEY_LEN);
               pDTRCOp->ucCurDKeyEndPos = 0;
               */
            //+++ end +++ masked by lgj for ISDN,2006.11.06

            //+++start+++ added by lgj for ISDN,2006.11.06

            if (pCh->wPBXType != ISDN_BRI)
            {
                memset(pDTRCOp->szDKeyInfo, 0, MAX_DKEY_LEN);
                pDTRCOp->ucCurDKeyEndPos = 0;
            }

            //+++ end +++ added by lgj for ISDN,2006.11.06

            if (pCh->wPBXType == MERIDIAN && pCh->ucPhoneType == 0)
            {
                //    pDTRCOp->bRcvCallerID = TRUE; //masked by lgj for Meridian bug, 2006.03.13
                pDTRCOp->ucCurLCDEndPos = 0;
                memset(pDTRCOp->szLCDInfo, 0x20, sizeof(char)*MAX_LCD_LEN);
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';
            }

            if (pCh->wPBXType == MERIDIAN && pCh->ucPhoneType == 2)
            {
                pDTRCOp->ucCurLCDEndPos = 0;
                memset(pDTRCOp->szLCDInfo, 0x20, sizeof(char)*MAX_LCD_LEN);
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';
            }

            dw = 1;

            if (NO_EVENT != nEventWorkMode) //振铃
            {
                EventFilter(E_RCV_DTR_RING, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurRingState = DTRC_RING_OPEN;

            pDTRCOp->bIncomingCall = TRUE;

            DTRCToNextStep(pCh, S_CALL_RINGING);
            break;
        case S_CALL_RINGING:
			//+++start+++	added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
			if(pDTRCOp->ucToshibaRingCnt == 1)
				DTRCGetCallingID(pCh);
			//+++ end +++	added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
            break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }

        break;

    case E_DTRC_DOWN_RING_REMOTE_CLOSE:   //下行：远端结束呼叫，振铃结束
        //switch(p->wCallStep) //masked by yxh for DST, 2006.6.15

        switch (wCallStep) //added by yxh for DST, 2006.6.15
        {
        case S_CALL_OFFLINE:
            break;
        case S_CALL_STANDBY:
            break;
        case S_CALL_RINGING:
            DTRCGetCallingID(pCh);

            dw = 0;

            if (NO_EVENT != nEventWorkMode) //振铃
            {
                EventFilter(E_RCV_DTR_RING, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurRingState = DTRC_RING_CLOSE;

            pDTRCOp->bIncomingCall = FALSE;

            dw = 0;  //呼入

            if (NO_EVENT != nEventWorkMode)  //呼叫方向
            {
                EventFilter(E_RCV_DTR_DIRECTION, pCh->nAppCh, dw);
            }

            DTRCToNextStep(pCh, S_CALL_STANDBY);

            break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }

        break;

    case E_DTRC_DOWN_AUDIO_OPEN:    //下行：语音通道打开
        //switch(p->wCallStep) //masked by yxh for DST, 2006.6.15

        switch (wCallStep) //added by yxh for DST, 2006.6.15
        {
        case S_CALL_OFFLINE:
            break;
        case S_CALL_RINGING:
            //DTRCGetCallingID(pCh);//masked by wangfeng for 香港东芝DKT2020话机, 2009.11.05
			//+++start+++	added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
			if(pCh->wPBXType != TOSHIBA)
				DTRCGetCallingID(pCh);
			else if((pCh->wPBXType == TOSHIBA) && (pDTRCOp->ucToshibaRingCnt == 1))
				DTRCGetCallingID(pCh);
			//+++ end +++	added by wangfeng for 香港东芝DKT2020话机, 2009.11.05

            dw = 1;

            if (NO_EVENT != nEventWorkMode)  //语音通道打开
            {
                EventFilter(E_RCV_DTR_AUDIO, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurAudioState = DTRC_AUDIO_OPEN;

            dw = 0;

            if (NO_EVENT != nEventWorkMode)  //振铃关闭
            {
                EventFilter(E_RCV_DTR_RING, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurRingState = DTRC_RING_CLOSE;

            DTRCToNextStep(pCh, S_DTRC_ACTIVE);
            break;
        case S_CALL_STANDBY:
            DTRCClearCalledID(pCh);
            DTRCClearCallingID(pCh);
            //清空拨号键信息
            memset(pDTRCOp->szDKeyInfo, 0, MAX_DKEY_LEN);
            pDTRCOp->ucCurDKeyEndPos = 0;

            if (pCh->wPBXType == MERIDIAN && pCh->ucPhoneType == 2)
            {
                pDTRCOp->ucCurLCDEndPos = 0;
                memset(pDTRCOp->szLCDInfo, 0x20, sizeof(char)*MAX_LCD_LEN);
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';
            }

            dw = 1;

            if (NO_EVENT != nEventWorkMode)  //语音通道打开
            {
                EventFilter(E_RCV_DTR_AUDIO, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurAudioState = DTRC_AUDIO_OPEN;

            DTRCToNextStep(pCh, S_DTRC_ACTIVE);
            break;
        case S_DTRC_ACTIVE:
            break;
        default:
            break;
        }

        break;

    case E_DTRC_DOWN_AUDIO_CLOSE:    //下行：语音通道关闭
        //switch(p->wCallStep) //masked by yxh for DST, 2006.6.15

        switch (wCallStep) //added by yxh for DST, 2006.6.15
        {
        case S_CALL_OFFLINE:
            break;
        case S_CALL_STANDBY:
            break;
        case S_CALL_RINGING:
            break;
        case S_DTRC_ACTIVE:

            if (pCh->wPBXType == TADICOM)
            {
                pDTRCOp->bAllowAudioOpen = FALSE;
            }

            //呼出时取出被叫号码
            if (!pDTRCOp->bIncomingCall)
            {
                DTRCGetCalledID(pCh);
            }
            else
            {
                //由于Siemens电脑话务台的主叫号码是在语音通道打开后送到话务台的，所以应该在语音通道关闭的时候取主叫号码
                //if(pCh->wPBXType == SIEMENS && pCh->ucPhoneType == 2) //masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
                if ((pCh->wPBXType == SiemensHicomHipath && pCh->ucPhoneType == 2) || (pCh->wPBXType == MERIDIAN && pCh->ucPhoneType == 9)) //added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
                {
                    DTRCGetCallingID(pCh);
                }
            }

            dw = 0;

            if (NO_EVENT != nEventWorkMode)  //语音通道关闭
            {
                EventFilter(E_RCV_DTR_AUDIO, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurAudioState = DTRC_AUDIO_CLOSE;

            if (pDTRCOp->bIncomingCall)
            {
                dw = 0;  //呼入
            }
            else
            {
                dw = 1;  //呼出
            }

            if (NO_EVENT != nEventWorkMode)  //呼叫方向
            {
                EventFilter(E_RCV_DTR_DIRECTION, pCh->nAppCh, dw);
            }

            pDTRCOp->bIncomingCall = FALSE;

            if (pCh->wPBXType == MERIDIAN && pCh->ucPhoneType == 0)
            {
                //清空显示信息
                pDTRCOp->ucCurLCDEndPos = 0;
                memset(pDTRCOp->szLCDInfo, 0x20, sizeof(char)*MAX_LCD_LEN);
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';
            }

            DTRCToNextStep(pCh, S_CALL_STANDBY);

            break;
        default:
            break;
        }

        break;

    case E_DTRC_DOWN_UNKNOW:     //下行：未知
        break;
        //------------------------------------下行信令处理------------------------------END

        //------------------------------------VOX消息处理-----------------------------START
    case E_DTRC_VOX_OPEN:      //VOX打开

        if (pDTRCOp->ucCurVoxState != DTRC_VOX_OPEN)
        {
            dw = 1;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_RCV_DTR_VOX, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurVoxState = DTRC_VOX_OPEN;
			DTRCToNextStep(pCh, S_DTRC_ACTIVE);
        }

        break;

    case E_DTRC_VOX_CLOSE:      //VOX关闭

        if (pDTRCOp->ucCurVoxState != DTRC_VOX_CLOSE)
        {
            dw = 0;

            if (NO_EVENT != nEventWorkMode)
            {
                EventFilter(E_RCV_DTR_VOX, pCh->nAppCh, dw);
            }

            pDTRCOp->ucCurVoxState = DTRC_VOX_CLOSE;
			DTRCToNextStep(pCh, S_CALL_STANDBY);
        }

        break;

        //------------------------------------VOX消息处理-------------------------------END
    default:
        break;
    }

    return;
}

/**********************************************************************************************
 ****************************************共用部分********************************************END
 **********************************************************************************************/

/**********************************************************************************************
 ****************************************消息处理部分：alcatel交换机************************START
 **********************************************************************************************/
void AlctelCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];
    WORD  wMsgLen;
    WORD  wRemainLen;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为上行消息的指示码

        switch (ucData)
        {
        case 1:
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            break;
        case 2:
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            break;
        case 3:

            if (wLen < 2)
            {
                return;
            }

            if (pucData[1] <= 0x09)  //0-9
            {
                ucKeyValue = '0' + pucData[1];
            }
            else if (pucData[1] == 0x0a) //*
            {
                ucKeyValue = '*';
            }
            else if (pucData[1] == 0x0b) //#
            {
                ucKeyValue = '#';
            }
            else
            {
                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);

            break;
        case 32:

            if (wLen < 2)
            {
                return;
            }

            ucKeyValue = pucData[1];

            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            break;
        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为下行消息的指示码

        switch (ucData)
        {
        case 33:

            if (wLen < 3)
            {
                return;
            }

            ucLEDData[0] = pucData[1];

            ucLEDData[1] = pucData[2];
            DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
            break;
        case 39:
            AlctelGetLCDInfo(pCh, wLen, pucData);
            break;
        case 41:

            if (wLen < 2)
            {
                return;
            }

            if (pucData[1] == 1 || pucData[1] == 4)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else if (pucData[1] == 0)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else if (pucData[1] == 6)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
            else
            {
                return;
            }

            break;

            //+++START+++ added by yxh for HangZhouBeiHai 4035, 2005.11.29
        case 11:
            wRemainLen = wLen;
            pucData += 1;
            wRemainLen -= 1;

            while (wRemainLen > 0)
            {
                wMsgLen = *pucData;
                pucData++;
                wRemainLen--;

                if (wMsgLen > wRemainLen)
                {
                    break;
                }

                switch (pucData[0])
                {
                case 33:

                    if (wMsgLen < 3)
                    {
                        return;
                    }

                    ucLEDData[0] = pucData[1];

                    ucLEDData[1] = pucData[2];
                    DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
                    break;
                case 39:
                    AlctelGetLCDInfo(pCh, wMsgLen, pucData);
                    break;
                case 41:

                    if (wMsgLen < 2)
                    {
                        return;
                    }

                    if (pucData[1] == 1 || pucData[1] == 4)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wMsgLen, pucData);
                    }
                    else if (pucData[1] == 0)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wMsgLen, pucData);
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wMsgLen, pucData);
                    }
                    else if (pucData[1] == 6)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wMsgLen, pucData);
                    }
                    else
                    {
                        return;
                    }

                    break;

                default:
                    break;
                }

                pucData += wMsgLen;

                wRemainLen -= wMsgLen;
            }

            break;

            //+++ END +++ added by yxh for HangZhouBeiHai 4035, 2005.11.29
        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void AlctelGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucActualLen;
    UCHAR ucPos;
    UCHAR uc;
    DWORD dw;

    if (wLen < 4) //没有显示内容
    {
        return;
    }

    //+++START+++ masked by yxh for HengShengDisplayBug, 2005.10.20
    /*
       p = &pCh->DTRCOp;
       ucActualLen = wLen - 3; //实际要显示的长度
       ucPos = pucData[2];  //起始位置

       ucNewEndPos = ucPos+ucActualLen;
       if(ucNewEndPos >= MAX_LCD_LEN) //溢出
       {
       return;
       }

       if(ucPos > p->ucCurLCDEndPos) //起始位置比当前结束符还后面
       {
       p->szLCDInfo[p->ucCurLCDEndPos] = 0x20; //用空格擦除结束符号
       }

    //复制
    for(uc=0; uc<ucActualLen; uc++)
    {
    p->szLCDInfo[uc+ucPos] = pucData[3 + uc];
    }

    //将结束符移位
    if(ucNewEndPos > p->ucCurLCDEndPos)
    {
    //建立新的结束字符
    for(uc=ucNewEndPos-1; uc>=p->ucCurLCDEndPos; uc--)
    {
    if(p->szLCDInfo[uc] != 0x20)
    {
    p->ucCurLCDEndPos = uc + 1;
    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    break;
    }
    }
    }
    */
    //+++ END +++ masked by yxh for HengShengDisplayBug, 2005.10.20

    //+++START+++ added by yxh for HengShengDisplayBug, 2005.10.20
    p = &pCh->DTRCOp;

    uc = pucData[1] & 0xf;

    if (uc == 0x0 || uc == 0x1)
    {
        ucPos = pucData[2];    //起始位置

        if (uc == 0x0)
        {
            memset(p->szLCDInfo, 0x20, MAX_LCD_LEN);
            p->ucCurLCDEndPos = 0;
        }
    }
    else if (uc == 0x2)
    {
        ucPos = 20 + pucData[2];  //起始位置
    }
    else
    {
        return;
    }

    ucActualLen = wLen - 3; //实际要显示的长度

    if (ucPos + ucActualLen > 40)
    {
        return;
    }

    if (ucPos > p->ucCurLCDEndPos) //起始位置比当前结束符还后面
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = 0x20; //用空格擦除结束符号
    }

    //复制
    for (uc = 0; uc < ucActualLen; uc++)
    {
        p->szLCDInfo[uc+ucPos] = pucData[3 + uc];
    }

    p->ucCurLCDEndPos = 40;

    p->szLCDInfo[p->ucCurLCDEndPos] = 0;
    //+++ END +++ added by yxh for HengShengDisplayBug, 2005.10.20

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：alcatel交换机**************************END
 **********************************************************************************************/

void InterTelCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
	UCHAR  ucData;

	switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化
		
        if (wLen < 1)
        {
            return;
        }
		
        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态
		
        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }
		
        break;

	case SYS_DTRC_CH_UP_CAS:   //上行消息
		break;

	case SYS_DTRC_CH_DOWN_CAS:   //下行消息
		break;

	case SYS_DTRC_CH_VOX:    //VOX消息
		
        if (wLen < 1)
        {
            return;
        }
		
        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }
		
        break;
	
	default:
		break;
	}
	return;
}

//+++START+++ added by yxh for Siemens, 2005.02.02
/**********************************************************************************************
 ****************************************消息处理部分：Siemens交换机***********************START
 **********************************************************************************************/
void SiemensCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为上行消息的指示码

        switch (ucData)
        {
        case 0x41:
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            break;
        case 0x42:
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            break;
        case 0x40:

            if (wLen < 2)
            {
                return;
            }

            if ((pucData[1] >= 0x41 && pucData[1] <= 0x4c)
                    || (pucData[1] >= 0xc1 && pucData[1] <= 0xcc))
            {
                if (((pucData[1]&0x0f) <= 0x09) && ((pucData[1]&0x0f) >= 0x01)) //1-9
                {
                    ucKeyValue = '0' + (pucData[1] & 0x0f);
                }
                else if ((pucData[1]&0x0f) == 0x0a) //0
                {
                    ucKeyValue = '0';
                }
                else if ((pucData[1]&0x0f) == 0x0b) //*
                {
                    ucKeyValue = '*';
                }
                else if ((pucData[1]&0x0f) == 0x0c) //#
                {
                    ucKeyValue = '#';
                }
                else
                {
                    return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] >= 0x12 && pucData[1] <= 0x19)
            {
                ucKeyValue = pucData[1];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
            else
            {
                return;
            }

            break;

        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为下行消息的指示码

        switch (ucData)
        {
        case 0x40:

            if (wLen < 3)
            {
                return;
            }

            ucLEDData[0] = pucData[2];

            ucLEDData[1] = pucData[1];
            DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
            break;
        case 0x43:
        case 0x45:
            SiemensGetLCDInfo(pCh, wLen, pucData);
            break;
        case 0x54:

            if (wLen < 2)
            {
                return;
            }

            if (pucData[1] == 0x0 || pucData[1] == 0x10)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }

            break;

        case 0x55:
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            break;
        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void SiemensGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucPos;
    UCHAR ucCnt;
    UCHAR uc;
    UCHAR ucActualLen;
    UCHAR ucNewEndPos;
    DWORD dw;
    p = &pCh->DTRCOp;

    if (wLen < 4)
    {
        return;
    }

    if (pucData[1] != 0x00)  //只处理第一行的消息
    {
        return;
    }

    if (pucData[0] == 0x45)  //清空消息
    {
        ucPos = pucData[2];
        ucCnt = pucData[3];

        if ((ucPos + ucCnt) > MAX_LCD_LEN)
        {
            return;
        }

        p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;  //清除结束符

        for (uc = 0; uc < ucCnt; uc++)
        {
            p->szLCDInfo[ucPos + uc] = 0x20;
        }
    }
    else if (pucData[0] == 0x43) //显示消息
    {
        ucPos = pucData[2];
        ucActualLen = wLen - 4; //实际要显示的长度
        ucCnt = pucData[3];
        ucNewEndPos = ucPos + ucActualLen;

        if (ucNewEndPos >= MAX_LCD_LEN) //溢出
        {
            return;
        }

        if (ucCnt >= MAX_LCD_LEN) //溢出
        {
            return;
        }

        p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;  //清除结束符

        for (uc = 0; uc < ucCnt; uc++) //根据pucData[3]进行清除
        {
            p->szLCDInfo[uc] = 0x20;
        }

        //复制
        for (uc = 0; uc < ucActualLen; uc++)
        {
            p->szLCDInfo[uc+ucPos] = pucData[4 + uc];
        }
    }
    else
    {
        return;
    }

    //建立新的结束字符
    for (uc = 23; uc >= 0; uc--)
    {
        if (p->szLCDInfo[uc] != 0x20)
        {
            p->ucCurLCDEndPos = uc + 1;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
            break;
        }
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Siemens交换机*************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Siemens, 2005.02.02

//+++START+++ added by yxh for Meridian, 2005.02.02
/**********************************************************************************************
 ****************************************消息处理部分：Meridian交换机***********************START
 **********************************************************************************************/
void MeridianCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    // UCHAR  ucLEDData[2];  //masked by lgj for Meridian bug,2006.03.10
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    //PCALL_OP p = pCh->pCallOp; //added by lgj for Meridian bug,2006.03.10 //masked by yxh for DST, 2006.6.15

    //+++START+++ added by yxh for DST, 2006.6.15
    WORD wCallStep;

    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP pCallOp = pCh->pCallOp;
        wCallStep = pCallOp->wCallStep;
    }
    else
    {
        wCallStep = pDTRCOp->wCallStep;
    }

    //+++ END +++ added by yxh for DST, 2006.6.15

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为上行消息的指示码

        switch (ucData)
        {
        case 0x11:

            if (wLen < 2)
            {
                return;
            }

            if ((pucData[1] >= 0xd0) && (pucData[1] <= 0xd9)) //0-9
            {
                ucKeyValue = '0' + (pucData[1] & 0x0f);
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xda) //*
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xdb) //#
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (((pucData[1] >> 4) == 0x0f) || ((pucData[1] >> 4) == 0x0c))
            {
                ucKeyValue = pucData[1];
                //+++start+++ added by lgj for Meridian bug,2006.03.10
                //if(ucKeyValue == 0xf2 && p->wCallStep == S_DTRC_ACTIVE) //masked by yxh for DST, 2006.6.15

                if (ucKeyValue == 0xf2 && wCallStep == S_DTRC_ACTIVE) //added by yxh for DST, 2006.6.15
                {
                    pDTRCOp->bAllowAudioOpen = TRUE;
                }

                //+++ end +++ added by lgj for Meridian bug,2006.03.10
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
            else if ((pucData[1] == 0xe8) //手柄摘机
                     || (pucData[1] == 0x33)  //免提摘机
                     || (pucData[1] == 0x01)  //免提摘机
                     || (pucData[1] == 0x00)) //免提摘机
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if ((pucData[1] == 0x3f) //手柄挂机
                     || (pucData[1] == 0x35)) //免提挂机
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else
            {
                return;
            }

            break;

        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        //+++start+++ added by lgj for Meridian bug,2006.03.10
        if (pucData[0] == 0x14)
        {
            if (pucData[1] >= 0xc0)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
        }
        else if (pucData[0] == 0x40 && pucData[1] == 0x14 && pucData[2] == 0x0)
        {
            if (!(pDTRCOp->bAllowAudioOpen))
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }

            //if(p->wCallStep != S_CALL_RINGING) //masked by yxh for DST, 2006.6.15
            if (wCallStep != S_CALL_RINGING) //added by yxh for DST, 2006.6.15
            {
                memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                pDTRCOp->ucCurLCDEndPos = 0;
            }

            pDTRCOp->bRcvLCD = FALSE;

            pDTRCOp->bAllowAudioOpen = FALSE;
        }
        else if (pucData[0] == 0x10)
        {
            if (pucData[1] >= 0x50 && pucData[1] <= 0x5f && pucData[1] != 0x57)  //2216可以配置成16个通道、3905可以配置成5个通道
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }

            //else if(pucData[1] >= 0x0 && pucData[1] <= 0xf && pucData[1] !=0x7) //masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
            else if (pucData[1] >= 0x0 && pucData[1] <= 0xf && pucData[1] != 0x7 && wCallStep == S_CALL_RINGING) //added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                pDTRCOp->ucCurLCDEndPos = 0;
            }
        }

        //+++start+++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        else if ((wLen == 8 && pucData[0] == 0x42 && pucData[2] == 0x3) || (wLen > 5 && pucData[0] == 0x43))
        {
            MeridianACDGetLCDInfo(pCh, wLen, pucData);
        }

        //+++ end +++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        //else  //masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        else if (wLen > 2) //added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        {
            MeridianGetLCDInfo(pCh, wLen, pucData);
        }

        //+++end+++ added by lgj for Meridian bug,2006.03.10

        //+++start+++ masked by lgj for Meridian bug,2006.03.10
        /*
           ucData = pucData[0]; //ucData为下行消息的指示码
           switch(ucData)
           {
           case 0x10:
           if(wLen < 2)
           {
           return;
           }
           ucLEDData[0] = (pucData[1] >> 4);
           ucLEDData[1] = pucData[1] & 0x0f;
           DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
           break;
           case 0x40:
           case 0x42:
           if(wLen < 3)
           {
           return;
           }
           if(pucData[1] == 0x14)
           {
           if(pucData[2] == 0x0)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
           }
           else
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
           }
           }
           else if(pucData[1] == 0x13)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
           }
           MeridianGetLCDInfo(pCh, wLen, pucData);
           break;
           case 0x18:    //用于关闭来电号码接收
           pDTRCOp->bRcvCallerID = FALSE;
           break;
           default:
           return;
           break;
           }
           */
        //+++end+++ masked by lgj for Meridian bug,2006.03.10
        break;

    case SYS_DTRC_CH_VOX:    //VOX消息
        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void MeridianGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR uc, ucHalfByte[2];
    DWORD dw;
    UCHAR uc1, ucLcdStart; //added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
    //+++start+++ masked by lgj for Meridian bug, 2006.03.13
    /*
       BOOL  bRcvCaller = FALSE;
       BOOL  bRcvCalled = FALSE;
       */
    //+++ end +++ masked by lgj for Meridian bug, 2006.03.13

    p = &pCh->DTRCOp;

    if (((pucData[0] == 0x40) && (wLen < 3))
            || ((pucData[0] == 0x42) && (wLen < 4))) //没有显示内容
    {
        return;
    }

    //+++start+++ added by lgj for Meridian bug, 2006.03.13
    if (pucData[0] == 0x40)
    {
        if ((pucData[1] == 0x06) && (p->bRcvLCD))
        {
            p->bRcvLCD = FALSE;
            ucLcdStart = 2;
            //+++start+++ masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
            /*
               ucHalfByte[0] = pucData[2] & 0x0f; //低4bit在前
               ucHalfByte[1] = pucData[2]>>4;  //高4bit在后
               */
            //+++ end +++ masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        }
        else if (pucData[1] == 0x11 && (p->ucCurAudioState == DTRC_AUDIO_OPEN) && !(p->bIncomingCall))
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = pucData[2];
            p->ucCurLCDEndPos++;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
            return;
        }
        else
        {
            return;
        }

    }
    else if ((pucData[0] == 0x42) && (pucData[1] == 0x02) && (pucData[2] == 0x05))
    {
        p->bRcvLCD = TRUE;
        ucLcdStart = 3;
        //+++start+++ masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        /*
           ucHalfByte[0] = pucData[3] & 0x0f;
           ucHalfByte[1] = pucData[3]>>4;
           */
        //+++ end +++ masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
    }
    else
    {
        return;
    }

    //复制LCD消息
    //for(uc=0; uc<2; uc++) //masked by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
    for (uc = 0; uc < (wLen - 2); uc++) //added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
    {
        //+++start+++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
        ucHalfByte[0] = pucData[uc+ucLcdStart] & 0x0f;
        ucHalfByte[1] = pucData[uc+ucLcdStart] >> 4;

        for (uc1 = 0; uc1 < 2; uc1++)
        {
            //+++ end +++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
            if ((ucHalfByte[uc1] > 0x00) && (ucHalfByte[uc1] < 0x0a))
            {
                if (p->ucCurLCDEndPos < MAX_LCD_LEN)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0' + ucHalfByte[uc1];
                    p->ucCurLCDEndPos++;
                }
            }
            else if (ucHalfByte[uc1] == 0x0a)
            {
                if (p->ucCurLCDEndPos < MAX_LCD_LEN)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0';
                    p->ucCurLCDEndPos++;
                }
            }

            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
    }

    //++ end +++ added by lgj for Meridian bug, 2006.03.13

    //+++start+++ masked by lgj for Meridian bug, 2006.03.13
    /*
       if((p->bRcvCallerID==TRUE) && (pucData[0]==0x40) && (pucData[1] == 0x06))
       {
       bRcvCaller = TRUE;
       ucHalfByte[0] = pucData[2] & 0x0f; //低4bit在前
       ucHalfByte[1] = pucData[2]>>4;  //高4bit在后
       }
       else if((p->bRcvCallerID==TRUE) && (pucData[0]==0x42) && (pucData[1]==0x02) && (pucData[2]==0x05))
       {
       bRcvCaller = TRUE;
       ucHalfByte[0] = pucData[3] & 0x0f;
       ucHalfByte[1] = pucData[3]>>4;
       }
       else if((pucData[0]==0x40) && (pucData[1]==0x11))
       {
       bRcvCalled = TRUE;
       }

       if(bRcvCaller == TRUE)
       {
       for(uc=0; uc<2; uc++)
       {
       if((ucHalfByte[uc] > 0x00) && (ucHalfByte[uc] < 0x0a))
       {
       if(p->ucCurLCDEndPos < MAX_LCD_LEN)
       {
       p->szLCDInfo[p->ucCurLCDEndPos] = '0' + ucHalfByte[uc];
       p->ucCurLCDEndPos++;
       }
       }
       else if(ucHalfByte[uc] == 0x0a)
       {
       if(p->ucCurLCDEndPos < MAX_LCD_LEN)
       {
       p->szLCDInfo[p->ucCurLCDEndPos] = '0';
       p->ucCurLCDEndPos++;
       }
       }
       p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
       }
       }
       else if(bRcvCalled == TRUE)
       {
       p->szLCDInfo[p->ucCurLCDEndPos] = pucData[2];
       p->ucCurLCDEndPos++;
       p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
       }
       else
       {
       return;
       }
       */
    //+++end+++ masked by lgj for Meridian bug, 2006.03.13

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Meridian交换机*************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Meridian, 2005.02.02

//+++START+++ added by yxh for TADICOM, 2005.03.28
/**********************************************************************************************
 ****************************************消息处理部分：Tadicom交换机************************START
 **********************************************************************************************/
void TadicomCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
    PCALL_OP pCallOp = pCh->pCallOp;
    UCHAR  ucData;
    WORD  wRemainLen;
    WORD  wMsgLen;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];
	BOOL	bDKey;		//added by wangfeng for sc-2849, 2009.06.04

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen <= 4)    //没有消息内容
        {
            return;
        }

		//+++start+++	added by wangfeng for sc-2849, 2009.06.04
		if(pucData[0] == 0xc1)
		{
			bDKey = TRUE;
		}
		else
		{
			bDKey = FALSE;
		}
		//+++ end +++	added by wangfeng for sc-2849, 2009.06.04

        wRemainLen = wLen;

        pucData += 4;
        wRemainLen -= 4;

        while (wRemainLen > 0)
        {
            wMsgLen = *pucData;
            pucData++;
            wRemainLen--;

            if (wMsgLen > wRemainLen)
            {
                break;
            }

            switch (pucData[0])
            {
            case 0x06:
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wMsgLen, pucData); //0x06或者0x00,只取0x06
                pDTRCOp->bAllowAudioOpen = TRUE;
                break;
            case 0x07:
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wMsgLen, pucData); //0x07或者0x01,只取0x07
                break;
            case 0x05:   //数字键和功能键的消息类型都为0x05

                if (wMsgLen < 2)
                {
                    break;
                }

				//+++start+++	masked by wangfeng for sc-2849, 2009.06.04
				/*
                switch (pucData[1])
                {
                case 0x20: ucKeyValue = '0'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'0'
                case 0x2b: ucKeyValue = '1'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'1'
                case 0x23: ucKeyValue = '2'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'2'
                case 0x1b: ucKeyValue = '3'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'3'
                case 0x2a: ucKeyValue = '4'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'4'
                case 0x22: ucKeyValue = '5'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'5'
                case 0x1a: ucKeyValue = '6'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'6'
                case 0x29: ucKeyValue = '7'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'7'
                case 0x21: ucKeyValue = '8'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'8'
                case 0x19: ucKeyValue = '9'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'9'
                case 0x28: ucKeyValue = '*'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'*'
                case 0x18: ucKeyValue = '#'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'#'
                default: ucKeyValue = pucData[1]; DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue); break; //功能键
                }
				*/
				//+++ end +++	masked by wangfeng for sc-2849, 2009.06.04

				//+++start+++	added by wangfeng for sc-2849, 2009.06.04
				if(bDKey)
				{
					switch (pucData[1])
					{
					case 0x20: ucKeyValue = '0'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'0'
					case 0x2b: ucKeyValue = '1'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'1'
					case 0x23: ucKeyValue = '2'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'2'
					case 0x1b: ucKeyValue = '3'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'3'
					case 0x2a: ucKeyValue = '4'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'4'
					case 0x22: ucKeyValue = '5'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'5'
					case 0x1a: ucKeyValue = '6'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'6'
					case 0x29: ucKeyValue = '7'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'7'
					case 0x21: ucKeyValue = '8'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'8'
					case 0x19: ucKeyValue = '9'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'9'
					case 0x28: ucKeyValue = '*'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'*'
					case 0x18: ucKeyValue = '#'; DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue); break; //'#'
					default:	break;
					}
				}
				else
				{
					ucKeyValue = pucData[1];
					DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
					break;
				}
				//+++ end +++	added by wangfeng for sc-2849, 2009.06.04

                pDTRCOp->bAllowAudioOpen = TRUE;

                break;
            default:
                break;
            }

            pucData += wMsgLen;

            wRemainLen -= wMsgLen;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen <= 4)    //没有消息内容
        {
            return;
        }

		//sc-3579
		if(pucData[0] == 0xc1)
			bDKey = TRUE;
		else
			bDKey = FALSE;
		//sc-3579

        wRemainLen = wLen;

        pucData += 4;
        wRemainLen -= 4;

        while (wRemainLen > 0)
        {
            wMsgLen = *pucData;
            pucData++;
            wRemainLen--;

            if (wMsgLen > wRemainLen)
            {
                break;
            }

            switch (pucData[0])
            {
            case 0x2c:
            case 0x15:

                if (wMsgLen < 3)
                {
                    break;
                }

                ucLEDData[0] = pucData[2];

                ucLEDData[1] = pucData[1];
                DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
                //+++start+++ added by lgj for 话机自动应答时没有打开语音通道 bug, 2006.06.29

                if (pucData[1] == 0x2e && pucData[2] == 0x3)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wMsgLen, pucData);
                }

                //+++ end +++ added by lgj for 话机自动应答时没有打开语音通道 bug, 2006.06.29
                break;

            case 0x40:
                TadicomGetLCDInfo(pCh, wMsgLen, pucData);

                break;

				//+++start+++	masked by wangfeng for sc-2849, 2009.06.08
				/*
            case 0x60:
                if (wMsgLen < 4)
                {
                    break;
                }

                if (pucData[3] == 0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wMsgLen, pucData);
                }
                else
                {
                    if (pDTRCOp->bAllowAudioOpen)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wMsgLen, pucData);
                    }
                }

                break;
				*/
				//+++ end +++	masked by wangfeng for sc-2849, 2009.06.08

				//+++start+++	added by wangfeng for sc-2849, 2009.06.08
			case 0x24:
				if(wMsgLen < 2)
				{
					break;
				}
				if(pucData[1] == 0)
				{
					DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wMsgLen, pucData);
				}
				else
				{
					if(pDTRCOp->bAllowAudioOpen)
					{
						DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wMsgLen, pucData);
					}
				}
				break;
				//+++ end +++	added by wangfeng for sc-2849, 2009.06.08

            case 0x45:
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wMsgLen, pucData);
                break;
            case 0x43:
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wMsgLen, pucData);
                break;
            default:
                break;
            }

			//for sc-3579 北京办塔迪兰触摸屏拨号
			if((pucData[2] == 0x5) && bDKey)
			{
				if(wMsgLen < 5)
				{
					break;
				}
				ucKeyValue = pucData[4];
				DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
				break;
			}
			//for sc-3579 北京办塔迪兰触摸屏拨号

            pucData += wMsgLen;

            wRemainLen -= wMsgLen;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void TadicomGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucActualLen;
    UCHAR ucPos;
    UCHAR uc;
    UCHAR ucNewEndPos;
    DWORD dw;

    if (wLen < 4) //没有显示内容
    {
        return;
    }

    if (pucData[0] != 0x40
            || (pucData[1] != 0x03 && pucData[1] != 0x01)
            || (pucData[2] != 0x00))
    {
        return;
    }

    p = &pCh->DTRCOp;

    ucActualLen = wLen - 3; //实际要显示的长度
    ucPos = 0;  //起始位置

    ucNewEndPos = ucPos + ucActualLen;

    if (ucNewEndPos >= MAX_LCD_LEN) //溢出
    {
        return;
    }

    if (ucPos > p->ucCurLCDEndPos) //起始位置比当前结束符还后面
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = 0x20; //用空格擦除结束符号
    }

    //复制
    for (uc = 0; uc < ucActualLen; uc++)
    {
        p->szLCDInfo[uc+ucPos] = pucData[3 + uc];
    }

    //将结束符移位
    p->ucCurLCDEndPos = ucNewEndPos;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Tadicom交换机**************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for TADICOM, 2005.03.28

//+++START+++ added by yxh for AVAYA, 2005.04.14
/**********************************************************************************************
 ****************************************消息处理部分：Avaya交换机************************START
 **********************************************************************************************/
void AvayaCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
    PCALL_OP pCallOp = pCh->pCallOp;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];
    UCHAR  ucLamp;  //added by lgj for AVAYA Definity G3r交换机, 2006.03.14

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 4)    //没有消息内容
        {
            return;
        }

        //摘机
        if ((pucData[2] == 0x80) && (pucData[3] == 0x02))       //手柄摘机或者免提键摘机
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }

        //挂机
        else if ((pucData[2] == 0x80) && (pucData[3] == 0x01))
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        }

        //拨号键
        else if ((pucData[2] == 0x80) && (pucData[3] == 0x22)) //pucData[3]==0x22或者pucData[3]==0x23,任选其一即可
        {
            if (wLen >= 5)
            {
                switch (pucData[4])
                {
                case 0x14: ucKeyValue = '0'; break;
                case 0x02: ucKeyValue = '1'; break;
                case 0x04: ucKeyValue = '2'; break;
                case 0x06: ucKeyValue = '3'; break;
                case 0x08: ucKeyValue = '4'; break;
                case 0x0a: ucKeyValue = '5'; break;
                case 0x0c: ucKeyValue = '6'; break;
                case 0x0e: ucKeyValue = '7'; break;
                case 0x10: ucKeyValue = '8'; break;
                case 0x12: ucKeyValue = '9'; break;
                case 0x16: ucKeyValue = '*'; break;
                case 0x18: ucKeyValue = '#'; break;
                default: return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }

            if (!pDTRCOp->bIncomingCall)
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
        }

        //功能键:功能键有3种,pucData[2]可用于区分
        else if (((pucData[2] == 0x80) && (pucData[3] == 0x20))
                 || ((pucData[2] == 0x82) && (pucData[3] == 0x20))
                 || ((pucData[2] == 0x83) && (pucData[3] == 0x20)))
        {
            if (wLen < 5)
            {
                return;
            }

            //+++start+++ masked by lgj for AVAYA Definity G3r交换机, 2006.03.14
            /*
               if(pucData[2] == 0x80)
               {
               if((pucData[4] == 0x0e) || (pucData[4] == 0x10) || (pucData[4] == 0x12))
               {
            //通道切换键e\10\12摘机
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            }
            */
            //+++end+++    masked by lgj for AVAYA Definity G3r交换机, 2006.03.14
            ucKeyValue = pucData[4];

            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 4)    //没有消息内容
        {
            return;
        }

        //挂机
        if ((pucData[2] == 0x80) && (pucData[3] == 0x0e))
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            break;
        }

        if (wLen < 5)    //没有消息内容
        {
            return;
        }

        //振铃消息
        //?? ?? 80 03 0b 振铃开
        //?? ?? 80 03 00 振铃关
        if ((pucData[2] == 0x80) && (pucData[3] == 0x03) && (pucData[4] > 0x00))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            break;
        }

        //if((pucData[2] == 0x80) && (pucData[3] == 0x03) && (pucData[4] == 0x00)) //masked by lgj for AVAYA 8700交换机2402话机在ACD工作模式下取不到主叫号码, 2006.11.06
        if ((pucData[2] == 0x80) && (pucData[3] == 0x03) && (pucData[4] == 0x00) && (pCh->ucPhoneType != 1)) //added by lgj for AVAYA 8700交换机2402话机在ACD工作模式下取不到主叫号码, 2006.11.06
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            break;
        }

        //灯消息
        //pucData[3]是状态2f(常亮)20(灭)28(闪烁)
        //if((pucData[2] == 0x80) && ((pucData[3] == 0x20) || (pucData[3] == 0x28) || (pucData[3] == 0x2f)) //masked by lgj for AVAYA Definity G3r交换机, 2006.03.14

        //+++start+++ added by lgj for AVAYA Definity G3r交换机, 2006.03.14
        if ((pucData[2] == 0x80) && ((pucData[3] == 0x20) || (pucData[3] == 0x28) || (pucData[3] == 0x2f)
                                     || (pucData[3] == 0x2d) || (pucData[3] == 0x22)))
            //+++ end +++ added by lgj for AVAYA Definity G3r交换机, 2006.03.14
        {

            //+++start+++ masked by lgj for AVAYA Definity G3r交换机, 2006.03.14
            /*
               ucLEDData[0] = pucData[3];
               ucLEDData[1] = pucData[4];
               DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
               */
            //+++ end +++ masked by lgj for AVAYA Definity G3r交换机, 2006.03.14

            //+++start+++ added by lgj for AVAYA Definity G3r交换机, 2006.03.14
            for (ucLamp = 0; ucLamp < wLen - 2;)
            {
                ucLEDData[0] = pucData[3+ucLamp];
                ucLEDData[1] = pucData[4+ucLamp];
                DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
                ucLamp = ucLamp + 3;
            }

            //+++ end +++ added by lgj for AVAYA Definity G3r交换机, 2006.03.14

            //+++START+++ added by yxh for 051215-bug-巴西客户-数字电话录音卡用于Awaya Definity交换机6408话机（DAC应用）录音时呼入检测不到, 2005.12.30
            if (pCh->ucPhoneType == 1) //6408话机DAC应用(来话时话机会自动摘机的应用方式)
            {
                if (pucData[4] == 0xf)
                {
                    if (pucData[3] == 0x28)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    }
                    else if (pucData[3] == 0x2f)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    }
                    else if (pucData[3] == 0x20)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    }
                }
            }

            //+++ END +++ added by yxh for 051215-bug-巴西客户-数字电话录音卡用于Awaya Definity交换机6408话机（DAC应用）录音时呼入检测不到, 2005.12.30
            break;
        }

        //显示消息
        if (((pucData[2] == 0x83) && (pucData[3] == 0x04)) //显示清空消息
                || (pucData[2] == 0xe3))      //显示消息体
        {
            AvayaGetLCDInfo(pCh, wLen, pucData);
            break;
        }

        //if((pucData[2] == 0x80) && (pucData[3] == 0x1a) && (pucData[4] == 0x45))  //masked by lgj for 南非 callmaster bug, 2006.04.29
        //if((pucData[2] == 0x80) && (pucData[3] == 0x1a) && (pucData[4] == 0x45 || pucData[4] == 0x44)) //added by lgj for 南非 callmaster bug, 2006.04.29 //masked by lgj for AVAYA 8700交换机2402话机在ACD工作模式下取不到主叫号码, 2006.11.06
        if ((pucData[2] == 0x80) && (pucData[3] == 0x1a) && (pucData[4] == 0x45 || (pCh->ucPhoneType != 1 && pucData[4] == 0x44))) //added by lgj for AVAYA 8700交换机2402话机在ACD工作模式下取不到主叫号码, 2006.11.06
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            break;
        }

        if ((pucData[2] == 0x80) && (pucData[3] == 0x1a) && (pucData[4] == 0x46))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            break;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void AvayaGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucActualLen;
    UCHAR ucPos;
    UCHAR uc, uc1, ucFirstBytePos;
    UCHAR ucNewEndPos;
    DWORD dw;

    p = &pCh->DTRCOp;

    //+++start+++ masked by lgj for AVAYA Definity G3r交换机, 2006.03.14
    /*
       if(pucData[2] == 0x83)
       {
    //清空消息
    p->ucCurLCDEndPos = 0;
    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }
    else
    {
    */
    //+++end+++ masked by lgj for AVAYA Definity G3r交换机, 2006.03.14

    if (wLen < 3)
    {
        return;
    }

    if (pucData[3] == 0x1b)
    {
        if (wLen < 9)
        {
            return;
        }

        if (pucData[7] == 0x0)
        {
            if (wLen > 13)
            {
                //清空消息
                p->ucCurLCDEndPos = 0;
                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                ucActualLen = wLen - 13;  //实际要显示的长度
                ucPos = p->ucCurLCDEndPos;  //起始位置
                ucFirstBytePos = 13;
            }
            else
            {
                return;
            }
        }
        else
        {
            ucActualLen = wLen - 9;   //实际要显示的长度
            ucFirstBytePos = 9;
            //+++start+++ added by lgj for AVAYA Definity G3r交换机, 2006.03.14
            p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
            p->ucCurLCDEndPos++;
            //+++ end +++ added by lgj for AVAYA Definity G3r交换机, 2006.03.14
            ucPos = p->ucCurLCDEndPos;  //起始位置
        }
    }
    else
    {
        //实际显示消息,一共有4个显示消息，共有3*13+1*9=48个字节，刚好填满电话LCD的2行
        ucActualLen = wLen - 3;   //实际要显示的长度
        ucPos = p->ucCurLCDEndPos;  //起始位置
        ucFirstBytePos = 3;
    }

    ucNewEndPos = ucPos + ucActualLen;

    if (ucNewEndPos >= MAX_LCD_LEN) //溢出
    {
        return;
    }

    if (ucPos > p->ucCurLCDEndPos) //起始位置比当前结束符还后面
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = 0x20; //用空格擦除结束符号
    }

    //复制
    for (uc = 0; uc < ucActualLen; uc++)
    {
        uc1 = pucData[ucFirstBytePos + uc];

        if ((uc1 > 0x20) && (uc1 < 0x80))
        {
            p->szLCDInfo[uc+ucPos] = uc1;
        }
        else
        {
            p->szLCDInfo[uc+ucPos] = 0x20;
        }
    }

    //将结束符移位
    p->ucCurLCDEndPos = ucNewEndPos;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    // }
    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Avaya交换机**************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for AVAYA, 2005.04.14

//+++START+++ added by yxh for Panasonic, 2005.07.07
/**********************************************************************************************
 ****************************************消息处理部分：Panasonic交换机************************START
 **********************************************************************************************/
void PanasonicCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
    PCALL_OP pCallOp = pCh->pCallOp;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  uc;  //added by lgj for Panasonic kxt-7433 bug, 2006.03.28

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 10)    //没有消息内容
        {
            return;
        }

        if (pucData[0] == 0x01)
        {
            if (pucData[1] == 0x00)
            {
                //当电话机处于挂机状态时向交换机发送“01 00 10 91 8c 7e ff ff 00 00”
                //当电话机处于摘机状态时向交换机发送“01 00 12 83 4f fd fe ff ff ff”
                //摘挂机与语音通道打开都使用电话机对交换机发送的信令变化来区分
                //if(pucData[2] == 0x12) //masked by lgj for Panasonic kxt-7433 bug, 2006.03.28
                //+++start+++ added by lgj for Panasonic kxt-7433 bug, 2006.03.28
                uc = pucData[2] & 0x0f;

                if (uc == 0x2)
                    //+++ end +++ added by lgj for Panasonic kxt-7433 bug, 2006.03.28
                {
                    DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }

                //else if(pucData[2] == 0x10) //masked by lgj for Panasonic kxt-7433 bug, 2006.03.28
                else if (uc == 0x0)   //added by lgj for Panasonic kxt-7433 bug, 2006.03.28
                {
                    DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else
                {
                    return;
                }
            }
            else if ((pucData[1] >= 0x11) && (pucData[1] <= 0x1c))
            {
                switch (pucData[1])
                {
                case 0x1a: ucKeyValue = '0'; break;
                case 0x11: ucKeyValue = '1'; break;
                case 0x12: ucKeyValue = '2'; break;
                case 0x13: ucKeyValue = '3'; break;
                case 0x14: ucKeyValue = '4'; break;
                case 0x15: ucKeyValue = '5'; break;
                case 0x16: ucKeyValue = '6'; break;
                case 0x17: ucKeyValue = '7'; break;
                case 0x18: ucKeyValue = '8'; break;
                case 0x19: ucKeyValue = '9'; break;
                case 0x1b: ucKeyValue = '*'; break;
                case 0x1c: ucKeyValue = '#'; break;
                default: return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] > 0x1c)
            {
                ucKeyValue = pucData[1];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
            else
            {
                return;
            }
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 10)    //没有消息内容
        {
            return;
        }

        //if((pucData[0] == 0x60) && (pucData[1] == 0x25)) //masked by lgj for Panasonic kxt-7433 bug, 2006.03.28
        if ((pucData[0] == 0x60) && (pucData[3] == 0xb)) //added by lgj for Panasonic kxt-7433 bug, 2006.03.28
        {
            if (pucData[2] == 0x22)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
            else if (pucData[2] == 0x32)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }
            else
            {
                return;
            }
        }
        else if ((pucData[0] == 0x10) || (pucData[0] == 0x20) || (pucData[0] == 0x21))
        {
            PanasonicGetLCDInfo(pCh, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void PanasonicGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucActualLen;
    UCHAR ucPos;
    UCHAR uc, uc1, ucFirstBytePos;
    DWORD dw;

    p = &pCh->DTRCOp;

    if ((pucData[0] == 0x10) && (pucData[1] == 0xf))
    {
        if (pucData[2] == 0x1)
        {
            ucActualLen = 4;
            ucPos = 0;
            ucFirstBytePos = 3;
        }
        else if (pucData[2] == 0x2)
        {
            ucActualLen = 4;
            ucPos = 4;
            ucFirstBytePos = 3;
        }
        else if (pucData[2] == 0x3)
        {
            ucActualLen = 4;
            ucPos = 8;
            ucFirstBytePos = 3;
        }
        else if (pucData[2] == 0x4)
        {
            ucActualLen = 4;
            ucPos = 12;
            ucFirstBytePos = 3;
        }
        else
        {
            return;
        }
    }
    else if ((pucData[0] == 0x20) || (pucData[0] == 0x21))
    {
        ucActualLen = 4;
        ucPos = 31 - (pucData[1] & 0xf);
        ucFirstBytePos = 2;
    }
    else
    {
        return;
    }

    //复制
    for (uc = 0; uc < ucActualLen; uc++)
    {
        uc1 = pucData[ucFirstBytePos + uc];

        if ((uc1 > 0x20) && (uc1 < 0x80))
        {
            p->szLCDInfo[uc+ucPos] = uc1;
        }
        else
        {
            p->szLCDInfo[uc+ucPos] = 0x20;
        }
    }

    p->ucCurLCDEndPos = 16;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Panasonic交换机**************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Panasonic, 2005.07.07

//+++START+++ added by yxh for Siemens AC, 2005.02.02
/**********************************************************************************************
 ****************************************消息处理部分：Siemens AC(话务台)***********************START
 **********************************************************************************************/
void SiemensACCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    WORD  wRemainLen;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 5)
        {
            return;
        }

        //上行信令格式
        //一条完整的信令，格式为：3e fe 00 xx a2，xx为30~3b时为数字拨号键，其他为功能键。
        //未发现上行信令有超长需要分割的信令。
        if ((pucData[0] == 0x3e) && (pucData[1] == 0xfe) && (pucData[2] == 0x0))
        {
            ucData = pucData[3];

            if ((ucData >= 0x30) && (ucData <= 0x39))
            {
                ucKeyValue = ucData;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x3a)
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x3b)
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                ucKeyValue = ucData;
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        //下行信令格式
        //一条完整的信令，格式为：3e 8d 00 xx ... a2，里面由a2为分界点，分离出n个短信令。
        //超长信令格式，前一条为：3e 8d 00 xx ...，后一条为：3e xx ... a2。
        //为了对付该种格式的信令，程序在DTRC_OP结构里开辟了ucCurMsg存储短信令，ucCurMsgLen，表示长度。
        if (pucData[0] == 0x3e)
        {
            //3e
            wRemainLen = wLen - 1;
            pucData++;

            if (pDTRCOp->ucCurMsgLen == 0) //如果上一条信令是完整的（不需要与本条信令合并）
            {
                if (wRemainLen < 2)
                {
                    return;
                }

                //8d 00
                wRemainLen -= 2;

                pucData += 2;
            }

            //对信令进行解析
            while (wRemainLen > 0)
            {
                if (*pucData == 0xa2) //一条长信令里面的短信令的分界点
                {
                    if (pDTRCOp->ucCurMsgLen > 0) //存储的短信令有效
                    {
                        if (pDTRCOp->ucCurMsg[0] == 0x52
                                || pDTRCOp->ucCurMsg[0] == 0x51) //added by wangfeng for SC-1657, 2008.09.16
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                        }
                        else if ((pDTRCOp->ucCurMsg[0] == 0x16) || (pDTRCOp->ucCurMsg[0] == 0x6)
                                 || (pDTRCOp->ucCurMsg[0] == 0x14) || (pDTRCOp->ucCurMsg[0] == 0x4)
                                 || (pDTRCOp->ucCurMsg[0] == 0x1a) || (pDTRCOp->ucCurMsg[0] == 0xa))
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                        }
                        else if ((pDTRCOp->ucCurMsg[0] == 0x17) || (pDTRCOp->ucCurMsg[0] == 0x7)
                                 || (pDTRCOp->ucCurMsg[0] == 0x15) || (pDTRCOp->ucCurMsg[0] == 0x5)
                                 || (pDTRCOp->ucCurMsg[0] == 0x1b) || (pDTRCOp->ucCurMsg[0] == 0xb))
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                        }
                        else if (pDTRCOp->ucCurMsg[0] == 0x2c)
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                        }
                        else
                        {
                            SiemensACGetLCDInfo(pCh, pDTRCOp->ucCurMsgLen, pDTRCOp->ucCurMsg);
                        }
                    }

                    pDTRCOp->ucCurMsgLen = 0; //信令得到处理后，清空
                }
                else //信令内容存储
                {
                    pDTRCOp->ucCurMsg[pDTRCOp->ucCurMsgLen] = *pucData;
                    pDTRCOp->ucCurMsgLen++;
                }

                wRemainLen--;

                pucData++;
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void SiemensACGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    BOOL bRcv, bUpdate;
    UCHAR uc, ucActualLen, bClear;
    DWORD dw;

    p = &pCh->DTRCOp;
    bRcv = FALSE;
    bUpdate = FALSE;
    bClear = FALSE;
    //对于一条显示信令，首先寻找值为0x80的字节FLAG
    //找到以后再寻找高位为0xc的字节HEAD，若找到，则往显示内容里添加长度为：HEAD & 0xf + 1

    while (wLen > 0)
    {
        if (bRcv)
        {
            if ((*pucData & 0xf0) == 0xc0)
            {
                ucActualLen = (*pucData & 0xf) + 1;

                if (wLen < (ucActualLen + 3))
                {
                    pucData++;
                    wLen--;
                }
                else
                {
                    if (!bClear)
                    {
                        memset(p->szLCDInfo, 0, MAX_LCD_LEN);
                        p->ucCurLCDEndPos = 0;
                        bClear = TRUE;
                    }

                    pucData += 3;

                    wLen -= 3;

                    for (uc = 0; uc < ucActualLen; uc++)
                    {
                        if (*pucData == 0xfe)
                        {
                            if (p->ucCurLCDEndPos > 0)
                            {
                                p->szLCDInfo[p->ucCurLCDEndPos] = p->szLCDInfo[p->ucCurLCDEndPos - 1];
                            }
                            else
                            {
                                p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
                            }
                        }
                        else
                        {
                            p->szLCDInfo[p->ucCurLCDEndPos] = *pucData;
                        }

                        p->ucCurLCDEndPos++;

                        pucData++;
                        wLen--;
                    }

                    p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;

                    p->ucCurLCDEndPos++;
                    bUpdate = TRUE;
                }
            }
            else
            {
                pucData++;
                wLen--;
            }
        }
        else
        {
            if (*pucData == 0x80)
            {
                bRcv = TRUE;
            }

            pucData++;

            wLen--;
        }
    }

    if (bUpdate)
    {
        dw = p->ucCurLCDEndPos;

        if (NO_EVENT != nEventWorkMode) //显示信息发生变化
        {
            EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
        }
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Siemens AC(话务台)*************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Siemens AC, 2005.02.02

//+++START+++ added by yxh for Siemens ACWIN, 2005.02.02
/**********************************************************************************************
 ****************************************消息处理部分：Siemens ACWIN(话务台)***********************START
 **********************************************************************************************/
void SiemensACWINCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    WORD  wRemainLen;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 14)
        {
            return;
        }

        //上行信令格式
        //一条完整的信令，格式为：xx ...(10个) fe 00 YY xx ZZ a2，YY为30~3b时为数字拨号键，为0x9f为功能键，ZZ为键值。
        //未发现上行信令有超长需要分割的信令。
        if ((pucData[10] == 0xfe) && (pucData[11] == 0x0))
        {
            ucData = pucData[12];

            if ((ucData >= 0x30) && (ucData <= 0x39))
            {
                ucKeyValue = ucData;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x3a)
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x3b)
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x9f)
            {
                ucKeyValue = pucData[14];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 15)
        {
            return;
        }

        //下行信令格式
        //一条完整的信令，格式为：xx ...(15个) YY ... a2
        //未发现下行信令有超长需要分割的信令。
        wRemainLen = wLen - 15;

        pucData += 15;

        while (wRemainLen > 0)
        {
            if (*pucData == 0xa2)
            {
                if (pDTRCOp->ucCurMsgLen > 0)
                {
                    if ((pDTRCOp->ucCurMsg[0] == 0x52)
                            || (pDTRCOp->ucCurMsg[0] == 0x51)
                            || (pDTRCOp->ucCurMsg[0] == 0x58)) //added by lgj for 香港西门子话务台检测不到振铃,2006.08.29
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    }
                    else if (pDTRCOp->ucCurMsg[0] == 0x50)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    }
                    else if ((pDTRCOp->ucCurMsg[0] == 0x9f)
                             && (pDTRCOp->ucCurMsg[1] == 0x2)
                             && (pDTRCOp->ucCurMsg[2] == 0xfe)
                             && (pDTRCOp->ucCurMsg[3] == 0x1)
                             && (pDTRCOp->ucCurMsg[4] == 0x2))
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    }
                    else if ((pDTRCOp->ucCurMsg[0] == 0x9f)
                             && (pDTRCOp->ucCurMsg[1] == 0x2)
                             && (pDTRCOp->ucCurMsg[2] == 0xfe)
                             && (pDTRCOp->ucCurMsg[3] == 0x1)
                             && (pDTRCOp->ucCurMsg[4] == 0xfe))
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    }
                    else
                    {
                        SiemensACWINGetLCDInfo(pCh, pDTRCOp->ucCurMsgLen, pDTRCOp->ucCurMsg);
                    }
                }

                pDTRCOp->ucCurMsgLen = 0;
            }
            else
            {
                pDTRCOp->ucCurMsg[pDTRCOp->ucCurMsgLen] = *pucData;
                pDTRCOp->ucCurMsgLen++;
            }

            wRemainLen--;

            pucData++;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void SiemensACWINGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    BOOL bRcv, bUpdate, bClear;
    UCHAR uc, ucActualLen;
    DWORD dw;

    p = &pCh->DTRCOp;
    bRcv = FALSE;
    bUpdate = FALSE;
    bClear = FALSE;

    while (wLen > 0)
    {
        if (bRcv)
        {
            if ((*pucData & 0xf0) == 0xc0)
            {
                ucActualLen = (*pucData & 0xf) + 1;

                if (wLen < (ucActualLen + 3))
                {
                    pucData++;
                    wLen--;
                }
                else
                {
                    if (!bClear)
                    {
                        memset(p->szLCDInfo, 0, MAX_LCD_LEN);
                        p->ucCurLCDEndPos = 0;
                        bClear = TRUE;
                    }

                    pucData += 3;

                    wLen -= 3;

                    for (uc = 0; uc < ucActualLen; uc++)
                    {
                        if (*pucData == 0xfe)
                        {
                            if (p->ucCurLCDEndPos > 0)
                            {
                                p->szLCDInfo[p->ucCurLCDEndPos] = p->szLCDInfo[p->ucCurLCDEndPos - 1];
                            }
                            else
                            {
                                p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
                            }
                        }
                        else
                        {
                            p->szLCDInfo[p->ucCurLCDEndPos] = *pucData;
                        }

                        p->ucCurLCDEndPos++;

                        pucData++;
                        wLen--;
                    }

                    p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;

                    p->ucCurLCDEndPos++;
                    bUpdate = TRUE;
                }
            }
            else
            {
                pucData++;
                wLen--;
            }
        }
        else
        {
            if (*pucData == 0x80)
            {
                bRcv = TRUE;
            }

            pucData++;

            wLen--;
        }
    }

    if (bUpdate)
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = 0;
        dw = p->ucCurLCDEndPos;

        if (NO_EVENT != nEventWorkMode) //显示信息发生变化
        {
            EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
        }
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Siemens ACWIN(话务台)*************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Siemens ACWIN, 2005.02.02

//+++START+++ added by yxh for Meridian 2250, 2005.08.03
/**********************************************************************************************
 ****************************************消息处理部分：Meridian交换机 2250话务台***********************START
 **********************************************************************************************/
void Meridian2250CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为上行消息的指示码

        switch (ucData)
        {
        case 0xb3:

            if (wLen < 2)
            {
                return;
            }

            if ((pucData[1] >= 0xc0) && (pucData[1] <= 0xc9))
            {
                ucKeyValue = '0' + (pucData[1] & 0x0f);
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xca)
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xcb)
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            //else if((pucData[1] >= 0xcc) && (pucData[1] <= 0xd1) || (pucData[1]>=0x40 && pucData[1] <= 0x42))	//masked by wangfeng for SC-2113, 2008.12.15
			else if((pucData[1] >= 0xcc) && (pucData[1] <= 0xd1) 
				|| (pucData[1] >= 0x40 && pucData[1] <= 0x42) 
				|| (pucData[1] >= 0x4a && pucData[1] <= 0x4b)
				|| (pucData[1] >= 0x50 && pucData[1] <= 0x52)
				|| pucData[1] == 0x48)	//added by wangfeng for SC-2113, 2008.12.15
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else
            {
                return;
            }

            break;

        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[1] == 0x47
                || pucData[1] == 0x4f
                || pucData[1] == 0x5f
                || pucData[1] == 0x6f)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
        else if (((pucData[0] == 0x4) && (pucData[1] == 0x7))
                 || ((pucData[0] == 0x6) && (pucData[1] == 0x7))
                 || ((pucData[0] == 0x4) && (pucData[1] == 0x2f))
                 || ((pucData[0] == 0x6) && (pucData[1] == 0x2f))
                 || ((pucData[0] == 0x4) && (pucData[1] == 0xf))
                 || ((pucData[0] == 0x6) && (pucData[1] == 0xf))
                 || (pucData[1] == 0x1f)
                 //+++START+++ added by yxh for SynwaySoft Meridian2250, 2005.10.12
                 || (pucData[1] == 0x37)
                 || (pucData[1] == 0x77)
                 || (pucData[1] == 0x57)
                 //|| (pucData[1] == 0x67)) //masked by lgj for 北京取不到主叫号码,2006.09.22
                 || (pucData[0] != 0x4 && pucData[1] == 0x67))  //added by lgj for 北京取不到主叫号码,2006.09.22
            //+++ END +++ added by yxh for SynwaySoft Meridian2250, 2005.10.12
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }

        //else if((pucData[0] == 0x30) && (pucData[1] == 0x6)) //masked by yxh for SynwaySoft Meridian2250, 2005.10.12
        //+++START+++ added by yxh for SynwaySoft Meridian2250, 2005.10.12
        //else if(pucData[0] == 0x30 && pucData[1] >= 0x1 && pucData[1] <= 0x9)  //masked by lgj for for 北京强讯,2007.01.19
        else if ((pucData[0] == 0x30 && pucData[1] >= 0x1 && pucData[1] <= 0x9) || (pucData[0] == 0x33 && pucData[1] == 0xe5))//added by lgj for for 北京强讯,2007.01.19
            //+++ END +++ added by yxh for SynwaySoft Meridian2250, 2005.10.12
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        }

        //+++START+++ added by yxh for SynwaySoft Meridian2250, 2005.10.12
        else if ((pucData[0] == 0x50 && pucData[1] == 0x8)
                 || (pucData[0] == 0x50 && pucData[1] == 0x10)
                 || (pucData[0] == 0x50 && pucData[1] == 0x18))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }

        //+++ END +++ added by yxh for SynwaySoft Meridian2250, 2005.10.12
        else
        {
            Meridian2250GetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void Meridian2250GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    DWORD dw;

    p = &pCh->DTRCOp;

    if (wLen < 3)
    {
        return;
    }

    if (pucData[0] == 0x40)
    {
        if ((pucData[1] == 0x12) && (pucData[2] == 0x3))
        {
            memset(p->szLCDInfo, 0, MAX_LCD_LEN);
            p->ucCurLCDEndPos = 0;
        }
        else if ((pucData[1] == 0x11) && (pucData[2] >= 0x20) && (pucData[2] <= 0x80))
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = pucData[2];
            p->ucCurLCDEndPos++;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
        else if ((pucData[1] == 0x30) && (pucData[2] >= 0x20) && (pucData[2] <= 0x80))
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = pucData[2];
            p->ucCurLCDEndPos++;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
        else if ((pucData[1] == 0x6) && (pucData[2] == 0x1c))
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
            p->ucCurLCDEndPos++;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
        else
        {
            return;
        }
    }
    else
    {
        return;
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Meridian交换机 2250话务台*************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Meridian 2250, 2005.08.03

//+++START+++ added by yxh for DTRC Improve, 2005.08.31
/**********************************************************************************************
 ****************************************消息处理部分：Ericsson交换机**********************START
 **********************************************************************************************/
void EricssonCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x04)
        {
            if ((pucData[1] == 0x10) || (pucData[1] == 0x4d))
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if ((pucData[1] == 0x0f) || (pucData[1] == 0x4e))
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else if (pucData[1] <= 0x0b)
            {
                if (pucData[1] <= 0x09)  //0-9
                {
                    ucKeyValue = '0' + pucData[1];
                }
                else if (pucData[1] == 0x0a) //*
                {
                    ucKeyValue = '*';
                }
                else if (pucData[1] == 0x0b) //#
                {
                    ucKeyValue = '#';
                }
                else
                {
                    return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x02)
        {
            ucKeyValue = pucData[1];  //键值
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0x84)
        {
            if (wLen < 2)
            {
                return;
            }

            if (pucData[1] == 0)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else if (pucData[1] == 1 || pucData[1] == 2)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x8e)
        {
            if (wLen < 2)
            {
                return;
            }

            if ((pucData[1] >= 0x90) && (pucData[1] <= 0x93))
            {
                if (wLen < 3)
                {
                    return;
                }

                ucLEDData[0] = pucData[1];

                ucLEDData[1] = pucData[2];
                DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);

                if (pucData[1] == 0x90 && pucData[2] == 0x0b)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
            }
            else if (pucData[1] == 0x84)
            {
                if (wLen < 3)
                {
                    return;
                }

                if (pucData[2] == 0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else if (pucData[2] == 1 || pucData[2] == 2)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else
                {
                    return;
                }
            }
            else
            {
                return;
            }
        }

        //else if(pucData[0] == 0x88) //masked by yxh for MD110+4222, 2006.04.07
        else if (pucData[0] == 0x88 || pucData[0] == 0x8a) //added by yxh for MD110+4222, 2006.04.07
        {
            if (wLen < 3)
            {
                return;
            }

            if (pucData[1] == 0x94 && pucData[2] == 0x0b)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
            else
            {
                return;
            }
        }

        //+++start+++ added by lgj for MD110+4223解析显示消息BUG, 2006.11.06
        else if (pucData[0] == 0xd2 && pucData[2] == 0x0 && pucData[3] == 0x11)
        {
            if (wLen < 9)
            {
                return;
            }

            Ericsson4223GetLCDInfo(pCh, wLen, pucData);
        }

        //+++ end +++ added by lgj for MD110+4223解析显示消息BUG, 2006.11.06
        else
        {
            //LCD
            EricssonGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void Ericsson4222CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x04)
        {
            if ((pucData[1] == 0x10) || (pucData[1] == 0x4d) || (pucData[1] == 0xe))
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if ((pucData[1] == 0x0f) || (pucData[1] == 0x4e) || (pucData[1] == 0xd))
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else if (pucData[1] <= 0x0b)
            {
                if (pucData[1] <= 0x09)  //0-9
                {
                    ucKeyValue = '0' + pucData[1];
                }
                else if (pucData[1] == 0x0a) //*
                {
                    ucKeyValue = '*';
                }
                else if (pucData[1] == 0x0b) //#
                {
                    ucKeyValue = '#';
                }
                else
                {
                    return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x02)
        {
            ucKeyValue = pucData[1];  //键值
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x84)
        {
            if (wLen < 4)
            {
                return;
            }

            if ((pucData[1] == 0x0) && (pucData[2] == 0x84))
            {
                if (pucData[3] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
            }
            else
            {
                return;
            }
        }
        else if ((pucData[0] == 0x90) && (pucData[1] == 0xb))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        else if ((pucData[0] == 0x93) && (pucData[1] == 0xb))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
        else
        {
            //LCD
            EricssonGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void EricssonGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucPos;
    UCHAR uc;
    UCHAR ucNewEndPos;
    DWORD dw;
    PUCHAR pucStart;

    if (wLen < 5)
    {
        return;
    }

    p = &pCh->DTRCOp;

    if ((pucData[0] == 0xff) && (pucData[1] == 0xff))
    {
        if (pucData[2] == 0x99)
        {
            if (wLen < 15)
            {
                return;
            }

            ucPos = pucData[3];  //取位置指示码

            pucStart = pucData + 5; //字符位置
        }
        else if (pucData[2] = 0x95)
        {
            if (wLen < 14)
            {
                return;
            }

            ucPos = pucData[3];  //取位置指示码

            pucStart = pucData + 4; //字符位置
        }
        else
        {
            return;
        }
    }
    else if (pucData[0] == 0x95)
    {
        if (wLen < 12)
        {
            return;
        }

        ucPos = pucData[1];   //取位置指示码

        pucStart = pucData + 2;  //字符位置
    }

    //+++START+++ added by yxh for MD110+4222, 2006.04.07
    else if (pucData[0] == 0x9a && pucData[1] == 0x0 && pucData[2] == 0x99 && pucData[3] == 0)
    {
        if (wLen < 15)
        {
            return;
        }

        ucPos = 0x01;    //取位置指示码

        pucStart = pucData + 5;  //字符位置
        memset(p->szLCDInfo, 0x0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
        p->ucCurLCDEndPos = 0;
    }

    //+++ END +++ added by yxh for MD110+4222, 2006.04.07
    else
    {
        return;
    }

    //确定真实位置
    if (ucPos == 0x01)
    {
        ucPos = 0;
    }
    else if (ucPos == 0x21)
    {
        ucPos = 10;
    }
    else if (ucPos == 0x02)
    {
        ucPos = 20;
    }
    else if (ucPos == 0x22)
    {
        ucPos = 30;
    }
    else //不能识别位置
    {
        return;
    }

    ucNewEndPos = ucPos + 10;

    if (ucNewEndPos >= MAX_LCD_LEN) //溢出
    {
        return;
    }

    //复制
    for (uc = 0; uc < 10; uc++)
    {
        p->szLCDInfo[uc+ucPos] = pucStart[uc];
    }

    //清除显示信息前的结束符号
    for (uc = 0; uc < 40; uc++)
    {
        if (p->szLCDInfo[uc] == 0)
        {
            p->szLCDInfo[uc] = 0x20;
        }
    }

    //将结束符移位
    for (uc = 39; uc >= 0; uc--)
    {
        if (p->szLCDInfo[uc] != 0x20)
        {
            p->ucCurLCDEndPos = uc + 1;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
            break;
        }

        if (uc == 0)
        {
            p->ucCurLCDEndPos = 0;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************************消息处理部分：Ericsson交换机************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for DTRC Improve, 2005.08.31

//+++START+++ added by yxh for Meridian2616, 2005.09.02
/**********************************************************************************************
 ****************************************消息处理部分：Meridian交换机 2616话机*************START
 **********************************************************************************************/
void Meridian2616CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0]; //ucData为上行消息的指示码

        switch (ucData)
        {
        case 0x11:

            if (wLen < 2)
            {
                return;
            }

            if ((pucData[1] >= 0xd0) && (pucData[1] <= 0xd9))
            {
                ucKeyValue = '0' + (pucData[1] & 0x0f);
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xda)
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xdb)
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (((pucData[1] >> 4) == 0x0f) || ((pucData[1] >> 4) == 0x0c))
            {
                //
            }
            else if ((pucData[1] == 0xe8) //手柄摘机
                     || (pucData[1] == 0x33)  //免提摘机
                     || (pucData[1] == 0x01)  //免提摘机
                     || (pucData[1] == 0x00)) //免提摘机
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
                //DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData); //masked by lgj for Meridian bug,2006.03.10
            }
            else if ((pucData[1] == 0x3f) //手柄挂机
                     || (pucData[1] == 0x35)) //免提挂机
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else
            {
                return;
            }

            break;

        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        //+++start+++ added by lgj for Meridian bug,2006.03.10
        if (pucData[0] == 0x14)
        {
            if (pucData[1] >= 0xc0)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else if (pucData[1] == 0x4 || pucData[1] == 0x1)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                pDTRCOp->bRcvLCD = FALSE;
            }
        }
        else if (pucData[0] == 0x10)
        {
            if (pucData[1] >= 0x50 && pucData[1] <= 0x58)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
            else if (pucData[1] >= 0x0 && pucData[1] <= 0x8)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }
        }
        else
        {
            Meridian2616GetLCDInfo(pCh, wLen, pucData);
        }

        //+++end+++ added by lgj for Meridian bug,2006.03.10

        //+++start+++ masked by lgj for Meridian bug,2006.03.10
        /*
           if((pucData[0] == 0x10) && (pucData[1] == 0x50))
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
           }
           else if((pucData[0] == 0x10) && (pucData[1] == 0x0))
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
           }
           else
           {
           Meridian2616GetLCDInfo(pCh, wLen, pucData);
           }
           */
        //+++end+++ masked by lgj for Meridian bug,2006.03.10
        break;

    case SYS_DTRC_CH_VOX:    //VOX消息
        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void Meridian2616GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    //+++start+++ added by lgj for Meridian bug, 2006.03.13
    PDTRC_OP p;
    UCHAR uc, ucHalfByte[2];
    DWORD dw;

    p = &pCh->DTRCOp;

    if (((pucData[0] == 0x40) && (wLen < 3))
            || ((pucData[0] == 0x42) && (wLen < 4))) //没有显示内容
    {
        return;
    }

    if (pucData[0] == 0x40)
    {
        if ((pucData[1] == 0x06) && (p->bRcvLCD))
        {
            p->bRcvLCD = FALSE;
            ucHalfByte[0] = pucData[2] & 0x0f; //低4bit在前
            ucHalfByte[1] = pucData[2] >> 4;  //高4bit在后
        }

        //+++start+++ masked by lgj for 测试显示非法字符 bug, 2006.04.30
        /*
           else if(pucData[1] == 0x11 && (p->ucCurAudioState == DTRC_AUDIO_OPEN) && !(p->bIncomingCall))
           {
           p->szLCDInfo[p->ucCurLCDEndPos] = pucData[2];
           p->ucCurLCDEndPos++;
           p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
           return;
           }
           */
        //+++ end +++ masked by lgj for 测试显示非法字符 bug, 2006.04.30
        else
        {
            return;
        }

    }
    else if ((pucData[0] == 0x42) && (pucData[1] == 0x02) && (pucData[2] == 0x05))
    {
        p->bRcvLCD = TRUE;
        ucHalfByte[0] = pucData[3] & 0x0f;
        ucHalfByte[1] = pucData[3] >> 4;
    }
    else
    {
        return;
    }

    //复制LCD消息
    for (uc = 0; uc < 2; uc++)
    {
        if ((ucHalfByte[uc] > 0x00) && (ucHalfByte[uc] < 0x0a))
        {
            if (p->ucCurLCDEndPos < MAX_LCD_LEN)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = '0' + ucHalfByte[uc];
                p->ucCurLCDEndPos++;
            }
        }
        else if (ucHalfByte[uc] == 0x0a)
        {
            if (p->ucCurLCDEndPos < MAX_LCD_LEN)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = '0';
                p->ucCurLCDEndPos++;
            }
        }

        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }

    //+++ end +++ added by lgj for Meridian bug, 2006.03.13

    //+++start+++ masked by lgj for Meridian bug, 2006.03.14
    /*
       PDTRC_OP p;
       UCHAR uc1, uc2;
       DWORD dw;

       p = &pCh->DTRCOp;
       if(p->ucCurRingState == DTRC_RING_OPEN)
       {
       if(pucData[0] == 0x42)
       {
       if(wLen < 4)
       {
       return;
       }

       if(pucData[1] == 0x2 && pucData[2] == 0x5)
       {
       uc1 = pucData[3] & 0xf;
       uc2 = pucData[3] >> 4;
       p->szLCDInfo[p->ucCurLCDEndPos] = '0' + (uc1==0xa?0:uc1);
       p->ucCurLCDEndPos++;
       p->szLCDInfo[p->ucCurLCDEndPos] = '0' + (uc2==0xa?0:uc2);
       p->ucCurLCDEndPos++;
       }
       else
       {
       return;
       }
       }
       else if(pucData[0] == 0x40)
       {
       if(wLen < 3)
       {
       return;
       }

       if(pucData[1] == 0x6)
       {
       uc1 = pucData[2] & 0xf;
       uc2 = pucData[2] >> 4;
       p->szLCDInfo[p->ucCurLCDEndPos] = '0' + (uc1==0xa?0:uc1);
       p->ucCurLCDEndPos++;
       p->szLCDInfo[p->ucCurLCDEndPos] = '0' + (uc2==0xa?0:uc2);
       p->ucCurLCDEndPos++;
       }
       else
       {
       return;
       }
       }
       else
       {
       return;
       }
       }
       else if(p->ucCurAudioState == DTRC_AUDIO_OPEN && p->bIncomingCall == FALSE)
       {
       if(pucData[0] == 0x40)
       {
       if(wLen < 3)
       {
       return;
       }

       if(pucData[1] == 0x11)
       {
       p->szLCDInfo[p->ucCurLCDEndPos] = pucData[2];
       p->ucCurLCDEndPos++;
       }
       else
       {
    return;
    }
    }
    else
    {
    return;
    }
    }
    else
    {
    return;
    }
    */
//+++end+++ masked by lgj for Meridian bug, 2006.03.14

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Meridian交换机 2616话机***************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Meridian2616, 2005.09.02

//+++START+++ added by yxh for NEC, 2005.09.06
/**********************************************************************************************
 ****************************************消息处理部分：NEC交换机***************************START
 **********************************************************************************************/
void NecCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    //+++start+++ added by lgj for 24DST Release, 2007.01.15
    WORD  wSubAudio;
    UCHAR  ucRingLight;
    WORD  wLcdLen;
    UCHAR  ucLineNum;
    wSubAudio = pCh->DTRCOp.wAudioNum;
    //+++ end +++ added by lgj for 24DST Release, 2007.01.15

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

        //+++start+++ masked by lgj for 24DST Release, 2007.01.15
        /*
           case SYS_DTRC_CH_UP_CAS:   //上行消息
           if(wLen != 10)  //上行消息的长度固定为10
           {
           return;
           }

           if(pucData[3] == 0x20)  //数字键
           {
           if(pucData[4]>=0x71 && pucData[4]<=0x79)
           {
           ucKeyValue = '0' + (pucData[4]&0xf);
           }
           else if(pucData[4] == 0x7a)
           {
           ucKeyValue = '0';
           }
           else if(pucData[4] == 0x7b)
           {
           ucKeyValue = '*';
           }
           else if(pucData[4] == 0x7c)
           {
           ucKeyValue = '#';
           }
           else
           {
           return;
           }
           DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
           }
           else      //功能键
           {
           ucKeyValue = pucData[3] & 0xf0;
           ucKeyValue |= (pucData[4] & 0xf);
           DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
           }
           break;
           case SYS_DTRC_CH_DOWN_CAS:   //下行消息
           if(wLen < 2)
           {
           return;
           }

           if(pucData[0]==0x51 && pucData[1]==0x6f)
           {
           if(wLen != 30) //下行显示消息的长度=长度为0x1e的消息内容
           {
           return;
           }
           NecGetLCDInfo(pCh, wLen, pucData);
           }
           else
           {
           for(WORD w=0; w<wLen; w++)
           {
           if(pucData[w] == 0x42)
           {
           if(wLen >= (w+4))
           {
           if(pucData[w+1]==0xa4 && pucData[w+2]==0x59 && pucData[w+3]==0x16)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
           }
           else if(pucData[w+1]==0xa1 && pucData[w+2]==0x59 && pucData[w+3]==0x16)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
           }
           else if(pucData[w+1]==0x71 && pucData[w+2]==0xff && pucData[w+3]==0x0)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
           else if(pucData[w+1]==0x70 && pucData[w+2]==0x0 && pucData[w+3]==0x0)
           {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
           }
        }
        }
        }

        //+++start+++ added by lgj for 美国客户语音通道不能关闭bug,2006.08.29
        if(wLen == 8 && pucData[1] == 0xa0 && pucData[2] == 0x59 && pucData[3] == 0x16 && pucData[6] == 0x40 && pucData[7] == 0x0)
        {
        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        }
        //+++ end +++ added by lgj for 美国客户语音通道不能关闭bug,2006.08.29
        }
        break;
        */
        //+++ end +++ masked by lgj for 24DST Release, 2007.01.15
        //+++start+++ added by lgj for 24DST Release, 2007.01.15
    case SYS_DTRC_CH_UP_CAS:
    {
        if (wLen < 1 && pucData[0] < 0x10)
        {
            break;
        }
        else
        {
            if (pucData[0] >= 0x21 && pucData[0] <= 0x29)
            {
                ucKeyValue = pucData[0] + 0x10;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[0] == 0x2a)
            {
                ucKeyValue = 0x30;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[0] == 0x2b)
            {
                ucKeyValue = 0x2a;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[0] == 0x2c)
            {
                ucKeyValue = 0x23;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[0] == 0x60 || pucData[0] == 0x62)
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else if (pucData[0] == 0x61 || pucData[0] == 0x63)
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else
            {
                ucKeyValue = pucData[0];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
        }
    }

    break;
    case SYS_DTRC_CH_DOWN_CAS:
    {
        if (wLen < 2)
        {
            break;
        }
        else
        {
            if (pucData[0] < 0x10 || pucData[0] > 0xB7)
            {
                break;
            }
            else
            {
                ucData = pucData[0];

                switch (ucData)
                {
                case 0xa1:
                {
                    wSubAudio = wSubAudio & 0xfc;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xa4:
                case 0xa5:
                {
                    wSubAudio = wSubAudio | 0x3;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xac:
                {
                    wSubAudio = wSubAudio | 0x4;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xad:
                {
                    wSubAudio = wSubAudio & 0xfb;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xa3:
                case 0xae:
                {
                    wSubAudio = wSubAudio | 0x8;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xaf:
                {
                    wSubAudio = wSubAudio & 0xf7;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0x90:
                {
                    ucRingLight = pucData[1] & 0xf0;

                    if (ucRingLight == 0x1)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    }
                    else if (ucRingLight == 0x0)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    }
                }

                break;
                case 0x9c:
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }

                break;
                case 0x51:
                case 0x52:
                case 0x53:
                case 0x5b:
                case 0x59:
                {
                    if (pucData[1] == 0x1)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    }
                }

                break;
                case 0x63:
                case 0x64:
                case 0x67:
                case 0x6f:
                {
                    ucLineNum = pucData[1] >> 5;

                    if (ucLineNum > 2)
                    {
                        break;
                    }
                    else
                    {
                        wLcdLen = wLen - 2;

                        if (pucData[1] == 0x0 || pucData[1] == 0x20 || pucData[1] == 0x40)
                        {
                            pCh->DTRCOp.szPhoneLcd[ucLineNum].ucWriteCurPos = 0;
                        }
                        else
                        {
                            pCh->DTRCOp.szPhoneLcd[ucLineNum].ucWriteCurPos = pCh->DTRCOp.szPhoneLcd[ucLineNum].ucLineEndPos;
                        }

                        NecGetLCDInfo(&pCh->DTRCOp.szPhoneLcd[ucLineNum], wLcdLen, &pucData[2]);

                        //CombLCDInfo(pCh, 2); //masked by lgj for NECEDK21 bug,2007.06.26
                        CombLCDInfo(pCh, 3); //added by lgj for NECEDK21 bug,2007.06.26
                    }
                }

                break;
                default:
                    break;
                }
            }

            if (wSubAudio == 0)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
        }
    }

    break;
    //+++ end +++ added by lgj for 24DST Release, 2007.01.15
    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

//+++start+++ masked by lgj for 24DST Release, 2007.01.15
/*
   void NecGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
   {
   PDTRC_OP p;
   WORD w, wPos;
   DWORD dw;

   p = &pCh->DTRCOp;
   w=4;
   wPos=0;
   for(; w<wLen; w++)
   {
   if(w!=19 && w!=20 && w!=21 && pucData[w]>=0x20 && pucData[w]<=0x80)
   {
   p->szLCDInfo[wPos] = pucData[w];
   wPos++;
   }
   }
   p->ucCurLCDEndPos = (UCHAR)wPos;
   p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

   dw = p->ucCurLCDEndPos;
   if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
   {
   EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
   }
   }
   */
//+++ end +++ masked by lgj for 24DST Release, 2007.01.15

//+++start+++ added by lgj for 24DST Release, 2007.01.15
void NecGetLCDInfo(PPHONE_LCD pPhoneLcd, WORD wLcdLen, PUCHAR pucLCDData)
{
    UCHAR ucNewLcdLen;
    UCHAR uc, ucdata;
    ucNewLcdLen = pPhoneLcd->ucWriteCurPos + wLcdLen;
    //if(ucNewLcdLen > pPhoneLcd->ucLineEndPos) //masked by lgj for NECEDK21 bug,2007.06.26
    {
        pPhoneLcd->ucLineEndPos = ucNewLcdLen;
    }

    for (uc = 0; uc < wLcdLen; uc++)
    {
        ucdata = pucLCDData[uc];

        if ((ucdata > 0x20) && (ucdata < 0x80))
        {
            pPhoneLcd->szLcd[pPhoneLcd->ucWriteCurPos] = ucdata;
            pPhoneLcd->ucWriteCurPos++;
        }
        else
        {
            pPhoneLcd->szLcd[pPhoneLcd->ucWriteCurPos] = 0x20;
            pPhoneLcd->ucWriteCurPos++;
        }
    }

    pPhoneLcd->szLcd[pPhoneLcd->ucWriteCurPos] = '\0';
}

void CombLCDInfo(PCH_INFO pCh, int nLineCount)
{
    PDTRC_OP p;
    UCHAR uc;
    DWORD dw;

    p = &pCh->DTRCOp;

    for (uc = 0; uc < nLineCount; uc++)
    {
        if (uc == 0)
        {
            if (p->szPhoneLcd[uc].ucLineEndPos != 0)
            {
                strcpy(p->szLCDInfo, p->szPhoneLcd[uc].szLcd);
                p->ucCurLCDEndPos = p->szPhoneLcd[uc].ucLineEndPos;
            }

            continue;
        }

        if (p->szPhoneLcd[uc].ucLineEndPos != 0)
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = '\n';
            p->ucCurLCDEndPos++;
            p->szLCDInfo[p->ucCurLCDEndPos] = 0x0;
            strcat(p->szLCDInfo, p->szPhoneLcd[uc].szLcd);
            p->ucCurLCDEndPos = p->ucCurLCDEndPos + p->szPhoneLcd[uc].ucLineEndPos;
            p->szLCDInfo[p->ucCurLCDEndPos] = 0x0;
        }
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

//+++ end +++ added by lgj for 24DST Release, 2007.01.15
/**********************************************************************************************
 ****************************************消息处理部分：NEC交换机*****************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for NEC, 2005.09.06

//START+++ added by yxh for EON, 2005.09.06
/**********************************************************************************************
 ****************************************消息处理部分：EON交换机***************************START
 **********************************************************************************************/
void EonCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 9)
        {
            return;
        }

        if (pucData[8] == 0x4 && wLen == 12) //摘机
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[8] == 0x8 && wLen == 12) //挂机
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }
        else if (pucData[8] == 0x2c && wLen == 11) //拨号键
        {
            if ((pucData[10] >= 0x30 && pucData[10] <= 0x39) || pucData[10] == 0x23 || pucData[10] == 0x2a)
            {
                ucKeyValue = pucData[10];
            }
            else
            {
                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[8] == 0x38 && pucData[10] == 0x40 && wLen == 12) //功能键
        {
            ucKeyValue = pucData[11];
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen == 13 && pucData[8] == 0x39) //灯
        {
            ucLEDData[0] = pucData[12];
            ucLEDData[1] = pucData[11];
            DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
        }
        else if (wLen == 19 && pucData[14] == 2) //语音通道打开
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (wLen == 19 && pucData[14] == 0) //语音通道关闭
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        }
        else if (wLen == 11 && pucData[10] == 0x42) //振铃打开
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
        else if (wLen == 11 && pucData[10] == 0x40) //振铃关闭
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        else
        {
            EonGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void EonGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    WORD w, wPos;
    DWORD dw;

    if (wLen < 9)
    {
        return;
    }

    if (pucData[8] != 0x28) //pucData[8]为显示消息关键字
    {
        return;
    }

    if (wLen != (pucData[9] + 10)) //pucData[9]为显示消息长度
    {
        return;
    }

    if (pucData[10] == 0xa) //直接以换行符开头的显示消息丢弃
    {
        return;
    }

    p = &pCh->DTRCOp;

    w = 10;
    wPos = 0;

    for (; w < wLen; w++)
    {
        if (pucData[w] >= 0x20 && pucData[w] <= 0x80)
        {
            p->szLCDInfo[wPos] = pucData[w];
            wPos++;
        }
        else if (pucData[w] == 0xa) //发现以换行符开头的后续显示字符丢弃
        {
            break;
        }
        else
        {
            if (wPos > 0 && p->szLCDInfo[wPos-1] != 0x20)
            {
                p->szLCDInfo[wPos] = 0x20;
                wPos++;
            }
        }
    }

    p->ucCurLCDEndPos = (UCHAR)wPos;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************************消息处理部分：EON交换机*****************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for EON, 2005.09.06

//START+++ added by yxh for HARRIS, 2005.10.18
/**********************************************************************************************
 ****************************************消息处理部分：HARRIS交换机***************************START
 **********************************************************************************************/
void HarrisCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    WORD  w;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP p;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 1)
        {
            return;
        }

        if (pucData[0] == 0x10)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[0] == 0x11)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }
        else if (pucData[0] >= 0x1 && pucData[0] <= 0x9)
        {
            ucKeyValue = '0' + pucData[0];
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[0] == 0xa)
        {
            ucKeyValue = '0';
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[0] == 0xb)
        {
            ucKeyValue = '*';
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[0] == 0xc)
        {
            ucKeyValue = '#';
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else
        {
            ucKeyValue = pucData[0];
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息
        p->ucCurMsgLen = 0;
        w = 0;

        while (w < wLen)
        {
            if (pucData[w] != 0xe)
            {
                p->ucCurMsg[p->ucCurMsgLen++] = pucData[w];
            }

            w++;

            if (pucData[w] == 0xe || w == wLen)
            {
                if (p->ucCurMsg[1] == 0x7 || p->ucCurMsg[1] == 0x9)
                {
                    HarrisGetLCDInfo(pCh, p->ucCurMsgLen, p->ucCurMsg);
                }
                else if ((p->ucCurMsg[2] == 0x8 && p->ucCurMsg[3] == 0x0 && p->ucCurMsg[4] == 0xc && p->ucCurMsg[5] == 0x6)
                         || (p->ucCurMsg[2] == 0x1c && p->ucCurMsg[3] == 0x20 && p->ucCurMsg[4] == 0x1d && p->ucCurMsg[5] == 0xb))
                {
                    //语音通道打开
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else if ((p->ucCurMsg[2] == 0x8 && p->ucCurMsg[3] == 0x0 && p->ucCurMsg[4] == 0xa && p->ucCurMsg[5] == 0x0)
                         || (p->ucCurMsg[2] == 0x8 && p->ucCurMsg[3] == 0x0 && p->ucCurMsg[4] == 0xa && p->ucCurMsg[5] == 0x2))
                {
                    //语音通道关闭
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else if (p->ucCurMsg[2] == 0x19 && p->ucCurMsg[3] == 0xd && p->ucCurMsg[4] == 0x3 && p->ucCurMsg[5] == 0x15)
                {
                    //振铃打开
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                }
                else if ((p->ucCurMsg[2] == 0x1c && p->ucCurMsg[3] == 0x1f && p->ucCurMsg[4] == 0x19)
                         || (p->ucCurMsg[2] == 0x19))
                {
                    //振铃关闭
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }

                p->ucCurMsgLen = 0;
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void HarrisGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    WORD w;
    DWORD dw;

    p = &pCh->DTRCOp;

    for (w = 0; w < wLen; w++)
    {
        if (pucData[w] > 0x20 && pucData[w] < 0x80)
        {
            p->szLCDInfo[w] = pucData[w];
        }
        else
        {
            p->szLCDInfo[w] = 0x20;
        }
    }

    p->ucCurLCDEndPos = (UCHAR)wLen;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************************消息处理部分：HARRIS交换机*****************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for HARRIS, 2005.10.18

//START+++ added by yxh for TOSHIBA, 2005.11.01
/**********************************************************************************************
 ****************************************消息处理部分：TOSHIBA交换机***************************START
 **********************************************************************************************/
void ToshibaCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];
	PDTRC_OP pDTRCOp;	//added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
	
	pDTRCOp = &pCh->DTRCOp;		//added by wangfeng for 香港东芝DKT2020话机, 2009.11.05

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        //+++start+++	masked by wangfeng for 香港东芝DKT2020话机, 2009.11.05
		/*
        if (wLen < 2)
        {
		return;
        }
		*/
		//+++ end +++	masked by wangfeng for 香港东芝DKT2020话机, 2009.11.05		

        if (pucData[0] == 0x80)
        {
            if (pucData[1] == 0x07)
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if (pucData[1] == 0x17)
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else
            {
                ucKeyValue = pucData[1];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
        }
        else if (pucData[0] == 0x82)
        {
            if (pucData[1] <= 0x9)
            {
                ucKeyValue = 0x30 + pucData[1];
            }
            else if (pucData[1] == 0xa)
            {
                ucKeyValue = '*';
            }
            else if (pucData[1] == 0xb)
            {
                ucKeyValue = '#';
            }
            else
            {
                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if(wLen == 1)
        {
            //return;	//masked by wangfeng for 香港东芝DKT2020话机, 2009.11.05
			//+++start+++	added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
			if (pucData[0] == 0x17)
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if (pucData[0] == 0x7)
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
			else if (pucData[0] == 0x30)
            {
				ucKeyValue = 0x31;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x40)
            {
				ucKeyValue = 0x32;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x50)
            {
				ucKeyValue = 0x33;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x31)
            {
				ucKeyValue = 0x34;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x41)
            {
				ucKeyValue = 0x35;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x51)
            {
				ucKeyValue = 0x36;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x32)
            {
				ucKeyValue = 0x37;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x42)
            {
				ucKeyValue = 0x38;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x52)
            {
				ucKeyValue = 0x39;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x33)
            {
				ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x43)
            {
				ucKeyValue = 0x30;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
			else if (pucData[0] == 0x53)
            {
				ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                ucKeyValue = pucData[0];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
			//+++ end +++	added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0xa0)
        {
            if (pucData[1] == 0x1 || pucData[1] == 0x2 || pucData[1] == 0x3)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else if (pucData[1] == 0x0)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
				pDTRCOp->ucToshibaRingCnt = 0;	//added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
            }
            else if (pucData[1] == 0x4)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
				pDTRCOp->ucToshibaRingCnt++;	//added by wangfeng for 香港东芝DKT2020话机, 2009.11.05
            }
            else
            {
                return;
            }
        }
        else if ((pucData[0] >> 4) == 0xb)
        {
            ToshibaGetLCDInfo(pCh, wLen, pucData);
        }
        else if ((pucData[0] >> 4) == 0x8)
        {
            ucLEDData[0] = pucData[0] & 0xf;
            ucLEDData[1] = pucData[1];
            DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void ToshibaGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    DWORD dw;

    p = &pCh->DTRCOp;

    switch (p->ucRcvLCDMode)
    {
    case 0:  //不处于任何接收模式

        if (pucData[0] == 0xb0 && pucData[1] == 0x12)
        {
            p->ucRcvLCDMode = 1;
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }
        else if (pucData[0] == 0xb0 && pucData[1] == 0x3)
        {
            p->ucRcvLCDMode = 2;
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }
        else
        {
            return;
        }

        break;

    case 1:  //处于接收来电号码模式

        if (pucData[0] == 0xb5 || pucData[0] == 0xb2)
        {
            if (pucData[1] >= 0x20 && pucData[1] < 0x80)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = pucData[1];
                p->ucCurLCDEndPos++;
                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0xb0 && pucData[1] == 0x7)// || pucData[1] == 0x6))
        {
            p->ucRcvLCDMode = 0;
            return;
        }
        else
        {
            return;
        }

        break;

    case 2:  //处于等待接收去电号码模式

        if (pucData[0] == 0xb0 && pucData[1] == 0x11)
        {
            p->ucRcvLCDMode = 3;
            return;
        }
        else if (pucData[0] == 0xb0 && pucData[1] == 0x12)
        {
            p->ucRcvLCDMode = 1;
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }
        else
        {
            return;
        }

        break;

    case 3:  //处于取去电号码模式

        if (pucData[0] == 0xb5)
        {
            if (pucData[1] >= 0x20 && pucData[1] < 0x80)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = pucData[1];
                p->ucCurLCDEndPos++;
                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
                p->ucRcvLCDMode = 2;
            }
            else
            {
                p->ucRcvLCDMode = 2;
                return;
            }
        }
        else if (pucData[0] == 0xb0 && pucData[1] == 0x12)
        {
            p->ucRcvLCDMode = 1;
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }
        else
        {
            p->ucRcvLCDMode = 2;
            return;
        }

        break;

    default:
        return;
        break;
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************************消息处理部分：TOSHIBA交换机*****************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for TOSHIBA, 2005.11.01

//+++START+++ added by yxh for NEC DTP-32D-IU, 2005.11.08
/**********************************************************************************************
 ****************************************消息处理部分：NEC DTP-32D-IU***************************START
 **********************************************************************************************/
void NecDTP32DIUCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP p;
    DWORD dw;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 10) //上行消息的长度固定为10
        {
            return;
        }

        if (pucData[3] == 0x60) //摘挂机
        {
            if (pucData[4] == 0x71)
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if (pucData[4] == 0x70)
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else
            {
                return;
            }
        }
        else if (pucData[3] == 0x20) //数字键
        {
            if (pucData[4] >= 0x71 && pucData[4] <= 0x79)
            {
                ucKeyValue = '0' + (pucData[4] & 0xf);
            }
            else if (pucData[4] == 0x7a)
            {
                ucKeyValue = '0';
            }
            else if (pucData[4] == 0x7b)
            {
                ucKeyValue = '*';
            }
            else if (pucData[4] == 0x7c)
            {
                ucKeyValue = '#';
            }
            else
            {
                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else      //功能键
        {
            ucKeyValue = pucData[3] & 0xf0;
            ucKeyValue |= (pucData[4] & 0xf);
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen >= 16 && pucData[14] == 0x90)
        {
            if (pucData[15] == 0x10)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                p->dwRingCount = *pCh->pdwHwIntCnt;
            }
            else if (pucData[15] == 0x0)
            {
                dw = *pCh->pdwHwIntCnt;

                if (dw >= p->dwRingCount)
                {
                    dw = dw - p->dwRingCount;
                }
                else
                {
                    dw = (0xffffffff - p->dwRingCount) + dw;
                }

                if (dw > 300)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
            }
        }

        if (wLen >= 4 && pucData[2] == 0x48)
        {
            if ((pucData[3] & 0xf) == 0x1)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
        }

        if (wLen >= 17 && pucData[16] == 0x6f)
        {
            NecDTP32DIUGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void NecDTP32DIUGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    WORD w, wPos;
    DWORD dw;
    WORD w1; //added by lgj for NEC2400交换机DTR-32D-1话机, 2006.03.14

    p = &pCh->DTRCOp;

    if (pucData[17] == 0x0)
    {
        p->ucCurLCDEndPos = 0;
        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }

    w = 18;

    wPos = p->ucCurLCDEndPos;
    w1 = wLen - 5;   //added by lgj for NEC2400交换机DTR-32D-1话机, 2006.03.14
    //for(; w < wLen; w++) //masked by lgj for NEC2400交换机DTR-32D-1话机, 2006.03.14

    for (; w < w1; w++)  //added by lgj for NEC2400交换机DTR-32D-1话机, 2006.03.14
    {
        //+++start+++ added by lgj for NEC2400交换机DTR-32D-1话机, 2006.03.14
        if (w >= 34 && w <= 38)
        {
            p->szLCDInfo[wPos] = 0x20;
            wPos++;
        }

        //+++ end +++ added by lgj for NEC2400交换机DTR-32D-1话机, 2006.03.14
        if (pucData[w] >= 0x20 && pucData[w] < 0x80)
        {
            p->szLCDInfo[wPos] = pucData[w];
            wPos++;
        }
    }

    p->ucCurLCDEndPos = (UCHAR)wPos;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************************消息处理部分：NEC DTP-32D-IU*****************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for NEC DTP-32D-IU, 2005.11.08

//+++START+++ added by yxh for Ericsson MD150+4223/4224, 2005.11.23
/**********************************************************************************************
 ****************************************消息处理部分：Ericsson MD150+4223/4224***************************START
 **********************************************************************************************/
void EricssonMD150L4223CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x04)
        {
            if ((pucData[1] == 0x10) || (pucData[1] == 0x4d) || (pucData[1] == 0xe))
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if ((pucData[1] == 0x0f) || (pucData[1] == 0x4e) || (pucData[1] == 0xd))
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else if (pucData[1] <= 0x0b)
            {
                if (pucData[1] <= 0x09)  //0-9
                {
                    ucKeyValue = '0' + pucData[1];
                }
                else if (pucData[1] == 0x0a) //*
                {
                    ucKeyValue = '*';
                }
                else if (pucData[1] == 0x0b) //#
                {
                    ucKeyValue = '#';
                }
                else
                {
                    return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x02)
        {
            ucKeyValue = pucData[1];  //键值
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x84)
        {
            if (wLen < 4)
            {
                return;
            }

            if ((pucData[1] == 0x0) && (pucData[2] == 0x84))
            {
                if (pucData[3] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x90 && pucData[1] == 0xb)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 0x93 && pucData[1] == 0xb)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
        else
        {
            //LCD
            EricssonMD150L4223GetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void EricssonMD150L4223GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucPos;
    UCHAR uc;
    UCHAR ucNewEndPos;
    DWORD dw;
    PUCHAR pucStart;

    if (wLen < 5)
    {
        return;
    }

    p = &pCh->DTRCOp;

    if ((pucData[0] == 0xff) && (pucData[1] == 0xff))
    {
        if (pucData[2] == 0x99)
        {
            if (wLen < 15)
            {
                return;
            }

            ucPos = pucData[3];  //取位置指示码

            pucStart = pucData + 5; //字符位置
        }
        else if (pucData[2] = 0x95)
        {
            if (wLen < 14)
            {
                return;
            }

            ucPos = pucData[3];  //取位置指示码

            pucStart = pucData + 4; //字符位置
        }
        else
        {
            return;
        }
    }
    else if (pucData[0] == 0x95)
    {
        if (wLen < 12)
        {
            return;
        }

        ucPos = pucData[1];   //取位置指示码

        pucStart = pucData + 2;  //字符位置
    }
    else
    {
        return;
    }

    //确定真实位置
    if (ucPos == 0x01)
    {
        ucPos = 0;
    }
    else if (ucPos == 0x21)
    {
        ucPos = 10;
    }
    else if (ucPos == 0x41)
    {
        ucPos = 20;
    }
    else if (ucPos == 0x61)
    {
        ucPos = 30;
    }
    else //不能识别位置
    {
        return;
    }

    ucNewEndPos = ucPos + 10;

    if (ucNewEndPos >= MAX_LCD_LEN) //溢出
    {
        return;
    }

    //复制
    for (uc = 0; uc < 10; uc++)
    {
        p->szLCDInfo[uc+ucPos] = pucStart[uc];
    }

    //清除显示信息前的结束符号
    for (uc = 0; uc < 40; uc++)
    {
        if (p->szLCDInfo[uc] == 0)
        {
            p->szLCDInfo[uc] = 0x20;
        }
    }

    //将结束符移位
    for (uc = 39; uc >= 0; uc--)
    {
        if (p->szLCDInfo[uc] != 0x20)
        {
            p->ucCurLCDEndPos = uc + 1;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
            break;
        }

        if (uc == 0)
        {
            p->ucCurLCDEndPos = 0;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

void EricssonMD150L4224CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x04)
        {
            if ((pucData[1] == 0x10) || (pucData[1] == 0x4d) || (pucData[1] == 0xe))
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if ((pucData[1] == 0x0f) || (pucData[1] == 0x4e) || (pucData[1] == 0xd))
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else if (pucData[1] <= 0x0b)
            {
                if (pucData[1] <= 0x09)  //0-9
                {
                    ucKeyValue = '0' + pucData[1];
                }
                else if (pucData[1] == 0x0a) //*
                {
                    ucKeyValue = '*';
                }
                else if (pucData[1] == 0x0b) //#
                {
                    ucKeyValue = '#';
                }
                else
                {
                    return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x02)
        {
            ucKeyValue = pucData[1];  //键值
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x84)
        {
            if (wLen < 4)
            {
                return;
            }

            if ((pucData[1] == 0x0) && (pucData[2] == 0x84))
            {
                if (pucData[3] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
            }
            else
            {
                return;
            }
        }
        else if (pucData[0] == 0x86 && pucData[1] == 0x2)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        else if ((pucData[0] == 0x93 && pucData[1] == 0xb)
                 || (pucData[0] == 0x86 && pucData[1] == 0x64))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
        else
        {
            //LCD
            EricssonMD150L4224GetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void EricssonMD150L4224GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucPos;
    UCHAR uc;
    UCHAR ucNewEndPos;
    DWORD dw;
    PUCHAR pucStart;

    if (wLen < 5)
    {
        return;
    }

    p = &pCh->DTRCOp;

    if ((pucData[0] == 0xff) && (pucData[1] == 0xff))
    {
        if (pucData[2] == 0x99)
        {
            if (wLen < 15)
            {
                return;
            }

            ucPos = pucData[3];  //取位置指示码

            pucStart = pucData + 5; //字符位置
        }
        else if (pucData[2] = 0x95)
        {
            if (wLen < 14)
            {
                return;
            }

            ucPos = pucData[3];  //取位置指示码

            pucStart = pucData + 4; //字符位置
        }
        else
        {
            return;
        }
    }
    else if (pucData[0] == 0x95)
    {
        if (wLen < 12)
        {
            return;
        }

        ucPos = pucData[1];   //取位置指示码

        pucStart = pucData + 2;  //字符位置
    }
    else
    {
        return;
    }

    //确定真实位置
    if (ucPos == 0x02)
    {
        ucPos = 0;
    }
    else if (ucPos == 0x22)
    {
        ucPos = 10;
    }
    else if (ucPos == 0x42)
    {
        ucPos = 20;
    }
    else if (ucPos == 0x62)
    {
        ucPos = 30;
    }
    else //不能识别位置
    {
        return;
    }

    ucNewEndPos = ucPos + 10;

    if (ucNewEndPos >= MAX_LCD_LEN) //溢出
    {
        return;
    }

    //复制
    for (uc = 0; uc < 10; uc++)
    {
        p->szLCDInfo[uc+ucPos] = pucStart[uc];
    }

    //清除显示信息前的结束符号
    for (uc = 0; uc < 40; uc++)
    {
        if (p->szLCDInfo[uc] == 0)
        {
            p->szLCDInfo[uc] = 0x20;
        }
    }

    //将结束符移位
    for (uc = 39; uc >= 0; uc--)
    {
        if (p->szLCDInfo[uc] != 0x20)
        {
            p->ucCurLCDEndPos = uc + 1;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
            break;
        }

        if (uc == 0)
        {
            p->ucCurLCDEndPos = 0;
            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
        }
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************************消息处理部分：Ericsson MD150+4223/4224*****************************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Ericsson MD150+4223/4224, 2005.11.23

//+++START+++ added by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24
/**********************************************************************************************
 ****************************************消息处理部分：Panasonic交换机 7665话机 *******************START
 **********************************************************************************************/
void Panasonic7665CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
    //PCALL_OP pCallOp = pCh->pCallOp; //masked by yxh for DST, 2006.6.15
    UCHAR  ucData, uc;
    UCHAR  ucKeyValue;
    PUCHAR  pucCasData = pucData;

    //+++START+++ added by yxh for DST, 2006.6.15
    WORD wCallStep;

    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP pCallOp = pCh->pCallOp;
        wCallStep = pCallOp->wCallStep;
    }
    else
    {
        wCallStep = pDTRCOp->wCallStep;
    }

    //+++ END +++ added by yxh for DST, 2006.6.15

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 9)    //没有消息内容
        {
            return;
        }

        //+++start+++ masked by lgj for 台湾hold按下后通道变空闲,2007.06.26
        /*
           if(wLen == 10 || wLen == 12)
           {
           if(pucData[4] == 0x01)
           {
           if(pucData[5] == 0x02)
           {
           DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
           }
           else if(pucData[5] == 0x01)
           {
           DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
           }
           else if(pucData[5] == 0x07)
           {
           switch(pucData[6])
           {
           case 0x0a: ucKeyValue = '0'; break;
           case 0x01: ucKeyValue = '1'; break;
           case 0x02: ucKeyValue = '2'; break;
           case 0x03: ucKeyValue = '3'; break;
           case 0x04: ucKeyValue = '4'; break;
           case 0x05: ucKeyValue = '5'; break;
           case 0x06: ucKeyValue = '6'; break;
           case 0x07: ucKeyValue = '7'; break;
           case 0x08: ucKeyValue = '8'; break;
           case 0x09: ucKeyValue = '9'; break;
           case 0x0b: ucKeyValue = '*'; break;
           case 0x0c: ucKeyValue = '#'; break;
           default: return;
           }
        //DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }

        else
        {
        return;
        }
        }
        else
        {
        return;
        }
        }
        else
        {
        return;
        }
        */
        //+++ end +++ masked by lgj for 台湾hold按下后通道变空闲,2007.06.26
        //+++start+++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
        if (wLen == 10 || wLen == 12)
        {
            if (pucData[4] == 0x01)
            {
                if (pucData[5] == 0x02)
                {
                    DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else if (pucData[5] == 0x01)
                {
                    DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);

                    if (pDTRCOp->bSpeakerLampOn)
                    {
                        pDTRCOp->bSpeakerLampOn = FALSE;
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    }
                }
                else if (pucData[5] == 0x07)
                {
                    switch (pucData[6])
                    {
                    case 0x0a: ucKeyValue = '0'; break;
                    case 0x01: ucKeyValue = '1'; break;
                    case 0x02: ucKeyValue = '2'; break;
                    case 0x03: ucKeyValue = '3'; break;
                    case 0x04: ucKeyValue = '4'; break;
                    case 0x05: ucKeyValue = '5'; break;
                    case 0x06: ucKeyValue = '6'; break;
                    case 0x07: ucKeyValue = '7'; break;
                    case 0x08: ucKeyValue = '8'; break;
                    case 0x09: ucKeyValue = '9'; break;
                    case 0x0b: ucKeyValue = '*'; break;
                    case 0x0c: ucKeyValue = '#'; break;
                    default: return;
                    }

                    //DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
                }
                else if (pucData[5] == 0xb)
                {
                    ucKeyValue = pucData[6] + 0xb0;  //键值
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);

                    if (wCallStep == S_DTRC_ACTIVE)
                    {
                        if (ucKeyValue == 0xb7)
                        {
                            pDTRCOp->bHoldPrs = TRUE;
                        }
                    }
                }
                else if (pucData[5] == 0x3)
                {
                    ucKeyValue = pucData[6] + 0x30;  //键值
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
                }
                else if (pucData[5] == 0xa)
                {
                    ucKeyValue = pucData[6] + 0xa0;  //键值
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
                }
                else if (pucData[5] == 0xc)
                {
                    ucKeyValue = pucData[6] + 0xc0;  //键值
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
                }
            }
            else
            {
                return;
            }
        }
        else
        {
            return;
        }

        //+++ end +++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        //+++start+++ added by lgj for kxt-7630一直振铃 bug, 2006.07.18
        if (wLen < 9)    //没有消息内容
        {
            return;
        }

        //+++start+++ masked by lgj for 台湾hold按下后通道变空闲,2007.06.26
        /*
           if(pucData[4] == 0x0 && pucData[5] < 0x30 && pucData[5] != 0xe)
           {
           ucLampLen = pucData[5];
           pucCasData = pucData + 6;
           for(uc=0; uc<(ucLampLen/2); uc++)
           {
           if(pucCasData[0] == 0x78 || (pucCasData[0] >= 0x80 && pucCasData[0] <= 0x97))
           {
           if(pucCasData[1] == 0x1)
           {
           pDTRCOp->ucLampVal = pucCasData[0];
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
           }
           else if(pucCasData[1] == 0x0 && (pDTRCOp->ucLampVal == pucCasData[0]))
           {
        /*
        if(pDTRCOp->ucRcvLCDMode == 1 && pDTRCOp->ucLampVal != 0x78)
        {
        pDTRCOp->ucRcvLCDMode = 0;
        }
        */
        /*
           pDTRCOp->ucLampVal = 0xff;

           if(wCallStep == S_DTRC_ACTIVE)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
           }
           else if(wCallStep == S_CALL_RINGING)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
           }
           }
           else if(pucCasData[1] == 0x7 && (pDTRCOp->ucLampVal == 0xff))
           {
           pDTRCOp->ucLampVal = pucCasData[0];
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
           }
           }
           pucCasData = pucCasData + 2;
           }
           }

           if(wLen == 14)
           {
           if(pucData[4] == 0x30 && pucData[5] == 0x7)
           {
           ucKeyValue = pucData[9];
           DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
           }
           else if(pucData[6] == 0xfb && pucData[7] == 0x0 && pucData[8] == 0xfb && pucData[9] == 0x0)
           {
           if(wCallStep == S_CALL_RINGING)
           {
           pDTRCOp->ucLampVal = 0xff;
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
           }
           }
           else if(pucData[6] == 0x7e && pucData[7] == 0x0 && pucData[8] == 0x7d && pucData[9] == 0x0 && pDTRCOp->ucLampVal != 0xff)
           {
           pDTRCOp->ucLampVal = 0xff;
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
           }
           }
           else if(wLen == 16)
           {
           if((pucData[10] == 0xf0 && pucData[11] == 0x2) || (pucData[8] == 0xf0 && pucData[9] == 0x2))
           {
           pDTRCOp->ucLampVal = 0x78;
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
           }
           else if(pucData[10] == 0xf6 && pucData[11] == 0x1)
           {
           pDTRCOp->ucLampVal = 0x78;
           DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
           }
           }
           else if(wLen == 12)
           {
        /*
        if(pucData[4] == 0x0 && pucData[5] == 0x2 && (pucData[6]&0xf0) == 0x0 && pucData[7] == 0x1)
        {
        pDTRCOp->ucLampVal = 0xff;
        if(pCallOp->wCallStep == S_DTRC_ACTIVE)
        {
        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        }
        else if(pCallOp->wCallStep == S_CALL_RINGING)
        {
        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        }
        */
        /*   if(pucData[5] == 0x2)
           {
           if(pucData[6] == 0x7b && pucData[7] == 0x7)
           {
           DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
           }
        //+++start+++ masked by lgj for 振铃先关闭, 2006.11.16
        /*
        else if(pucData[6] == 0xfb && pucData[7] == 0x0)
        {
        if(pCallOp->wCallStep == S_CALL_RINGING)
        {
        pDTRCOp->ucLampVal = 0xff;
        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        }
        */
        //+++ end +++ masked by lgj for 振铃先关闭, 2006.11.16
        /*   }
           }
           */
        //+++ end +++ masked by lgj for 台湾hold按下后通道变空闲,2007.06.26

        //+++start+++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26
        for (uc = 0; uc < wLen; uc++)
        {
            if (pucData[uc] == 0x79)
            {
                if (pucData[uc+1] == 1)
                {
                    pDTRCOp->bSpeakerLampOn = TRUE;
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else if (pucData[uc+1] == 0)
                {
                    pDTRCOp->bSpeakerLampOn = FALSE;

                    if (pDTRCOp->ucCurHookState == DTRC_HOOK_HANGUP)
                    {
                        pDTRCOp->bHoldPrs = FALSE;
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    }
                }

                break;
            }
            else if (pucData[uc] == 0xfb || pucData[uc] == 0x7b)
            {
                if (pucData[uc+1] == 0x7)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                }
                else if (pucData[uc+1] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
            }
            else if (pucData[uc] == 0x78 || (pucData[uc] >= 0x80 && pucData[uc] <= 0x97))
            {
                if (pucData[uc+1] == 0x4 && pDTRCOp->bHoldPrs)
                {
                    pDTRCOp->bHoldPrs = FALSE;
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else if (pucData[uc+1] == 0x1)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
            }
        }

        if (wLen == 14)
        {
            if (pucData[4] == 0x30 && pucData[5] == 0x7)
            {
                ucKeyValue = pucData[9];
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
        }

        //+++ end +++ added by lgj for 台湾hold按下后通道变空闲,2007.06.26

        if ((pucData[4] >= 0x20) && pucData[6] == 0x00)
        {
            Panasonic7665GetLCDInfo(pCh, wLen, pucData);
        }
        else
        {
            return;
        }

        //+++ end +++ added by lgj for kxt-7630一直振铃 bug, 2006.07.18
        break;

    case SYS_DTRC_CH_VOX:    //VOX消息
        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

void Panasonic7665GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucActualLen;
    UCHAR uc, uc1, ucFirstBytePos;
    DWORD dw;

    p = &pCh->DTRCOp;
    //清空消息

    if (pucData[4] == 0x30 && pucData[5] == 0x01)
    {
        p->ucCurLCDEndPos = 0;
        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }

    //显示消息
    else if ((pucData[4] == 0x21 || pucData[4] == 0x22) && (pucData[5] == 0x00))
    {
        ucFirstBytePos = 8;
        p->ucCurLCDEndPos = 0;

        ucActualLen = wLen - 12;

        //复制

        for (uc = 0; uc < ucActualLen; uc++)
        {
            uc1 = pucData[ucFirstBytePos + uc];

            if ((uc1 > 0x20) && (uc1 < 0x80))
            {
                p->szLCDInfo[uc] = uc1;
            }
            else
            {
                p->szLCDInfo[uc] = 0x20;
            }
        }

        p->ucCurLCDEndPos = ucActualLen;

        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }
    else
    {
        return;
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Panasonic交换机 7665话机*********************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Panasonic KXTDA100+KXT7665 new,2006.03.24

//+++ START +++  added by lgj for Alcatel OXE+4029 new,2006.03.17
/**********************************************************************************************
 ****************************************消息处理部分：Alcatel OXE+4029*****************************START
 **********************************************************************************************/
void Alctel4029CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucCurMsgLen;
    UCHAR  ucLCDLen;
    DWORD  dw;
    WORD  uc;
    WORD  wRemainLen;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 2)
        {
            return;
        }

        //拨号键
        if (pucData[0] == 0x15 && pucData[1] == 0x4)
        {
            if (wLen == 4) //拨号键信令长度
            {
                ucKeyValue = pucData[3];
                //+++start+++ added by lgj for Alcatel OXE+4019, 2006.06.29

                if (ucKeyValue == 0)
                {
                    if (pucData[2] == 0x7)
                    {
                        DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
                    }
                    else if (pucData[2] == 0x6)
                    {
                        DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
                    }
                }

                //+++ end +++ added by lgj for Alcatel OXE+4019, 2006.06.29
                else if ((ucKeyValue >= 0x30 && ucKeyValue <= 0x39) || ucKeyValue == 0x2a || ucKeyValue == 0x23)
                {
                    DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
                }
            }
            else if (wLen == 6)
            {
                ucKeyValue = pucData[5];

                if ((ucKeyValue >= 0x80 && ucKeyValue <= 0x86)
                        || ucKeyValue == 0x95 || ucKeyValue == 0x96 || ucKeyValue == 0xa0 || ucKeyValue == 0xa1 || ucKeyValue == 0xb3)
                {
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);  //功能键
                }
            }
            else if (wLen == 8)
            {
                ucKeyValue = pucData[7];

                if (ucKeyValue == 0x31 || ucKeyValue == 0x32 || (ucKeyValue >= 0x0 && ucKeyValue <= 0x3))
                {
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);  //功能键
                }
            }
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        //+++start+++ added by lgj for Alcatel OXE+4019, 2006.06.29
        wRemainLen = wLen;

        if (pucData[0] == 0xb)
        {
            wRemainLen--;
            pucData++;

            while (wRemainLen > 0)
            {
                ucCurMsgLen = *pucData;  //拆分后每条短消息第一个字节为长度

                if (ucCurMsgLen > wRemainLen)
                {
                    break;
                }

                wRemainLen = wRemainLen - ucCurMsgLen - 1;

                pucData++;

                if (ucCurMsgLen == 1 && pucData[0] == 0x3a)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    pucData++;
                }

                // else if(ucCurMsgLen == 2 && pucData[0] == 0x3f && pucData[1] == 0x1)  //masked by lgj for 美国alcatel4019, 2006.06.12
                else if (ucCurMsgLen == 2 && pucData[0] == 0x3f && (pucData[1] == 0x1 || pucData[1] == 0x0)) //added by lgj for 美国alcatel4019, 2006.06.12
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    pucData = pucData + 2;
                }
                else if (ucCurMsgLen == 3 && pucData[0] == 0x3d && pucData[1] == 0x1 && pucData[2] == 0xd6)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    pucData = pucData + 3;
                }
                else if (ucCurMsgLen == 6 && pucData[3] == 0x10 && pucData[4] == 0x1 && pucData[5] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
                    p->ucCurLCDEndPos = 0;
                    pucData = pucData + 6;
                }
                else if (ucCurMsgLen == 7 && pucData[0] == 0x4f && pucData[1] == 0x1)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    pucData = pucData + 7;
                }
                else if (ucCurMsgLen == 8 && pucData[5] == 0x48 && pucData[6] == 0x1)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = pucData[7];
                    p->ucCurLCDEndPos++;

                    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                    dw = p->ucCurLCDEndPos;

                    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                    {
                        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                    }

                    pucData = pucData + 8;
                }

                //else if(ucCurMsgLen > 0xa && ucCurMsgLen < 0x25)
                else if (ucCurMsgLen > 0xa)
                {
                    ucCurMsgLen = ucCurMsgLen - 9;
                    pucData = pucData + 8;

                    while (ucCurMsgLen > 0)
                    {
                        if (pucData[0] == 0x37)
                        {
                            pucData++;
                            ucLCDLen = pucData[0]; //获取当前LCD消息的长度
                            pucData++;

                            if (ucLCDLen > ucCurMsgLen)
                            {
                                break;
                            }

                            p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;

                            p->ucCurLCDEndPos++;

                            for (uc = 0; uc < ucLCDLen; uc++)
                            {
                                if (pucData[uc] > 0x20 && pucData[uc] < 0x80)
                                {
                                    p->szLCDInfo[p->ucCurLCDEndPos] = pucData[uc];
                                    p->ucCurLCDEndPos++;
                                }
                                else
                                {
                                    p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
                                    p->ucCurLCDEndPos++;
                                }
                            }

                            ucCurMsgLen = ucCurMsgLen - ucLCDLen - 1;  //短消息剩下的长度

                            pucData = pucData + ucLCDLen;
                            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                            dw = p->ucCurLCDEndPos;

                            if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                            {
                                EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                            }
                        }
                        else
                        {
                            if (ucCurMsgLen > 3)
                            {
                                ucCurMsgLen = ucCurMsgLen - 3;  //短消息剩下的长度
                                pucData = pucData + 3;
                            }
                            else
                            {
                                pucData = pucData + ucCurMsgLen + 1;
                                ucCurMsgLen = 0;
                            }
                        }
                    }
                }
                else
                {
                    pucData = pucData + ucCurMsgLen;
                }
            }
        }
        else if (pucData[0] == 0x15 && pucData[5] == 0x48 && wLen == 8)
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = pucData[7];
            p->ucCurLCDEndPos++;

            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

            dw = p->ucCurLCDEndPos;

            if (NO_EVENT != nEventWorkMode) //显示信息发生变化
            {
                EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
            }
        }
        else
        {
            return;
        }

        //+++ end +++ added by lgj for Alcatel OXE+4019, 2006.06.29

        //+++start+++ masked by lgj for Alcatel OXE+4019, 2006.06.29
        /*************************************************************
          ucData = pucData[0];

          if(ucData == 0xb)
          {
          for(uc=1; uc<wLen;)
          {
          ucCurMsgLen = pucData[uc];  //拆分后的消息长度

          switch(ucCurMsgLen)
          {
          case 1:
          if(pucData[uc+1] == 0x3a)
          {
          DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);

          memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
          p->ucCurLCDEndPos = 0;

          dw = p->ucCurLCDEndPos;
          if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
          {
          EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
          }
          }
          break;
          case 2:
          if(pucData[uc+1] == 0x3f && pucData[uc+2] == 0x1)
          {
          DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
          }
          break;
          case 3:
        //29 11 f6 f0  --此条信令经过测试为不行改为 3d  1 d6
        if(pucData[uc+1] == 0x3d && pucData[uc+2] == 0x1 && pucData[uc+3] == 0xd6)
        {
        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        break;
        case 6:
        if(pucData[uc+4] == 0x10 && pucData[uc+5] == 0x1 && pucData[uc+6] == 0x0)
        {
        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
        p->ucCurLCDEndPos = 0;

        dw = p->ucCurLCDEndPos;
        if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
        {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
        }

        return;
        }
        break;
        case 7:
        if(pucData[uc+1] == 0x4f && pucData[uc+2] == 0x1)
        {
        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }
        break;
        case 8:
        if(pucData[uc+6] == 0x48 && pucData[uc+7] == 0x1)
        {
        p->szLCDInfo[p->ucCurLCDEndPos] = pucData[uc+8];
        p->ucCurLCDEndPos++;

        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

        dw = p->ucCurLCDEndPos;
        if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
        {
         EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
        }
        }
        break;
        default:
        if(ucCurMsgLen > 0xa && ucCurMsgLen < 0x25)
        {
        uc1 = 9;
        for(uc1=9; uc1<ucCurMsgLen;)
        {
        if(pucData[uc+uc1] == 0x37)
        {
         ucLCDLen = pucData[uc+uc1+1];
         p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
         p->ucCurLCDEndPos++;

         for(uc2=0; uc2<ucLCDLen; uc2++)
         {
          ucLCDData = pucData[uc+uc1+uc2+2];

          if((ucLCDData > 0x20) && (ucLCDData < 0x80))
          {
           p->szLCDInfo[p->ucCurLCDEndPos] = ucLCDData;
           p->ucCurLCDEndPos++;
          }
          else
          {
           p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
           p->ucCurLCDEndPos++;
          }
         }

         p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

         dw = p->ucCurLCDEndPos;
         if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
         {
          EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
         }

         break;
        }
        else
        {
         uc1 = uc1+3;
        }
        }
        }
        break;
        }

        if(ucCurMsgLen == 2 && pucData[uc+1] == 0x81)
        {
        uc = uc + 6;
        }
        else
        {
        uc = uc + ucCurMsgLen + 1;
        }
        }
        }
        else if(ucData == 0x15 && pucData[5] == 0x48 && wLen == 8)
        {
        p->szLCDInfo[p->ucCurLCDEndPos] = pucData[7];
        p->ucCurLCDEndPos++;

        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

        dw = p->ucCurLCDEndPos;
        if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
        {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
        }
        }
        else
        {
        return;
        }
        *****************************************************************/
        break;

    case SYS_DTRC_CH_VOX:    //VOX消息
        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Alcatel OXE+4029*****************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Alcatel OXE+4029 new,2006.03.17

//+++ START +++  added by lgj for Alcatel 4400+4059 new,2006.03.21
/**********************************************************************************************
 ****************************************消息处理部分：Alcatel 4400+4059*****************************START
 **********************************************************************************************/
void Alctel4059CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucMsgLen;  //拆分后消息的长度
    UCHAR  uc, uc1, uc2;
    DWORD  dw;

    pDTRCOp = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen == 9 && pucData[7] != 0x83)
        {
            ucKeyValue = pucData[8];

            if (ucKeyValue >= 0x0 && ucKeyValue <= 0x9)
            {
                ucKeyValue = ucKeyValue + 0x30;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucKeyValue == 0xa)
            {
                ucKeyValue = 0x2a;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucKeyValue == 0xb)
            {
                ucKeyValue = 0x23;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
        }
        else if (wLen == 15)
        {
            ucKeyValue = pucData[13];
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0];

        if (ucData == 0x5)
        {
            for (uc = 4; uc < wLen;)
            {
                //3 4a 2 2   语音通道打开
                if (pucData[uc] == 0x3 && pucData[uc+1] == 0x4a && pucData[uc+2] == 0x2 && pucData[uc+3] == 0x4)
                {
                    uc = uc + 4;
                }
                else if (pucData[uc] == 0x2 && pucData[uc+1] == 0x29 && pucData[uc+2] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    pDTRCOp->bAllowAudioOpen = FALSE;

                    memset(pDTRCOp->szDKeyInfo, 0, MAX_DKEY_LEN);  //清空拨号缓冲区的内容
                    pDTRCOp->ucCurDKeyEndPos = 0;
                    memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                    pDTRCOp->ucCurLCDEndPos = 0;
                    uc = uc + 3;

                    dw = pDTRCOp->ucCurLCDEndPos;

                    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                    {
                        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                    }
                }
                else
                {
                    uc++;
                }
            }
        }
        else if (ucData == 0x2)
        {
            if (pucData[6] == 0x2a)
            {
				//+++start+++	masked by wangfeng for sc-3061, 2009.06.25
				/*
                for (uc = 7; uc < wLen;)
                {
                    if (pucData[uc] == 0x1b)
                    {
                        //1b 7 1  振铃开
                        if (pucData[uc+1] == 0x7)
                        {
                            if (pucData[9] == 0x1 || pucData[10] == 0x1 || pucData[11] == 0x1 || pucData[12] == 0x1
                                    || pucData[13] == 0x1 || pucData[14] == 0x1 || pucData[15] == 0x1)
                            {
                                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                                uc = uc + 9;
                            }
                            else
                            {
                                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                                uc = uc + 9;
                            }
                        }
                        else if (pucData[uc] == 0x77)
                        {
                            uc = uc + 8;
                            ucMsgLen = pucData[uc];

                            for (uc1 = 0; uc1 < ucMsgLen; uc1++)
                            {
                                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc+uc1+1];
                                pDTRCOp->ucCurLCDEndPos++;
                            }

                            pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;

                            pDTRCOp->ucCurLCDEndPos++;
                            pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

                            dw = pDTRCOp->ucCurLCDEndPos;

                            if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                            {
                                EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                            }

                            uc = uc + ucMsgLen + 1;
                        }
                    }
                    else
                    {
                        uc++;
                    }
                }
				*/
				//+++ end +++	masked by wangfeng for sc-3061, 2009.06.25
				//+++start+++	added by wangfeng for sc-3061, 2009.06.25
				uc = 7;
				while(uc<wLen)
				{
					if(pucData[uc] == 0x1b)
					{
						for(;uc<wLen;)
						{
							if(pucData[uc+1] == 0x7)
							{
								if( pucData[9] == 0x1 || pucData[10] == 0x1 || pucData[11] == 0x1 || pucData[12] == 0x1 
									|| pucData[13] == 0x1 || pucData[14] == 0x1 || pucData[15] == 0x1 )
								{
									DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
									uc = uc+9;
								}
								else
								{
									DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
									uc = uc+9;
								}
							}
							else if(pucData[uc] == 0x77)
							{
								uc = uc + 8;
								ucMsgLen = pucData[uc];
								
								for(uc1=0; uc1<ucMsgLen; uc1++)
								{
									pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc+uc1+1];
									pDTRCOp->ucCurLCDEndPos++;
								}
								pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;
								pDTRCOp->ucCurLCDEndPos++;
								pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';
								
								dw = pDTRCOp->ucCurLCDEndPos;
								if(NO_EVENT != nEventWorkMode)		//显示信息发生变化
								{
									EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
								}
								uc = uc + ucMsgLen + 1;
							}
							else
							{
								break;
							}
						}
					}
					else
					{
						uc++;
					}
				}
				//+++ end +++	added by wangfeng for sc-3061, 2009.06.25
            }
            else if (pucData[6] == 0x1c)
            {
                uc = 32;
                ucMsgLen = pucData[uc];
                uc2 = wLen - 32;

                if (ucMsgLen > uc2)
                {
                    ucMsgLen = uc2;
                }

                memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲

                pDTRCOp->ucCurLCDEndPos = 0;

                dw = pDTRCOp->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }

                for (uc1 = 0; uc1 < ucMsgLen; uc1++)
                {
                    if ((pucData[uc+uc1+1] > 0x20) && (pucData[uc+uc1+1] < 0x80))
                    {
                        pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc+uc1+1];
                        pDTRCOp->ucCurLCDEndPos++;
                    }
                    else
                    {
                        pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;
                        pDTRCOp->ucCurLCDEndPos++;
                    }
                }

                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;

                pDTRCOp->ucCurLCDEndPos++;
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

                dw = pDTRCOp->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }

                return;
            }
            else if (pucData[6] == 0x1a)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                return;
            }
            else if (pucData[6] == 0x18)
            {
                uc = 22;
                ucMsgLen = pucData[uc];
                uc2 = wLen - 32;

                if (ucMsgLen > uc2)
                {
                    ucMsgLen = uc2;
                }

                memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲

                pDTRCOp->ucCurLCDEndPos = 0;

                for (uc1 = 0; uc1 < ucMsgLen; uc1++)
                {
                    if ((pucData[uc+uc1+1] > 0x20) && (pucData[uc+uc1+1] < 0x80))
                    {
                        pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc+uc1+1];
                        pDTRCOp->ucCurLCDEndPos++;
                    }
                    else
                    {
                        pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;
                        pDTRCOp->ucCurLCDEndPos++;
                    }
                }

                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;

                pDTRCOp->ucCurLCDEndPos++;
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

                dw = pDTRCOp->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }

                return;

            }
            else
            {
                return;
            }
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Alcatel 4400+4059*****************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Alcatel 4400+4059 new,2006.03.21

//+++START+++ added by lgj for Philips 两线, 2006.03.15
/**********************************************************************************************
 ****************************************消息处理部分：Philips 两线***************************START
 **********************************************************************************************/
void PhilipsD325CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLCDLen;
    UCHAR  uc;
    DWORD  dw;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息
        wLen = wLen - 2;

        if (wLen < 4)
        {
            return;
        }

        if (pucData[4] == 0x12)
        {
            if (pucData[7] != 0x0)
            {
                ucLCDLen = pucData[7];

                for (uc = 8; uc < wLen; uc++)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0' + pucData[uc];
                    p->ucCurLCDEndPos++;
                }

                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                dw = p->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }
            }

            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);

            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[4] == 0x13) //免提摘机
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[4] == 0x2)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);

            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }
        else if (pucData[4] == 0x23 && wLen == 8)
        {
            if (pucData[7] == 0xa)
            {
                ucKeyValue = '*';
            }
            else if (pucData[7] == 0xb)
            {
                ucKeyValue = '#';
            }
            else
            {
                ucKeyValue = '0' + pucData[7];
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息
        wLen = wLen - 2;

        if (wLen < 4)
        {
            return;
        }

        if (pucData[4] == 0x20 && (pucData[6] == 0x0 || pucData[6] == 0x1))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);

            if (pucData[11] != 0x0)
            {
                ucLCDLen = pucData[11];

                for (uc = 12; uc < wLen; uc++)
                {
                    if (pucData[uc] == 0xa)
                    {
                        p->szLCDInfo[p->ucCurLCDEndPos] = '*';
                    }
                    else if (pucData[uc] == 0xb)
                    {
                        p->szLCDInfo[p->ucCurLCDEndPos] = '#';
                    }
                    else
                    {
                        p->szLCDInfo[p->ucCurLCDEndPos] = '0' + pucData[uc];
                    }

                    p->ucCurLCDEndPos++;
                }

                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                dw = p->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }
            }
        }

        //+++start+++ added by lgj for Philips 330-2获取外线号码, 2006.03.29
        // else if(pucData[4] == 0x21 && (pucData[6] == 0x0 || pucData[6] == 0x1))  //masked by lgj for Philips 两线呼出LCD无显示的BUG，2006.05.17
        else if (pucData[4] == 0x21 && pucData[7] != 0x0) //added by lgj for Philips 两线呼出LCD无显示的BUG，2006.05.17
        {
            ucLCDLen = pucData[7];

            for (uc = 8; uc < wLen; uc++)
            {
                if (pucData[uc] == 0xa)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '*';
                }
                else if (pucData[uc] == 0xb)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '#';
                }
                else
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0' + pucData[uc];
                }

                p->ucCurLCDEndPos++;
            }

            p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

            dw = p->ucCurLCDEndPos;

            if (NO_EVENT != nEventWorkMode) //显示信息发生变化
            {
                EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
            }
        }

        //+++ end +++ added by lgj for Philips 330-2获取外线号码, 2006.03.29
        else if (pucData[4] == 0x9 && pucData[5] == 0x0 && pucData[6] == 0x30)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Philips 两线*****************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Philips 两线, 2006.03.15

//+++START+++ added by yxh for Alcatel4300, 2005.12.27
/**********************************************************************************************
 ****************************************消息处理部分：ALCATEL4300交换机*******************START
 **********************************************************************************************/
void Alcatel4300CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP p;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        if (p->ucRcvUpCas == 1)
        {
            p->ucRcvUpCas = 0;
            return;
        }

        switch (pucData[0])
        {
        case 0xe2:
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            break;
        case 0xf3:
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            break;
        case 0x78:
            ucKeyValue = 0x30;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xed:
            ucKeyValue = 0x31;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0x6c:
            ucKeyValue = 0x32;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xac:
            ucKeyValue = 0x33;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xf5:
            ucKeyValue = 0x34;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0x74:
            ucKeyValue = 0x35;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xb4:
            ucKeyValue = 0x36;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xe4:
            ucKeyValue = 0x37;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0x65:
            ucKeyValue = 0x38;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xa5:
            ucKeyValue = 0x39;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xf9:
            ucKeyValue = 0x2a;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        case 0xb8:
            ucKeyValue = 0x23;
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            break;
        default:
            ucKeyValue = pucData[0];
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            break;
        }

        p->ucRcvUpCas = 1;

        break;
    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        //if(pucData[0] == 0x0) //masked by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
        if (pucData[0] == 0x19 || pucData[0] == 0x1d) //added by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
        {
            if (p->ucPreCas == 0x72)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
        }

        //+++start+++ added by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
        else if (pucData[0] == 0x13)
        {
            if (p->ucPreCas == 0x70)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
        }

        //+++ end +++ added by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
        else if ((pucData[0] >> 4) == 0x5)
        {
            if (p->ucPreCas == 0x72)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
        }

        //else if(pucData[0] == 0x13 || ((pucData[0]>>4) == 0x3)) //masked by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
        if (pucData[0] == 0x13 || pucData[0] == 0x12 || ((pucData[0] >> 4) == 0x3) || ((pucData[0] >> 4) == 0x2)) //added by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
        {
            if (p->ucPreCas == 0x72)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
        }

        Alcatel4300GetLCDInfo(pCh, wLen, pucData);

        p->ucPreCas = pucData[0];
        break;
    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void Alcatel4300GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    DWORD dw;

    p = &pCh->DTRCOp;

    if (p->ucPreCas == 0x73 && pucData[0] == 0x0)
    {
        memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
        p->ucCurLCDEndPos = 0;
    }

    //if(pucData[0] == 0xc)  //masked by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
    if (pucData[0] == 0xc || pucData[0] == 0x3a) //added by lgj for 泰国4321语音通道不能关闭bug, 2006.08.29
    {
        memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
        p->ucCurLCDEndPos = 0;
    }
    else if (pucData[0] >= 0x30 && pucData[0] <= 0x39)
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = pucData[0];
        p->ucCurLCDEndPos++;
        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }
    else
    {
        return;
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：ALCATEL4300交换机*********************END
 **********************************************************************************************/
//+++ END +++ added by yxh for Alcatel4300, 2005.12.27

//+++START+++ added by lgj for Philips 四线, 2006.04.10
/**********************************************************************************************
 ****************************************消息处理部分：Philips 四线***************************START
 **********************************************************************************************/
void PhilipsD330CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    //PCALL_OP pCallOp; //masked by yxh for DST, 2006.6.15
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  uc;
    DWORD  dw;

    //pCallOp = pCh->pCallOp; //masked by yxh for DST, 2006.6.15
    p = &pCh->DTRCOp;

    //+++START+++ added by yxh for DST, 2006.6.15
    WORD wCallStep;

    if ((pCh->ucDSTRouterFlag&S_CT) == S_CT)
    {
        PCALL_OP pCallOp = pCh->pCallOp;
        wCallStep = pCallOp->wCallStep;
    }
    else
    {
        wCallStep = p->wCallStep;
    }

    //+++ END +++ added by yxh for DST, 2006.6.15

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        //if(wLen == 2 && pucData[0] == 0xff && pucData[1] == 0xff && pCallOp->wCallStep == S_DTRC_ACTIVE) //masked by yxh for DST, 2006.6.15

        if (wLen == 2 && pucData[0] == 0xff && pucData[1] == 0xff && wCallStep == S_DTRC_ACTIVE) //added by yxh for DST, 2006.6.15
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);

            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }

        if (pucData[5] == 0x12)
        {
            if (pucData[8] != 0)
            {
                for (uc = 9; uc < wLen; uc++)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0' + pucData[uc];
                    p->ucCurLCDEndPos++;
                }

                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                dw = p->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }
            }

            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);

            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[5] == 0x13) //免提摘机
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[5] == 0x23 && wLen == 9)
        {
            if (pucData[8] == 0xa)
            {
                ucKeyValue = '*';
            }
            else if (pucData[8] == 0xb)
            {
                ucKeyValue = '#';
            }
            else
            {
                ucKeyValue = '0' + pucData[8];
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 4)
        {
            return;
        }

        if (pucData[5] == 0x20 && (pucData[7] == 0x0 || pucData[7] == 0x1))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            //+++start+++ added by lgj for 巴西 philps,2006.04.27
            // if(pucData[8] != 0x0)  //masked by lgj for 测试bug,2006.04.30

            if (pucData[8] > 0x3) //added by lgj for 测试bug,2006.04.30
            {
                for (uc = 9; uc < wLen; uc++)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0' + pucData[uc];
                    p->ucCurLCDEndPos++;
                }

                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                dw = p->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }
            }

            //+++ end +++ added by lgj for 巴西 philps,2006.04.27
            else if (pucData[12] != 0x0)
            {
                for (uc = 13; uc < wLen; uc++)
                {
                    p->szLCDInfo[p->ucCurLCDEndPos] = '0' + pucData[uc];
                    p->ucCurLCDEndPos++;
                }

                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                dw = p->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }
            }
        }
        else if (pucData[5] == 0x9 && pucData[6] == 0x0 && pucData[7] == 0x30)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            p->ucCurLCDEndPos = 0;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

//+++ END +++ added by lgj for Philips 四线, 2006.04.10
/**********************************************************************************************
 ****************************************消息处理部分：Philips 四线***************************END
 **********************************************************************************************/

//+++start+++ added by lgj for NEC Aspila EX, 2006.04.29
/**********************************************************************************************
 *************************消息处理部分：NEC Aspila EX/IP1WW-12TXH***************************START
 **********************************************************************************************/
//+++start+++ masked by lgj for NEC AspilaEx, 2007.06.26
/*
   void NecIP1WW12TXHCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
   {
   UCHAR  ucData;
   UCHAR  ucKeyValue;
   PDTRC_OP p;

   p = &pCh->DTRCOp;

   switch(ucCmd)
   {
   case SYS_DTRC_CH_STATE:    //线路连接状态变化
   if(wLen < 1)
   {
   return;
   }
   ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态
   switch(ucData)
   {
   case 0:     //板卡与电话机和交换机的连接都正常
   DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
   break;
   case 1:     //板卡与电话机的连接断开
   DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
   break;
   case 3:     //板卡与交换机的连接断开
   DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
   break;
   default:
   break;
   }
   break;
   case SYS_DTRC_CH_UP_CAS:   //上行消息
   if(wLen != 10)  //上行消息的长度固定为10
   {
   return;
   }

   if(pucData[3] == 0x60)  //摘挂机
   {
   if(pucData[4] == 0x71)
   {
   DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
   }
   else if(pucData[4] == 0x70)
   {
   DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
   }
   else
   {
   return;
   }
   }
   else if(pucData[3] == 0x20)  //数字键
   {
   if(pucData[4]>=0x71 && pucData[4]<=0x79)
   {
   ucKeyValue = '0' + (pucData[4]&0xf);
   }
   else if(pucData[4] == 0x7a)
   {
   ucKeyValue = '0';
   }
   else if(pucData[4] == 0x7b)
   {
   ucKeyValue = '*';
   }
   else if(pucData[4] == 0x7c)
   {
   ucKeyValue = '#';
   }
else
{
 return;
}
DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
}
else      //功能键
{
 ucKeyValue = pucData[3] & 0xf0;
 ucKeyValue |= (pucData[4] & 0xf);
 DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
}
break;
case SYS_DTRC_CH_DOWN_CAS:   //下行消息
 if((pucData[8] == 0x53 && pucData[9] == 0x6)
   || (pucData[7] == 0x53 && pucData[8] == 0x6))
{
 DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
}

 if((pucData[7] == 0x23 && pucData[8] == 0xa2)
   || (pucData[8] == 0x23 && pucData[9] == 0xa2)
   || (pucData[4] == 0x51 && pucData[5] == 0x0)
   || (pucData[5] == 0x51 && pucData[6] == 0x0))
{
 DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
}

 if((pucData[3] == 0x50 && pucData[4] == 0x7)
   || (pucData[3] == 0x57 && pucData[4] == 0x7)
   || (pucData[4] == 0x50 && pucData[5] == 0x7)
   || (pucData[4] == 0x57 && pucData[5] == 0x7))
{
 DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
}

 if((pucData[11] == 0x59 && pucData[12] == 0x16 && (pucData[13] == 0xa2 || pucData[13] == 0xa1))
   || (pucData[12] == 0x59 && pucData[13] == 0x16 && (pucData[14] == 0xa2 || pucData[14] == 0xa1))
   || (pucData[13] == 0x59 && pucData[14] == 0x16 && (pucData[15] == 0xa2 || pucData[15] == 0xa1))
   || (pucData[14] == 0x59 && pucData[15] == 0x16 && pucData[16] == 0xa1))
{
 DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
}
else if(pucData[4] == 0x6f && pucData[5] == 0x40)
{
 NecIP1WW12TXHGetLCDInfo(pCh, wLen, pucData);
}
break;
case SYS_DTRC_CH_VOX:    //VOX消息
if(wLen < 1)
{
 return;
}
if(pucData[0] == 0)
{
 DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
}
else if(pucData[0] == 1)
{
 DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
}
else
{
 return;
}
break;
default:
break;
}
return;
}


void NecIP1WW12TXHGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
 PDTRC_OP p;
 WORD w, wPos;
 DWORD dw;

 p = &pCh->DTRCOp;
 w=6;
 wPos=0;
 for(; w<33; w++)
 {
  if(pucData[w]>=0x20 && pucData[w]<=0x80)
  {
   if(w == 22 || w == 23)
   {
    p->szLCDInfo[wPos] = 0x20;
    wPos++;
   }
   else
   {
    p->szLCDInfo[wPos] = pucData[w];
    wPos++;
   }
  }
 }
 p->ucCurLCDEndPos = (UCHAR)wPos;
 p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

 dw = p->ucCurLCDEndPos;
 if(NO_EVENT != nEventWorkMode)  //显示信息发生变化
 {
  EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
 }
}
*/
//+++ end +++ masked by lgj for NEC AspilaEx, 2007.06.26

//+++start+++ masked by xudong for sc-6280, 2011.05.25
/*
//+++start+++ added by lgj for NEC AspilaEx, 2007.06.26
void NecIP1WW12TXHCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    WORD  wSubAudio;
    WORD  wLcdLen;
    UCHAR  ucLineNum;
    UCHAR  ucCurPos;
    wSubAudio = pCh->DTRCOp.wAudioNum;
    PDTRC_OP p;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 10) //上行消息的长度固定为10
        {
            return;
        }

        if (pucData[3] == 0x60) //摘挂机
        {
            if (pucData[4] == 0x71)
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if (pucData[4] == 0x70)
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else
            {
                return;
            }
        }
        else if (pucData[3] == 0x20) //数字键
        {
            if (pucData[4] >= 0x71 && pucData[4] <= 0x79)
            {
                ucKeyValue = '0' + (pucData[4] & 0xf);
            }
            else if (pucData[4] == 0x7a)
            {
                ucKeyValue = '0';
            }
            else if (pucData[4] == 0x7b)
            {
                ucKeyValue = '*';
            }
            else if (pucData[4] == 0x7c)
            {
                ucKeyValue = '#';
            }
            else
            {
                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else      //功能键
        {
            ucKeyValue = pucData[3] & 0xf0;
            ucKeyValue |= (pucData[4] & 0xf);
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 3)
        {
            break;
        }
        else
        {

            for (ucCurPos = 2; ucCurPos < wLen; ucCurPos++)
            {
                ucData = pucData[ucCurPos];

                switch (ucData)
                {
                case 0xa1:
                {
                    wSubAudio = wSubAudio & 0xfc;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xa4:
                case 0xa5:
                {
                    wSubAudio = wSubAudio | 0x3;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xac:
                {
                    wSubAudio = wSubAudio | 0x4;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xad:
                {
                    wSubAudio = wSubAudio & 0xfb;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xa3:
                case 0xae:
                {
                    wSubAudio = wSubAudio | 0x8;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0xaf:
                {
                    wSubAudio = wSubAudio & 0xf7;
                    pCh->DTRCOp.wAudioNum = wSubAudio;
                }

                break;
                case 0x9c:
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }

                break;
                case 0x53:
                {
                    if (pucData[ucCurPos+1] == 0x6)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                        ucCurPos++;
                    }
                }

                break;
                case 0x63:
                case 0x64:
                case 0x67:
                case 0x6f:
                {
                    ucLineNum = pucData[ucCurPos+1] >> 5;

                    if (ucLineNum > 2)
                    {
                        break;
                    }
                    else
                    {
                        wLcdLen = wLen - 2;

                        if (pucData[ucCurPos+1] == 0x0 || pucData[ucCurPos+1] == 0x20 || pucData[ucCurPos+1] == 0x40)
                        {
                            pCh->DTRCOp.szPhoneLcd[ucLineNum].ucWriteCurPos = 0;
                            wLcdLen = 0x10;
                        }
                        else
                        {
                            wLcdLen = 0x8;
                        }

                        if (wLcdLen < (wLen - ucCurPos - 1))
                        {
                            NecGetLCDInfo(&pCh->DTRCOp.szPhoneLcd[ucLineNum], wLcdLen, &pucData[ucCurPos+2]);
                            CombLCDInfo(pCh, 3);
                            ucCurPos = ucCurPos + wLcdLen + 1;
                        }
                    }
                }

                break;
                case 0x72:
                {
                    if (ucCurPos == 3 && pucData[ucCurPos+1] == 0x0 && pucData[ucCurPos+2] == 0x0)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                        ucCurPos = ucCurPos + 2;
                    }
                }

                break;
                default:
                    break;
                }

                if (wSubAudio == 0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void NecIP1WW12TXHGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    WORD w, wPos;
    DWORD dw;

    p = &pCh->DTRCOp;
    w = 6;
    wPos = 0;

    for (; w < 33; w++)
    {
        if (pucData[w] >= 0x20 && pucData[w] <= 0x80)
        {
            if (w == 22 || w == 23)
            {
                p->szLCDInfo[wPos] = 0x20;
                wPos++;
            }
            else
            {
                p->szLCDInfo[wPos] = pucData[w];
                wPos++;
            }
        }
    }

    p->ucCurLCDEndPos = (UCHAR)wPos;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

//+++ end +++ added by lgj for NEC AspilaEx, 2007.06.26
*/
//+++ end +++ masked by xudong for sc-6280, 2011.05.25
/**********************************************************************************************
 *************************消息处理部分：NEC Aspila EX/IP1WW-12TXH*****************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for NEC Aspila EX, 2006.04.29

//+++START+++ added by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29
/**********************************************************************************************
 ***************************消息处理部分：TOSHIBA CTX670+DKT-3020***************************START
 **********************************************************************************************/
void ToshibaCTX670CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP pDTRCOp;

    pDTRCOp = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 2)
        {
            return;
        }

        if (pucData[1] == 0xf)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[1] == 0x7)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }

        switch (pucData[1])
        {
        case 0x18: ucKeyValue = '1'; break;
        case 0x20: ucKeyValue = '2'; break;
        case 0x28: ucKeyValue = '3'; break;
        case 0x19: ucKeyValue = '4'; break;
        case 0x21: ucKeyValue = '5'; break;
        case 0x29: ucKeyValue = '6'; break;
        case 0x1a: ucKeyValue = '7'; break;
        case 0x22: ucKeyValue = '8'; break;
        case 0x2a: ucKeyValue = '9'; break;
        case 0x23: ucKeyValue = '0'; break;
        case 0x1b: ucKeyValue = '*'; break;
        case 0x2b: ucKeyValue = '#'; break;
        default: return;
        }

        DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);

        break;
    case SYS_DTRC_CH_DOWN_CAS:

        //if(wLen == 3 && pucData[0] == 0xa0 && (pucData[1] == 0x1 || pucData[1] == 0x3))

        if (pucData[0] == 0xa0 && (pucData[1] == 0x1 || pucData[1] == 0x3))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[0] == 0xa0 && pucData[1] == 0x0) //通话过程中，被叫先挂有时候先来长度为2的信令
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }
        else if ((wLen == 11) && pucData[0] == 0xc9 && pucData[1] > 0x1)
        {
            ToshibaCTX670GetLCDInfo(pCh, wLen, pucData);
        }
        else if (pucData[0] == 0xc7 && pucData[1] == 0x0)
        {
            memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
            pDTRCOp->ucCurLCDEndPos = 0;
        }
        else if (wLen == 2 && pucData[0] == 0xa0 && pucData[1] == 0x4)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void ToshibaCTX670GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucCurLcdLen;
    UCHAR uc, ucdata;
    DWORD dw;

    p = &pCh->DTRCOp;
    ucCurLcdLen = pucData[1];

    if (ucCurLcdLen > 12)
    {
        return;
    }

    for (uc = 0; uc < ucCurLcdLen; uc++)
    {
        ucdata = pucData[uc+2];

        if ((ucdata > 0x20) && (ucdata < 0x80))
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = ucdata;
            p->ucCurLCDEndPos++;
        }
        else
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
            p->ucCurLCDEndPos++;
        }
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 ****************************消息处理部分：TOSHIBA CTX670+DKT-3020****************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for TOSHIBA CTX670+DKT-3020, 2006.04.29

//+++start+++ added by lgj for Alcatel 4400+4049 new,2006.05.11
/**********************************************************************************************
 ****************************************消息处理部分：ALCATEL4400交换机*******************START
 **********************************************************************************************/
void Alcatel4049CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP p;
    UCHAR  uc2;
    UCHAR  ucCurMsgLen;
    WORD  uc;
    DWORD  dw;
    WORD  wRemainLen;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        //数字键
        if (pucData[0] == 0x05 && pucData[3] == 0x25)
        {
            ucKeyValue = pucData[5];
            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }

        //挂机
        if (pucData[0] == 0x05 && pucData[3] == 0x20 && pucData[5] == 0x15)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }

        //摘机
        if (pucData[0] == 0x05 && pucData[3] == 0x0b && pucData[4] == 0x02)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }

        //功能键
        /*if()
          {
          ucKeyValue = pucData[0];
          DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
          }
          */
        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        wRemainLen = wLen - 4;

        pucData  = pucData + 4;

        while (wRemainLen > 0)
        {
            ucCurMsgLen = pucData[0];

            if (ucCurMsgLen > wRemainLen)
            {
                break;
            }

            wRemainLen = wRemainLen - ucCurMsgLen - 1;

            pucData = pucData + 1;

            if (ucCurMsgLen == 3 && pucData[0] == 0x21)
            {
                if (pucData[1] == 0x01 && pucData[2] == 0x1d)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                }
                else if (pucData[1] == 0x00 && pucData[2] == 0x1d)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
                else if (pucData[1] == 0x01 && pucData[2] == 0x17)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else if (pucData[1] == 0x00 && pucData[2] == 0x17)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }

                pucData = pucData + 3;
            }

            //6 50  2  0  2  1  5
            else if (ucCurMsgLen == 6 && pucData[0] == 0x50 && pucData[4] == 0x01 && pucData[5] == 0x05)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                pucData = pucData + 6;
            }

            //4 50  3  1  5
            else if (ucCurMsgLen == 4 && pucData[0] == 0x50 && pucData[2] == 0x01 && pucData[3] == 0x05)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);

                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                p->ucCurLCDEndPos = 0;

                pucData = pucData + 4;
            }

            //5 29  6  0  0  1
            else if (ucCurMsgLen == 5 && pucData[0] == 0x29 && pucData[2] == 0x00 && pucData[3] == 0x00)
            {
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                p->ucCurLCDEndPos = 0;

                pucData = pucData + 5;
            }

            //f 53 1e  4  5  0  0  0  7 31 2e 20 33 31 31 31
            else if ((pucData[0] == 0x53 && pucData[1] == 0x1e && pucData[2] == 0x4 && pucData[3] == 0x5)
                     || (pucData[0] == 0x53 && pucData[1] == 0x1d && pucData[2] == 0x3 && pucData[3] == 0x6)
                     || (pucData[0] == 0x53 && pucData[1] == 0x4 && pucData[2] == 0x5 && pucData[3] == 0xe))
            {
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                p->ucCurLCDEndPos = 0;

                pucData = pucData + 5;

                for (uc = 5; uc < ucCurMsgLen; uc++)
                {
                    if (pucData[0] != 0x0)
                    {
                        uc2 = pucData[0];

                        if ((uc2 > 0x20) && (uc2 < 0x80))
                        {
                            p->szLCDInfo[p->ucCurLCDEndPos] = uc2;
                            p->ucCurLCDEndPos++;
                        }
                        else
                        {
                            p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
                            p->ucCurLCDEndPos++;
                        }
                    }

                    pucData++;
                }

                p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

                dw = p->ucCurLCDEndPos;

                if (NO_EVENT != nEventWorkMode) //显示信息发生变化
                {
                    EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
                }
            }
            else
            {
                pucData = pucData + ucCurMsgLen;
            }

        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

/**********************************************************************************************
 *************************************消息处理部分：ALCATEL4400+4049交换机*********************END
 **********************************************************************************************/
//+++ end +++ added by lgj for Alcatel 4400+4049 new,2006.05.11

//+++start+++ added by lgj for HARRIS2B, 2006.05.12
/**********************************************************************************************
 ***********************************消息处理部分：HARRIS2B**********************************START
 **********************************************************************************************/
void Harris2BCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息
        break;
    case SYS_DTRC_CH_DOWN_CAS:   //下行消息
        break;
    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

/**********************************************************************************************
 *************************************消息处理部分：HARRIS2B********************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for HARRIS2B, 2006.05.12

//+++start+++ added by lgj for HARRIS H-2020, 2006.06.29
/**********************************************************************************************
 **************************消息处理部分：HARRIS H-2020 + PC话务台**************************START
 **********************************************************************************************/
void HarrisOptic1CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP p;
    PCALL_OP pCALLOp = pCh->pCallOp;

    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 1)
        {
            return;
        }

        switch (pucData[0])
        {
        case 0x91: ucKeyValue = '0'; break;
        case 0x87: ucKeyValue = '1'; break;
        case 0x88: ucKeyValue = '2'; break;
        case 0x89: ucKeyValue = '3'; break;
        case 0x8a: ucKeyValue = '4'; break;
        case 0x8b: ucKeyValue = '5'; break;
        case 0x8c: ucKeyValue = '6'; break;
        case 0x8d: ucKeyValue = '7'; break;
        case 0x8e: ucKeyValue = '8'; break;
        case 0x8f: ucKeyValue = '9'; break;
        case 0x90: ucKeyValue = '*'; break;
        case 0x92: ucKeyValue = '#'; break;
        default:

            if (pucData[0] == 0x85)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
                p->ucCurLCDEndPos = 0;
            }

            ucKeyValue = pucData[0];

            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            return;
        }

        DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);

        break;
    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 3)
        {
            return;
        }

        if (pucData[1] == 0x36 && pucData[2] == 0x20)
        {
            if (wLen == 32)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
                p->ucCurLCDEndPos = 0;
                HarrisOptic1GetLCDInfo(pCh, wLen, pucData);
            }
            else if (wLen == 58 || wLen == 70)
            {
                HarrisOptic1GetLCDInfo(pCh, wLen, pucData);
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
                p->ucCurLCDEndPos = 0;
            }
            else if (wLen == 4)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);

                if (pCALLOp->wCallStep != S_CALL_RINGING)
                {
                    memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
                    p->ucCurLCDEndPos = 0;
                }
            }
        }

        if (wLen == 4)
        {
            if (pucData[1] == 0x18 && pucData[2] == 0x14)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
                p->ucCurLCDEndPos = 0;
            }
            else if (pucData[1] == 0x37 && pucData[2] == 0x21)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }

        }

        if (wLen == 58 && pucData[1] == 0x37 && pucData[2] == 0x21)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            HarrisOptic1GetLCDInfo(pCh, wLen, pucData);
        }
        else if (wLen == 56 && pucData[1] == 0x35 && pucData[2] == 0x22)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            HarrisOptic1GetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void HarrisOptic1GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    DWORD dw;
    WORD  wRemainLen;
    UCHAR uc1, uc2;
    PCALL_OP p1 = pCh->pCallOp;

    p = &pCh->DTRCOp;

    if (wLen == 32 || (wLen == 56 && p1->wCallStep == S_CALL_RINGING))
    {
        wRemainLen = wLen - 23;
        pucData = pucData + 23;
    }
    else if (wLen == 58)
    {
        if (p1->wCallStep == S_CALL_RINGING)
        {
            wRemainLen = wLen - 23;
            pucData = pucData + 23;
        }
        else
        {
            wRemainLen = wLen - 48;
            pucData = pucData + 44;
        }
    }
    else if (wLen == 70)
    {
        wRemainLen = wLen - 60;
        pucData = pucData + 44;
    }
    else
    {
        return;
    }


    while (wRemainLen > 0)
    {
        if (pucData[0] == 0x0)
        {
            pucData++;
            wRemainLen--;
        }
        else if (pucData[0] == 0x30 || pucData[0] == 0xc9) //0x30作为接受号码结束标志
        {
            return;
        }
        else
        {
            uc1 = 0x0;
            uc2 = 0x0;

            uc1 = pucData[0] >> 4;

            if (uc1 == 0xa)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = '0';
                p->ucCurLCDEndPos++;
            }
            else if (uc1 >= 0x1 && uc1 <= 0x9)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = '0' + uc1;
                p->ucCurLCDEndPos++;
            }

            uc2 = pucData[0] & 0x0f;

            if (uc2 == 0xa)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = '0';
                p->ucCurLCDEndPos++;
            }
            else if (uc2 >= 0x1 && uc2 <= 0x9)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = '0' + uc2;
                p->ucCurLCDEndPos++;
            }

            pucData++;

            wRemainLen--;
        }
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;

    p->ucCurLCDEndPos++;
    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 **************************消息处理部分：HARRIS H-2020 + PC话务台****************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for HARRIS H-2020, 2006.06.29

//+++ START +++  added by lgj for Alcatel OXE+4011 new,2006.06.29
/**********************************************************************************************
 ********************************消息处理部分：Alcatel OXE+4011*****************************START
 **********************************************************************************************/
void Alcatel4011CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucCurMsgLen;
    WORD  wRemainLen;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (pucData[0] == 0x1 && wLen == 1)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[0] == 0x2 && wLen == 1)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }
        else if (pucData[0] == 0x3 && wLen == 2)
        {
            if (pucData[1] >= 0 && pucData[1] <= 9)
            {
                ucKeyValue = 0x30 + pucData[1];
            }
            else if (pucData[1] == 0xa)
            {
                ucKeyValue = '*';
            }
            else if (pucData[1] == 0xb)
            {
                ucKeyValue = '#';
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[0] == 0x20 && wLen == 2)
        {
            ucKeyValue = pucData[1];
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        wRemainLen = wLen;

        if (pucData[0] == 0xb)
        {
            wRemainLen--;
            pucData++;

            while (wRemainLen > 0)
            {
                ucCurMsgLen = *pucData;  //拆分后每条短消息第一个字节为长度

                if (ucCurMsgLen > wRemainLen)
                {
                    break;
                }

                wRemainLen = wRemainLen - ucCurMsgLen - 1;

                pucData++;

                if (ucCurMsgLen == 3 && pucData[0] == 0x35)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    pucData = pucData + 3;
                }
                else if (ucCurMsgLen == 2 && pucData[0] == 0x3f && (pucData[1] == 0x1 || pucData[1] == 0x0)) //added by lgj for 美国alcatel4019, 2006.06.12
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    pucData = pucData + 2;
                }
                else if (ucCurMsgLen == 2 && pucData[0] == 0x29 && pucData[1] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                    pucData = pucData + 2;
                }
                else if (ucCurMsgLen == 5 && pucData[0] == 0x29)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    pucData = pucData + 5;
                }
                else if (pucData[0] == 0x27)
                {
                    Alcatel4011GetLCDInfo(pCh, ucCurMsgLen, pucData);
                    pucData = pucData + ucCurMsgLen;
                }
                else
                {
                    pucData = pucData + ucCurMsgLen;
                }
            }
        }
        else
        {
            return;
        }

        /*
           else if(pucData[0] == 0x27 && wLen != 4)
           {
           Alcatel4011GetLCDInfo(pCh, wLen, pucData);
           }
           */
        break;

    case SYS_DTRC_CH_VOX:    //VOX消息
        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void Alcatel4011GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{

    PDTRC_OP pDTRCOp;
    UCHAR uc;
    DWORD dw;

    pDTRCOp = &pCh->DTRCOp;

    memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
    pDTRCOp->ucCurLCDEndPos = 0;

    for (uc = 2; uc < wLen; uc++)
    {
        if (pucData[uc] >= 0x20 && pucData[uc] <= 0x80)
        {
            pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc];
            pDTRCOp->ucCurLCDEndPos++;
        }
        else
        {
            pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;
            pDTRCOp->ucCurLCDEndPos++;
        }

    }

    pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

    dw = pDTRCOp->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;

}

/**********************************************************************************************
 *********************************消息处理部分：Alcatel OXE+4011*****************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Alcatel OXE+4011 new,2006.06.29

//+++START+++ added by lgj for Panasonic KXTDA100+KXT7433 new,2006.06.29
/**********************************************************************************************
 *****************************消息处理部分：PanasonicKXTDA100+KXT7433************************START
 **********************************************************************************************/
void Panasonic7433CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp  = &pCh->DTRCOp;
    PCALL_OP pCallOp = pCh->pCallOp;
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  uc;
    UCHAR  ucLampState;
    BOOL  bOpenFalg;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        //if(wLen == 6 && pucData[0] == 0x1) //masked by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06

        if ((wLen == 6 || wLen == 8) && pucData[0] == 0x1) //added by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
        {
            switch (pucData[1])
            {
            case 0x1a: ucKeyValue = '0'; break;
            case 0x11: ucKeyValue = '1'; break;
            case 0x12: ucKeyValue = '2'; break;
            case 0x13: ucKeyValue = '3'; break;
            case 0x14: ucKeyValue = '4'; break;
            case 0x15: ucKeyValue = '5'; break;
            case 0x16: ucKeyValue = '6'; break;
            case 0x17: ucKeyValue = '7'; break;
            case 0x18: ucKeyValue = '8'; break;
            case 0x19: ucKeyValue = '9'; break;
            case 0x1b: ucKeyValue = '*'; break;
            case 0x1c: ucKeyValue = '#'; break;
            default:

                if (pucData[1] != 0x0)
                {
                    ucKeyValue = pucData[1];
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
                }
                else
                {
                    if (pucData[2] == 0xa0)
                    {
                        DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
                    }
                    else if (pucData[2] == 0xa2)
                    {
                        DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
                    }
                }

                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (pucData[0] < 0x4)
        {
            bOpenFalg = FALSE;
            //for(uc=1; uc<9; uc++)  //masked by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06

            for (uc = 1; uc < 8; uc++)  //added by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
            {
                ucLampState = 0x0;
                ucLampState = pucData[uc] & 0xf0;

                if (ucLampState == 0x10)
                {
                    if (pCallOp->wCallStep != S_DTRC_ACTIVE)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    }

                    bOpenFalg = TRUE;
                }
                else if (ucLampState == 0x40)
                {
                    if (pCallOp->wCallStep != S_CALL_RINGING)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    }

                    bOpenFalg = TRUE;
                }
                else if (ucLampState == 0x30)
                {
                    bOpenFalg = TRUE;
                }

                ucLampState = 0x0;

                ucLampState = pucData[uc] & 0x0f;
                //if(ucLampState == 0x1) //masked by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06

                if (ucLampState == 0x1 && (uc == 1 || uc == 2)) //added by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
                {
                    if (pCallOp->wCallStep != S_DTRC_ACTIVE)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    }

                    bOpenFalg = TRUE;
                }
                else if (ucLampState == 0x4)
                {
                    //+++start+++ masked by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
                    /*
                       if(pCallOp->wCallStep != S_CALL_RINGING)
                       {
                       DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                       }
                       */
                    //+++ end +++ masked by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
                    bOpenFalg = TRUE;
                }
                else if (ucLampState == 0x3)
                {
                    bOpenFalg = TRUE;
                }
            }

            if (!bOpenFalg)
            {
                if (pCallOp->wCallStep == S_DTRC_ACTIVE)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else if (pCallOp->wCallStep == S_CALL_RINGING)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
            }
        }

        //else if(pucData[0] == 0x20 || pucData[0] == 0x21) //masked by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
        else if (pucData[0] == 0x20 || pucData[0] == 0x21 || pucData[0] == 0x10) //added by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
        {
            Panasonic7433GetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void Panasonic7433GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucPos;
    UCHAR uc;
    DWORD dw;

    p = &pCh->DTRCOp;

    //+++start+++ added by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06

    if (pucData[0] == 0x10)
    {
        if (pucData[1] == 0xf && pucData[2] != 0x5)
        {
            ucPos = (pucData[2] - 1) * 4;

            for (uc = 0; uc < 4; uc++)
            {
                p->szLCDInfo[ucPos] = pucData[uc+3];
                ucPos++;
                p->ucCurLCDEndPos++;
            }
        }
        else
        {
            return;
        }
    }
    else
    {
        //+++ end +++ added by lgj for Panasonic 1231交换机KXT7433话机挂机后通道状态为ACTIVE的BUG, 2006.11.06
        switch (pucData[1])
        {
        case 0xf: ucPos = 0;  break;
        case 0x9: ucPos = 6;  break;
        case 0x3: ucPos = 12;  break;
        case 0x2f: ucPos = 18;  break;
        case 0x29: ucPos = 24;  break;
        case 0x23: ucPos = 30;  break;
        case 0x4f: ucPos = 36;  break;
        case 0x49: ucPos = 42;  break;
        case 0x43: ucPos = 48;  break;
        default:
            break;
        }

        for (uc = 2; uc < 8; uc++)
        {
            if (pucData[uc] > 0x20 && pucData[uc] < 0x80)
            {
                p->szLCDInfo[ucPos] = pucData[uc];
                ucPos++;
            }
            else
            {
                p->szLCDInfo[ucPos] = 0x20;
                ucPos++;
            }

        }

        for (uc = 0; uc < 55; uc++)
        {
            if (p->szLCDInfo[uc] == 0)
            {
                p->szLCDInfo[uc] = 0x20;
            }
        }

        p->ucCurLCDEndPos = 55;

        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 *****************************消息处理部分：KXTDA100+KXT7433交换机**************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Panasonic KXTDA100+KXT7433 new,2006.06.29

//+++START+++ added by lgj for Iswtsu, 2006.06.29
/**********************************************************************************************
 ****************************************消息处理部分：Iswtsu***************************START
 **********************************************************************************************/
void IwatsuCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    PCALL_OP pCallOp;
    UCHAR  ucData;
    UCHAR  ucKeyValue;


    pCallOp = pCh->pCallOp;
    p = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 17)
        {
            return;
        }

        if (pucData[4] == 0x1)
        {
            switch (pucData[8])
            {
            case 0xa: ucKeyValue = '0'; break;
            case 0x1: ucKeyValue = '1'; break;
            case 0x2: ucKeyValue = '2'; break;
            case 0x3: ucKeyValue = '3'; break;
            case 0x4: ucKeyValue = '4'; break;
            case 0x5: ucKeyValue = '5'; break;
            case 0x6: ucKeyValue = '6'; break;
            case 0x7: ucKeyValue = '7'; break;
            case 0x8: ucKeyValue = '8'; break;
            case 0x9: ucKeyValue = '9'; break;
            case 0xb: ucKeyValue = '*'; break;
            case 0xc: ucKeyValue = '#'; break;
            default:

                if ((pucData[8] > 0x28 && pucData[8] < 0x35) || (pucData[8] > 0x40 && pucData[8] < 0x59))
                {
                    ucKeyValue = pucData[8];
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
                }

                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[4] == 0x5)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[4] == 0x4)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息
        //+++start+++ added by lgj for 斯年程序死机bug,2006.08.29

        if (wLen < 1)
        {
            return;
        }

        //+++ end +++ added by lgj for 斯年程序死机bug,2006.08.29

        if (pucData[0] == 0xc8 || pucData[0] == 0xc4)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[0] == 0xe4)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
        }

        //else if(pucData[0] == 0xc0 && wLen == 1) //masked by lgj for 斯年程序死机bug,2006.08.29
        else if ((pucData[0] == 0xc0 && wLen == 1) || (pucData[0] == 0xc0 && pucData[1] == 0x20 && wLen == 2)) //added by lgj for 斯年程序死机bug,2006.08.29
        {
            if (pCallOp->wCallStep == S_CALL_RINGING)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                p->ucCurLCDEndPos = 0;
            }
            else if (pCallOp->wCallStep == S_DTRC_ACTIVE)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
                p->ucCurLCDEndPos = 0;
            }
        }
        else if (pucData[1] > 0x6 && pucData[1] < 0xb && wLen == 7)
        {
            IwatsuGetLCDInfo(pCh, wLen, pucData);
        }

        if (wLen == 3)
        {
            IwatsuGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void IwatsuGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR uc, uc1, uc2, ucPos;
    DWORD dw;

    p = &pCh->DTRCOp;
    uc2 = p->ucCurLCDEndPos;

    if (pucData[1] == 0x7)
    {
        p->bRcvLCD = TRUE;
        ucPos = 0;
    }
    else if (pucData[1] == 0x8)
    {
        ucPos = 4;
    }
    else if (pucData[1] == 0x9)
    {
        ucPos = 8;
    }
    else if (pucData[1] == 0xa)
    {
        ucPos = 12;
        //+++start+++ masked by lgj for 斯年程序死机bug,2006.08.29
        /*
           p->szLCDInfo[uc2] = pucData[5];
           uc2++;
           */
        //+++ end +++ masked by lgj for 斯年程序死机bug,2006.08.29
    }

    if (p->bRcvLCD && wLen == 7)
    {
        p->ucCurLCDEndPos = 16;

        for (uc = 2; uc < 6; uc++)
        {
            uc1 = pucData[uc];

            if ((uc1 > 0x20) && (uc1 < 0x80))
            {
                p->szLCDInfo[ucPos] = uc1;
                ucPos++;
            }
            else
            {
                p->szLCDInfo[ucPos] = 0x20;
                ucPos++;
            }
        }
    }

    if (pucData[1] == 0xa)
    {
        p->bRcvLCD = FALSE;
    }

    if (wLen == 3)
    {
        uc1 = pucData[2];

        if ((uc1 > 0x20) && (uc1 < 0x80))
        {
            p->szLCDInfo[uc2] = uc1;
            uc2++;
        }
        else
        {
            p->szLCDInfo[uc2] = 0x20;
            uc2++;
        }
    }

    if (uc2 > (p->ucCurLCDEndPos))
    {
        p->ucCurLCDEndPos = uc2;
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 ****************************************消息处理部分：Iswtsu********************************END
 **********************************************************************************************/
//+++ END +++ added by lgj for Iswtsu, 2006.06.29

//+++start+++ added by lgj for Tecom,2006.06.29
/**********************************************************************************************
 ***********************************消息处理部分：TECOM**********************************START
 **********************************************************************************************/
void TecomCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];
    UCHAR  ucLcdPos;
    PDTRC_OP pDTRCOp;

    pDTRCOp = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 1)
        {
            return;
        }

        if (pucData[0] == 0x42)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[0] == 0x41)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }
        else
        {
            switch (pucData[0])
            {
            case 0x9a: ucKeyValue = '0'; break;
            case 0x11: ucKeyValue = '1'; break;
            case 0x12: ucKeyValue = '2'; break;
            case 0x93: ucKeyValue = '3'; break;
            case 0x14: ucKeyValue = '4'; break;
            case 0x95: ucKeyValue = '5'; break;
            case 0x96: ucKeyValue = '6'; break;
            case 0x17: ucKeyValue = '7'; break;
            case 0x18: ucKeyValue = '8'; break;
            case 0x99: ucKeyValue = '9'; break;
            case 0x1b: ucKeyValue = '*'; break;
            case 0x9c: ucKeyValue = '#'; break;
            default:

                if (pucData[0] != 0x77 && pucData[0] != 0x0a)
                {
                    ucKeyValue = pucData[0];
                    DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
                }

                return;
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen != 1 && wLen != 2)
        {
            return;
        }

        if (wLen == 1 && pucData[0] == 0x0)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }

        if (pucData[0] == 0x8a && (pucData[1] == 0x31 || pucData[1] == 0x51))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
        }
        else if (pucData[0] == 0x88 && pucData[1] == 0x0)
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            pDTRCOp->bRcvLCD = FALSE;
        }
        else if (pucData[0] == 0x90)
        {
            if (pucData[1] == 0x4 || pucData[1] == 0x2)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
        }
        else if ((pucData[0] == 0x2 || pucData[0] == 0x3 || pucData[0] == 0x4) && (pucData[1] > 0x0 && pucData[1] < 0x7))
        {
            ucLEDData[0] = pucData[0];
            ucLEDData[1] = pucData[1];
            DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
        }
        else
        {
            if (pucData[1] == 0x80)
            {
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[0];
                pDTRCOp->ucCurLCDEndPos++;
                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

                if (pDTRCOp->bRcvLCD)
                {
                    pDTRCOp->bRcvLCD = FALSE;
                    return;
                }
            }
            else if (pucData[0] == 0x80)
            {
                if (pDTRCOp->bRcvLCD)
                {
                    pDTRCOp->bRcvLCD = FALSE;
                    return;
                }
            }
            else if ((pucData[0] >= 0x40 && pucData[0] <= 0x5f) && pucData[1] == 0xc0)
            {
                ucLcdPos = pucData[0] - 0x40;

                for (; pDTRCOp->ucCurLCDEndPos < ucLcdPos; pDTRCOp->ucCurLCDEndPos++)
                {
                    pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = 0x20;
                }

                pDTRCOp->ucCurLCDEndPos = ucLcdPos;

                pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';


                if (!pDTRCOp->bRcvLCD)
                {
                    pDTRCOp->bRcvLCD = TRUE;
                    return;
                }
            }

            if (pDTRCOp->bRcvLCD)
            {
                TecomGetLCDInfo(pCh, wLen, pucData);
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

void TecomGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR uc, ucdata;
    DWORD dw;

    p = &pCh->DTRCOp;

    for (uc = 0; uc < 2; uc++)
    {
        ucdata = pucData[uc];

        if ((ucdata > 0x20) && (ucdata < 0x80))
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = ucdata;
            p->ucCurLCDEndPos++;
        }
        else
        {
            p->szLCDInfo[p->ucCurLCDEndPos] = 0x20;
            p->ucCurLCDEndPos++;
        }
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 *************************************消息处理部分：TECOM********************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for Tecom,2006.06.29

//+++start+++ added by lgj for MD110+4224, 2006.08.30
void EricssonMD110P4224CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 2)
        {
            return;
        }

        if (pucData[0] == 0x4)
        {
            if (pucData[1] <= 0x0b)
            {
                if (pucData[1] <= 0x09)  //0-9
                {
                    ucKeyValue = '0' + pucData[1];
                }
                else if (pucData[1] == 0x0a) //*
                {
                    ucKeyValue = '*';
                }
                else if (pucData[1] == 0x0b) //#
                {
                    ucKeyValue = '#';
                }
                else
                {
                    return;
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
        }
        else if (pucData[0] == 0x02)
        {
            ucKeyValue = pucData[1];  //键值
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        if (wLen == 2)
        {
            if (pucData[0] == 0x8b || pucData[0] == 0x89 || pucData[0] == 0x8a || pucData[0] == 0x88)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
        }
        else if (wLen == 5)
        {
            if (pucData[0] == 0x91 && pucData[1] == 0xb && pucData[2] == 0x90 && pucData[3] == 0x17)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else if (pucData[0] == 0x86 && pucData[1] == 0x0 && pucData[2] == 0x9a && pucData[3] == 0x80)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }
        }
        else if (wLen == 3)
        {
            if (pucData[0] == 0x90 && pucData[1] == 0xb)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }
        }
        else if (wLen == 13)
        {
            if (pucData[0] == 0x86 && pucData[1] == 0x1 && pucData[2] == 0x86 && pucData[3] == 0x21)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
        }
        else if (pucData[0] == 0x95 || pucData[0] == 0xae)
        {
            //LCD
            EricssonMD110P4224GetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void EricssonMD110P4224GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    UCHAR uc;
    DWORD dw;

    if (wLen < 3)
    {
        return;
    }


    if (pucData[0] == 0x95 && pucData[1] == 0x44)
    {
        memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDTRCOp->ucCurLCDEndPos = 0;

        for (uc = 2; uc < (wLen - 1); uc++)
        {
            pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc];
            pDTRCOp->ucCurLCDEndPos++;
        }
    }
    else if (pucData[0] == 0xae && pucData[1] == 0x2 && pucData[2] == 0x0)
    {
        memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        pDTRCOp->ucCurLCDEndPos = 0;

        for (uc = 4; uc < (wLen - 1); uc++)
        {
            pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc];
            pDTRCOp->ucCurLCDEndPos++;
        }
    }
    else
    {
        return;
    }

    pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

    pDTRCOp->ucCurLCDEndPos++;

    dw = pDTRCOp->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

//+++ end +++ added by lgj for MD110+4224, 2006.08.30

//+++start+++ added by lgj for ISDN,2006.11.06
/**********************************************************************************************
 *************************************消息处理部分：ISDN***********************************START
 **********************************************************************************************/
void IsdnCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    WORD  wRemainMsgLen;
    BOOL  bAnalyse;
    WORD  wdCurMsgLen;
    UCHAR  ucKeyValue;
    UCHAR  ucLcdLen;
    PCALL_OP pCallOp = pCh->pCallOp;
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息
    case SYS_DTRC_CH_DOWN_CAS:   //下行消息
        wRemainMsgLen = wLen - 2;
        bAnalyse = FALSE;

        while (wRemainMsgLen > 0)
        {
            if ((pucData[0] == 0x8 && pucData[1] == 0x1) || bAnalyse)
            {
                bAnalyse = TRUE;

                if (wRemainMsgLen > wLen)
                {
                    break;
                }

                switch (pucData[0])
                {
                case 0x8:

                    if (pucData[3] == 0x5)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                    }
                    else if (pucData[3] == 0xd)
                    {
                        memset(pDTRCOp->szDKeyInfo, 0, sizeof(char) * MAX_DKEY_LEN); //清空拨号键缓冲
                        pDTRCOp->ucCurDKeyEndPos = 0;
                    }
                    else if (pucData[3] == 0x7) //连接
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                    }
                    else if ((pucData[3] == 0x45 || pucData[3] == 0x4d || pucData[3] == 0x5a) && wLen != 14)
                    {
                        if (pCallOp->wCallStep == S_CALL_RINGING)
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                        }
                        else if (pCallOp->wCallStep == S_DTRC_ACTIVE)
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                        }

                        //+++start+++ added by lgj for 北京强讯, 2007.06.25
                        pDTRCOp->nInitiator = 0;

                        pDTRCOp->ucInitiatorNum = 0;

                        //+++ end +++ added by lgj for 北京强讯, 2007.06.25

                        memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲

                        pDTRCOp->ucCurLCDEndPos = 0;
                    }

                    break;

                case 0xa1:
                case 0x18:
                    break;
                case 0x6c:  //主叫号码
                    ucLcdLen = pucData[1];
                    IsdnGetLCDInfo(pCh, ucLcdLen, pucData);
                    break;
                case 0x70:  //被叫号码

                    if (pucData[1] == 0x2)
                    {
                        ucKeyValue = pucData[3];
                        DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
                        ucLcdLen = pucData[1];
                        IsdnGetLCDInfo(pCh, ucLcdLen, pucData);
                    }

                    break;

                default:
                    break;
                }

                if (pucData[0] != 0x8)
                {
                    wdCurMsgLen = pucData[1];
                    wRemainMsgLen = wRemainMsgLen - wdCurMsgLen - 2;
                    pucData = pucData + wdCurMsgLen + 2;
                }
                else
                {
                    wRemainMsgLen = wRemainMsgLen - 4;
                    pucData = pucData + 4;
                }
            }
            else
            {
                wRemainMsgLen--;
                pucData++;
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

void IsdnGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP  p;
    DWORD  dw;
    UCHAR  uc;

    p = &pCh->DTRCOp;

    if (pucData[0] == 0x6c)
    {
        uc = 2;
    }
    else if (pucData[0] == 0x70)
    {
        uc = 1;
    }

    for (; uc < wLen; uc++)
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = pucData[uc+2];
        p->ucCurLCDEndPos++;
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

/**********************************************************************************************
 *************************************消息处理部分：ISDN*************************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for ISDN,2006.11.06

//+++start+++ added by lgj for Samsung,2006.11.06
/**********************************************************************************************
 ***********************************消息处理部分：Samsung**********************************START
 **********************************************************************************************/
void SamSungCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP pDTRCOp;

    pDTRCOp = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 1)
        {
            return;
        }
        else
        {
            if (pucData[0] >= 0xb0 && pucData[0] <= 0xbb)
            {
                ucKeyValue = pucData[0] & 0xf;

                if (ucKeyValue == 0xa)
                {
                    ucKeyValue = '*';
                }
                else if (ucKeyValue == 0xb)
                {
                    ucKeyValue = '#';
                }
                else
                {
                    ucKeyValue = ucKeyValue + '0';
                }

                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[0] == 0x8b)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else
            {
                return;
            }
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen == 2)
        {
            if ((pucData[0] == 0x81 && pucData[1] == 0xaf) || (pucData[0] == 0x8a && pucData[1] == 0xbb) || (pucData[0] == 0x89 && pucData[1] == 0x95))
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
            }
            else if ((pucData[0] == 0x80 && (pucData[1] == 0xaf || pucData[1] == 0xdf || pucData[1] == 0x90)) || (pucData[0] == 0x8a && pucData[1] == 0xba))
            {
                pDTRCOp->ucRcvLCDMode = 0;
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
            }
            else if (pucData[0] == 0x80 && (pucData[1] == 0xa4 || pucData[1] == 0x98 || pucData[1] == 0x90))
            {
                pDTRCOp->ucRcvLCDMode = 0;
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }
            else if (pucData[0] == 0x85 && (pucData[1] == 0xc0 || pucData[1] == 0xd4))
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
            else if ((pucData[0] == 0x8e && pucData[1] == 0x81) || (pucData[0] == 0x8f && pucData[1] == 0x80))
            {
                pDTRCOp->ucRcvLCDMode = 1;
            }
            else if (pucData[0] == 0x8f && pucData[1] == 0xc0)
            {
                pDTRCOp->ucRcvLCDMode = 2;
            }
            else
            {
                return;
            }
        }

        if (pucData[0] == 0x8c)
        {
            SamSungGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

void SamSungGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR uc, ucdata, ucStart;
    DWORD dw;

    p = &pCh->DTRCOp;

    if (p->ucRcvLCDMode == 1)
    {
        memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
        p->ucCurLCDEndPos = 0;
        p->ucRcvLCDMode = 3;
    }
    else if (p->ucRcvLCDMode == 2)
    {
        p->ucCurLCDEndPos = 16;
        p->ucRcvLCDMode = 3;
    }
    else if (p->ucRcvLCDMode == 0)
    {
        return;
    }

    ucStart = p->ucCurLCDEndPos;

    for (uc = 1; uc < wLen; uc++)
    {
        ucdata = pucData[uc] & 0x7f;

        if ((ucdata > 0x20) && (ucdata < 0x80))
        {
            p->szLCDInfo[ucStart] = ucdata;
            ucStart++;
        }
        else
        {
            p->szLCDInfo[ucStart] = 0x20;
            ucStart++;
        }
    }

    if (ucStart > 16)
    {
        for (uc = 0; uc < 16; uc++)
        {
            if (p->szLCDInfo[uc] == 0x0)
            {
                p->szLCDInfo[uc] = 0x20;
            }
        }
    }

    p->ucCurLCDEndPos = ucStart;

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 *************************************消息处理部分：Samsung********************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for Samsung,2006.11.06

//+++start+++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06
void MeridianACDGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR ucStart, ucData;
    DWORD dw;

    p = &pCh->DTRCOp;

    if (pucData[0] == 0x42)
    {
        if (pucData[3] == 0x0)
        {
            memset(p->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
            p->ucCurLCDEndPos = 0;
        }

        ucStart = 5;
    }
    else
    {
        ucStart = 1;
    }

    while (ucStart < wLen)
    {
        ucData = pucData[ucStart++];

        if (ucData > 0x20 && ucData < 0x80)
        {
            p->szLCDInfo[p->ucCurLCDEndPos++] = ucData;
        }
        else
        {
            p->szLCDInfo[p->ucCurLCDEndPos++] = 0x20;
        }
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    if (p->ucCurLCDEndPos > MAX_LCD_LEN)
    {
        p->ucCurLCDEndPos = MAX_LCD_LEN - 1;
        p->szLCDInfo[p->ucCurLCDEndPos] = '\0';
    }

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return;
}

//+++ end +++ added by lgj for 新加坡M3905 M3904获取显示消息bug,2006.11.06

//+++start+++ added by lgj for MD110+4223解析显示消息BUG, 2006.11.06
void Ericsson4223GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    UCHAR uc;
    DWORD dw;
    PUCHAR pucStart;

    p = &pCh->DTRCOp;

    pucStart = pucData + 7;  //字符位置
    memset(p->szLCDInfo, 0x0, sizeof(char) * MAX_LCD_LEN);  //清空显示信息缓冲
    p->ucCurLCDEndPos = 0;

    for (uc = 0; uc < wLen - 8; uc++)
    {
        p->szLCDInfo[p->ucCurLCDEndPos] = pucStart[uc];
        p->ucCurLCDEndPos++;
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    p->ucCurLCDEndPos++;

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

//+++ end +++ added by lgj for MD110+4223解析显示消息BUG, 2006.11.06

//+++start+++ added by lgj for NorStar,2006.11.06
/**********************************************************************************************
 ***********************************消息处理部分：NorStar**********************************START
 **********************************************************************************************/
void NorStarCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    PDTRC_OP pDTRCOp;

    pDTRCOp = &pCh->DTRCOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen != 1)
        {
            return;
        }

        if (pucData[0] == 0xcd)
        {
            DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
        }
        else if (pucData[0] == 0xcc)
        {
            DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
        }
        else if (pucData[0] >= 0x81 && pucData[0] <= 0x8c)
        {
            if (pucData[0] >= 0x81 && pucData[0] <= 0x89)
            {
                ucKeyValue = pucData[0] - 0x80 + '0';
            }
            else if (pucData[0] == 0x8a)
            {
                ucKeyValue = '0';
            }
            else if (pucData[0] == 0x8b)
            {
                ucKeyValue = '*';
            }
            else if (pucData[0] == 0x8c)
            {
                ucKeyValue = '#';
            }

            DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
        }
        else if (pucData[0] >= 0x92 && pucData[0] <= 0x9b)
        {
            ucKeyValue = pucData[0];
            DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen == 5)
        {
            //if(pucData[0] == 0x68 && pucData[1] == 0x5 && (pucData[2] == 0x8d || pucData[2] == 0x87))  //masked by lgj for BCM
            if (pucData[0] == 0x68 && pucData[1] == 0x5 && pucData[2] == 0x87) //added by lgj for BCM
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                pDTRCOp->bAllowRingClose = FALSE;
            }
        }
        else if ((wLen == 2 && pucData[0] == 0x51 && pucData[1] == 0x45)
                 || (wLen == 3 && pucData[1] == 0x51 && pucData[2] == 0x45)
                 || (wLen == 1 && pucData[0] == 0x51))
        {
            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
        }
        else if (wLen == 1)
        {
            if (pucData[0] == 0x55)
            {
                pDTRCOp->bAllowRingClose = TRUE;
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }
            else if (pucData[0] == 0x4b)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                pDTRCOp->bAllowRingClose = FALSE;
            }
        }

        //+++start+++  added by lgj for BCM
        else if (wLen == 2)
        {
            if (pucData[0] == 0x60 && pucData[1] == 0x40)
            {
                pDTRCOp->bAllowRingClose = FALSE;
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
            }
        }

        //+++ end +++  added by lgj for BCM
        else if (wLen == 13 && pucData[0] == 0x71 && pucData[6] == 0xff && pucData[7] == 0xff && pucData[10] == 0x5 && pucData[11] == 0x9 && pucData[12] == 0x0)
        {
            pDTRCOp->bAllowRingClose = FALSE;
            DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
        }

        if (wLen > 1 && (pucData[0] == 0x6a || pucData[0] == 0x65 || pucData[0] == 0x66))
        {
            NorStarGetLCDInfo(pCh, wLen, pucData);
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }
}

void NorStarGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    PUCHAR pucTempData;
    DWORD dw;
    UCHAR ucStartPos;
    WORD wLcdLen;

    p = &pCh->DTRCOp;

    if (wLen == 4 && pucData[2] != 0x80)
    {
        p->szLCDInfo[(pucData[1] & 0x0f)] = pucData[3];
        wLcdLen = 0;
    }
    else if (wLen == 2 && pucData[0] == 0x66)
    {
        memset(p->szLCDInfo, 0x20, sizeof(char)*16);
        ucStartPos = 0;

        if (p->ucCurLCDEndPos < 16)
        {
            p->ucCurLCDEndPos = 16;
        }

        wLcdLen = wLen - 1;

        pucTempData = pucData + 1;
    }
    else
    {
        if (pucData[2] == 0x80)
        {
            if (pucData[0] == 0x6a)
            {
                memset(p->szLCDInfo, 0x20, sizeof(char)*32);
            }
            else
            {
                memset(p->szLCDInfo, 0x20, sizeof(char)*16);
            }

            ucStartPos = 0;

            if (p->ucCurLCDEndPos < 16)
            {
                p->ucCurLCDEndPos = 16;
            }
        }
        else if (pucData[2] == 0xc0)
        {
            ucStartPos = 16;
            p->ucCurLCDEndPos = 32;
            memset(&p->szLCDInfo[16], 0, sizeof(char)*16);
        }

        wLcdLen = wLen - 3;

        pucTempData = pucData + 3;
    }

	//while ((wLcdLen--) < wLen)	//masked by wangfeng for sc-4623, 2010.04.22
    while ((--wLcdLen) < wLen)	//added by wangfeng for sc-4623, 2010.04.22
    {
        if (*pucTempData != 0x6a)
        {
            if (*pucTempData > 0x20 && *pucTempData < 0x80)
            {
                p->szLCDInfo[ucStartPos] = *pucTempData;
                ucStartPos++;
            }
            else
            {
                p->szLCDInfo[ucStartPos] = 0x20;
                ucStartPos++;
            }

            pucTempData++;
        }
        else
        {
            wLcdLen = wLcdLen - 2;
            pucTempData += 3;
        }
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

/**********************************************************************************************
 *************************************消息处理部分：NORSTAR********************************END
 **********************************************************************************************/
//+++ end +++ added by lgj for NorStar,2006.11.06

//+++start+++ added by lgj for Merdian C11+2216, 2006.11.17
/**********************************************************************************************
 *********************************消息处理部分：Merdian C11+2216******************************START
 **********************************************************************************************/
void MeridianC11CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLEDData[2];
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    PCALL_OP p = pCh->pCallOp;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0];

        switch (ucData)
        {
        case 0x11:

            if (wLen < 2)
            {
                return;
            }

            if ((pucData[1] >= 0xd0) && (pucData[1] <= 0xd9))
            {
                ucKeyValue = '0' + (pucData[1] & 0x0f);
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xda)
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (pucData[1] == 0xdb)
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (((pucData[1] >> 4) == 0x0f) || ((pucData[1] >> 4) == 0x0c))
            {
                ucKeyValue = pucData[1];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);
            }
            else if ((pucData[1] == 0xe8) //手柄摘机
                     || (pucData[1] == 0x33)  //免提摘机
                     || (pucData[1] == 0x01)  //免提摘机
                     || (pucData[1] == 0x00)) //免提摘机
            {
                DTRCCallProc(pCh, E_DTRC_UP_PICKUP, wLen, pucData);
            }
            else if ((pucData[1] == 0x3f) //手柄挂机
                     || (pucData[1] == 0x35)) //免提挂机
            {
                DTRCCallProc(pCh, E_DTRC_UP_HANGUP, wLen, pucData);
            }
            else
            {
                return;
            }

            break;

        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0];

        switch (ucData)
        {
        case 0x10:

            if (wLen < 2)
            {
                return;
            }

            ucLEDData[0] = (pucData[1] >> 4);

            ucLEDData[1] = pucData[1] & 0x0f;
            DTRCCallProc(pCh, E_DTRC_DOWN_LED, 2, ucLEDData);
            break;
        case 0x40:
        case 0x42:

            if (wLen < 3)
            {
                return;
            }

            if (pucData[1] == 0x14)
            {
                if (pucData[2] == 0x0)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
                else
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
            }
            else if (pucData[1] == 0x13)
            {
                DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
            }

            MeridianGetLCDInfo(pCh, wLen, pucData);

            break;
        default:
            return;
            break;
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

/**********************************************************************************************
*********************************消息处理部分：Merdian C11+2216*****************************END
**********************************************************************************************/
//+++ end +++ added by lgj for Merdian C11+2216, 2006.11.17


//+++start+++ added by lgj for MxOne, 2008.01.31
void EricssonMxOneCmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    UCHAR  ucKeyValue;
    UCHAR  ucLcd_Len;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen > 1)
        {
            if (pucData[0] == 0x2)
            {
                if (pucData[1] >= 0x30 && pucData[1] <= 0x39)
                {
                    ucKeyValue = pucData[1];
                    DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
                }
                else if (pucData[1] == 0x2a || pucData[1] == 0x23)
                {
                    ucKeyValue = pucData[1];
                    DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
                }
            }
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            break;
        }

        if (pucData[0] == 0x8c)
        {
            if (wLen > 2)
            {
                // if(pucData[1] == 0x2b || pucData[1] == 0x3b || pucData[1] == 0x7e || pucData[1] == 0x3c)
                if (pucData[1] == 0x2b)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else if (pucData[1] == 0x3c && pucData[2] == 0x1)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                }
                else if (pucData[1] == 0x50 && pucData[2] == 0x3)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                }
                else if (pucData[1] == 0xc || pucData[1] == 0x8)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
                else if (pucData[1] == 0x28 && pucData[2] == 0x14)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
            }
        }
        else if (pucData[0] == 0x89)
        {
            if (wLen > 2)
            {
                if (pucData[1] == 0xb)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                }
                else if (pucData[1] == 0xe)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                }
            }
        }
        else if (pucData[0] == 0x88)
        {
            if (wLen > 3)
            {
                if (pucData[1] == 0x5e || pucData[1] == 0x7e || pucData[1] == 0x2b || pucData[1] == 0x7d)
                {
                    ucLcd_Len = pucData[2];

                    if (ucLcd_Len <= (wLen - 3))
                    {
                        EricssonMxOneGetLCDInfo(pCh, ucLcd_Len, &pucData[3]);
                    }
                }
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

void EricssonMxOneGetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    UCHAR uc;
    DWORD dw;

    memset(pDTRCOp->szLCDInfo, 0, sizeof(char) * MAX_LCD_LEN);
    pDTRCOp->ucCurLCDEndPos = 0;

    if (wLen >= MAX_LCD_LEN)
    {
        return;
    }

    for (uc = 0; uc < wLen; uc++)
    {
        pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = pucData[uc];
        pDTRCOp->ucCurLCDEndPos++;
    }

    pDTRCOp->szLCDInfo[pDTRCOp->ucCurLCDEndPos] = '\0';

    pDTRCOp->ucCurLCDEndPos++;

    dw = pDTRCOp->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }
}

//+++ end +++ added by lgj for MxOne, 2008.01.31


void SiemensACWIN5CmdAnalyze(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData)
{
    UCHAR  ucData;
    PDTRC_OP pDTRCOp = &pCh->DTRCOp;
    WORD  wd, wRemainLen;
    UCHAR  ucKeyValue;
    UCHAR  HighData;
    WORD  wLastLen, wLcdLen;
    CHAR       sz[100] = "";
    PUCHAR  pLcdAddr;

    switch (ucCmd)
    {
    case SYS_DTRC_CH_STATE:    //线路连接状态变化

        if (wLen < 1)
        {
            return;
        }

        ucData = pucData[0] & 0x03;  //pucData[0]的bit0和bit1表示线路状态

        switch (ucData)
        {
        case 0:     //板卡与电话机和交换机的连接都正常
            DTRCCallProc(pCh, E_DTRC_STATE_NORMAL, wLen, pucData);
            break;
        case 1:     //板卡与电话机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_TEL_FAULT, wLen, pucData);
            break;
        case 3:     //板卡与交换机的连接断开
            DTRCCallProc(pCh, E_DTRC_STATE_LINE_FAULT, wLen, pucData);
            break;
        default:
            break;
        }

        break;

    case SYS_DTRC_CH_UP_CAS:   //上行消息

        if (wLen < 14)
        {
            return;
        }

        //上行信令格式
        //一条完整的信令，格式为：xx ...(10个) fe 00 YY xx ZZ a2，YY为30~3b时为数字拨号键，为0x9f为功能键，ZZ为键值。
        //未发现上行信令有超长需要分割的信令。
        //if((pucData[10] == 0xfe) && (pucData[11] == 0x0))
        if ((pucData[3] == 0xc) && (pucData[7] == 0x7e))
        {
            ucData = pucData[12];

            if ((ucData >= 0x30) && (ucData <= 0x39))
            {
                ucKeyValue = ucData;
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x3a)
            {
                ucKeyValue = '*';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else if (ucData == 0x3b)
            {
                ucKeyValue = '#';
                DTRCCallProc(pCh, E_DTRC_UP_DIAL, 1, &ucKeyValue);
            }
            else
            {
                ucKeyValue = pucData[12];
                DTRCCallProc(pCh, E_DTRC_UP_FUNCTION, 1, &ucKeyValue);

                if (ucKeyValue == 0x2a)
                {
                    DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                }
            }
        }
        else
        {
            return;
        }

        break;

    case SYS_DTRC_CH_DOWN_CAS:   //下行消息

        if (wLen < 2)
        {
            return;
        }

        wRemainLen = wLen;

        for (wd = 0; wd < wLen; wd++)
        {
            if (wRemainLen > 2)
            {
                if (pucData[wd] == 0x20 && pucData[wd+1] == 0x7e)
                {
                    pucData = pucData + 2 + wd;
                    wRemainLen = wRemainLen - 2;
                    break;
                }

                wRemainLen--;
            }
            else
            {
                break;
            }
        }

        if (wRemainLen > 2)
        {
            for (wd = 0; wd < wRemainLen - 1; wd++)
            {
                if (pucData[wd] <= 0xbf)
                {
                    if (wd < (wRemainLen - 3))
                    {
                        if (pucData[wd] == 0x6e && (pucData[wd+1] == 0xe || pucData[wd+1] == 0xf || pucData[wd+1] == 0x12) && pucData[wd+2] == 0xd && pucData[wd+3] == 0x2e)
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                            wd = wd + 4;
                        }

                        if (pucData[wd] == 0x6e && pucData[wd+1] == 0x11 && pucData[wd+2] == 0x4d && pucData[wd+3] == 0x2e)
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_OPEN, wLen, pucData);
                            wd = wd + 4;
                        }

                        if (pucData[wd] == 0x6b && (pucData[wd+1] == 0xe || pucData[wd+1] == 0x12) && pucData[wd+2] == 0x11)
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                            wd = wd + 3;
                        }

                        if (pucData[wd] == 0x8d && pucData[wd+1] == 0x0 && (pucData[wd+2] == 0x16 || pucData[wd+2] == 0x1a || pucData[wd+2] == 0x22))
                        {
                            DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                            wd = wd + 3;
                        }
                    }
                }
                else if (pucData[wd] == 0x10)
                {
                    if (pucData[wd+1] == 0xa2)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_AUDIO_CLOSE, wLen, pucData);
                        wd++;
                    }
                    else if (pucData[wd+1] == 0x1)
                    {
                        wd = wd + 2;

                        if (wRemainLen > wd)
                        {
                            wLastLen = wRemainLen - wd;
                            pLcdAddr = pucData + wd ;
                            wLcdLen = SiemensACWIN5GetLCDInfo(pCh, wLastLen, pLcdAddr);
                            wd = wd + wLcdLen;
                        }
                    }
                }

                if (pucData[wd] == 0x52 || pucData[wd] == 0x51)
                {
                    if (pucData[wd+1] == 0xa2)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_OPEN, wLen, pucData);
                        wd++;
                    }
                }
                else
                {
                    if (pucData[wd] == 0xc4 && pucData[wd+1] == 0x80)
                    {
                        DTRCCallProc(pCh, E_DTRC_DOWN_RING_REMOTE_CLOSE, wLen, pucData);
                        wd++;
                    }
                    else
                    {
                        HighData = pucData[wd] & 0xf0;

                        if (HighData == 0xc0)
                        {
                            if ((pucData[wd+1] == 0x10 && pucData[wd+2] == 0x1) || (pucData[wd+1] == 0xe && pucData[wd+2] == 0x2)
                                    || (pucData[wd+1] == 0x11 && pucData[wd+2] == 0x1) || (pucData[wd+1] == 0xf && pucData[wd+2] == 0x1)
                                    || (pucData[wd+1] == 0xe && pucData[wd+2] == 0x1) || (pucData[wd+1] == 0x12 && (pucData[wd+2] == 0x1 || pucData[wd+2] == 0x2)))
                            {
                                wd = wd + 2;

                                if (wRemainLen > wd)
                                {
                                    wLastLen = wRemainLen - wd;
                                    pLcdAddr = pucData + wd + 1;
                                    wLcdLen = SiemensACWIN5GetLCDInfo(pCh, wLastLen, pLcdAddr);
                                    wd = wd + wLcdLen;
                                }
                            }
                        }
                    }
                }
            }
        }

        break;

    case SYS_DTRC_CH_VOX:    //VOX消息

        if (wLen < 1)
        {
            return;
        }

        if (pucData[0] == 0)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_CLOSE, wLen, pucData);
        }
        else if (pucData[0] == 1)
        {
            DTRCCallProc(pCh, E_DTRC_VOX_OPEN, wLen, pucData);
        }
        else
        {
            return;
        }

        break;

    default:
        break;
    }

    return;
}

WORD SiemensACWIN5GetLCDInfo(PCH_INFO pCh, WORD wLen, PUCHAR pucData)
{
    PDTRC_OP p;
    WORD uc;
    DWORD dw;

    p = &pCh->DTRCOp;

    memset(p->szLCDInfo, 0, MAX_LCD_LEN);
    p->ucCurLCDEndPos = 0;

    for (uc = 0; uc < wLen; uc++)
    {
        if ((pucData[uc] >= 0x30 && pucData[uc] <= 0x39) || pucData[uc] == 0x2a || pucData[uc] == 0x23 || pucData[uc] == 0xfe)
        {
            if (pucData[uc] == 0xfe)
            {
                p->szLCDInfo[p->ucCurLCDEndPos] = p->PreLcdInfo;
                p->ucCurLCDEndPos++;
            }
            else
            {
                p->PreLcdInfo = pucData[uc];
                p->szLCDInfo[p->ucCurLCDEndPos] = pucData[uc];
                p->ucCurLCDEndPos++;
            }
        }
        else
        {
            break;
        }
    }

    p->szLCDInfo[p->ucCurLCDEndPos] = '\0';

    dw = p->ucCurLCDEndPos;

    if (NO_EVENT != nEventWorkMode) //显示信息发生变化
    {
        EventFilter(E_RCV_DTR_DISPLAY, pCh->nAppCh, dw);
    }

    return uc;
}
//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Isdn.cpp
//摘    要：ISDN第二层和第三层之间传递控制部分
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
#include <crtdbg.h>
#endif


#include "hwdll.h"
#include "pcm.h"
#include "shssm.h"

#include "../ss7/server.impl-ss7server/MsuQueue.h"
#include "mcmmn/mCONST.h"
#include "IsdnCall.h"


//#define  MAX_DSS1_LINKER 16   //mask by JK Shi for ISDN支持多于16pcm链路
#define  MAX_DSS1_LINKER 200   //add by JK Shi for ISDN支持多于16pcm链路
//+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
BOOL  bUseT1User[MAX_DSS1_LINKER];
// BOOL  bUseT1Net[MAX_DSS1_LINKER];//masked by gaoliang for sc-3679 5100驱动ISDNT1，J1接续有问题2009/10/15
//+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30

int  ISDN_nNetSideMaxLink = 0;
int  ISDN_nUserSideMaxLink = 0;
extern int pre_isdn_control;
extern int isdn_control;
extern BOOL LoadDllDSS1(LPSTR errmsg, int i);
extern int ISDNHangup(int nUserOrNet, int ch);
extern int ChToLinker(int nUserOrNet, int ch);
void SetISDNCrcMode();
extern void IsdnToNextStep(PCH_INFO pCh, int nNewStep);

extern DEBUG_OP DbgLog;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
int nPrintMsgToFile, nPrintDebugMsg, nPrintCount;
FILE *lpLogFile;
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//add by JK Shi for 事件驱动状态修改,2004.11.4 begin
int nIsdnUserPend, nIsdnNetPend;
//add by JK Shi for 事件驱动状态修改,2004.11.4 end

//add by JK Shi for Isdn消息输出, begin
BOOL bAutoHandleIsdn = FALSE;
PISDN_MSG_BUFFER Isdn_Msg_Buffer;
extern int DSS1TXMsg(int LinkerNum, WORD *Length, PVOID *pMesg);
extern int DSS1RXMsg(int LinkerNum, WORD Length, PVOID *pMesg);
//add by JK Shi for Isdn消息输出, end
//+++START+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
/*
void PrintMsgToFile(int LinkerNum, int Length, int Rx, char *ptr)
{
    //FILE *fp;
    char timebuf[64];
    char Buf1[2];
    char buf[1024];
    SYSTEMTIME ttime, *t;
    int i;
    t = &ttime;
    GetLocalTime(t);
    wsprintf(timebuf, "%02d:%02d:%02d:%03d", t->wHour, t->wMinute, t->wSecond, t->wMilliseconds);

    if (Rx == 1)
        wsprintf(Buf1, "%s", "RX ");
    else
        wsprintf(Buf1, "%s", "TX ");

    //fp=fopen("ISDN.log","wt+");

    //add by wangjiang 2002.7.20

    //if( nIFrameCnt < 100000 )
    //{
    if ((lpLogFile = fopen("A3_IFrame.log", "aw")) == NULL)
        return ;

    //}
    //else
    //{
    // if( (lpLogFile=fopen( "DSS1IFrame.log", "w" ) ) == NULL )
    //    return ;
    // nIFrameCnt = 0;
    //}
    //add by wangjiang 2002.7.20


    memset(buf, 0, 1024);

    int kk = 0;

    for (i = 0;i < Length;i++)
    {
        if (i == 20 || i == 40)
        {
            wsprintf(buf + kk + i*3, " %02x \n\t\t\t", (unsigned char)*(ptr + i));
            kk = i / 5;
        }
        else
            wsprintf(buf + kk + i*3, " %02x ", (unsigned char)*(ptr + i));

    }

    fprintf(lpLogFile, "[%d,%d] %s[%s] %s\n", LinkerNum, nPrintCount, Buf1, timebuf, buf);

    //
    //if(nPrintCount>=10000)
    //{
    // nPrintCount=0;
    // fseek(lpLogFile,0l,0);
    //}
    //fclose(fp);

    fflush(lpLogFile); //add by wangjiang 2002.7.20
}
*/
//+++END+++masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

void DebugLog_ISDNStatus(int LinkerNum,int Localtype,PPCM_INFO pPcm); //liyun

void ISDN_OnSysToDllCmd(PBOARD_INFO pB, PFIFOMSGITEM pItem)
{
    UCHAR ucLocalPcmNo = pB->ucLocalPcmNo[pItem->Head.wPara];
    PPCM_INFO p;

    if (ucLocalPcmNo == UNDEFINED_LOCALPCMNO || PcmInfo[ucLocalPcmNo].nState != PCM_USABLE)
	{
		printf("%s at line %d,ucLocalPcmNo = 0x%x,PcmInfo[ucLocalPcmNo].nState=%d\n",__FUNCTION__,__LINE__,ucLocalPcmNo,PcmInfo[ucLocalPcmNo].nState);
		return;
	}

    p = &PcmInfo[ucLocalPcmNo];

    if (p->nSSx != SSX_ISDN_NET && p->nSSx != SSX_ISDN)
        return;

    PLAPD_STATUS pLapdStatus;
    switch (pItem->Head.ucCommand)
    {
    case SYS_ISDNSendIFrmCount:
		p->ucSysSendIFrmBufFreeItem += pItem->Msg.ucN[0];
        break;

    case SYS_ISDNRcvIFrm:
        FIFO_AppendMsg(p->pQ_LapdToDss1RcvIFrm,
                       sizeof(FIFOMSGHEAD) + pItem->Head.wDataLen,
                       (PUCHAR)pItem);
		//printf("%s at line %d,datelen = %d\n",__FUNCTION__,__LINE__,pItem->Head.wDataLen);
        break;

    case SYS_ISDNRcvLapdStatus:
        pLapdStatus = (PLAPD_STATUS)pItem->Msg.ucN;
        FIFO_AppendMsg(p->pQ_LapdToDss1Status,
                       sizeof(FIFOMSGHEAD) + pItem->Head.wDataLen,
                       (PUCHAR)pItem);
        break;
    }
}





BOOL CheckISDNSupport()
{
    int k;

    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (Board[PcmInfo[k].nBId].bRunAsSpy) continue;//added by ouyang for spy,2003,7.28

        if (PcmInfo[k].nSSx == SSX_ISDN || PcmInfo[k].nSSx == SSX_ISDN_NET) return TRUE;
    }

    return FALSE;
}


//-----------------------------------------------------------------------
// Read Net Side Config
//------------------------------------------------------------------------
BOOL ReadISDNNetConfig(LPSTR lpFile)
{
    char  lpKey[50], lpSec[50], strRead[50], szErrReason[100];
    int   k,  nLocalPcmNo, nRead;
    PPCM_INFO p;

    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin
    int nWaitHangupTime, nWaitHangup;
    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, end

    strcpy(lpSec, "ISDN");

    // 从配置文件中读取“TotalNetLinker=”配置项
    strcpy(lpKey, "TotalNetLinker");
    ISDN_nNetSideMaxLink = GetPrivateProfileInt(lpSec, lpKey, 255, lpFile);

    if (ISDN_nNetSideMaxLink == 255)
    {
        wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    //else if(ISDN_nNetSideMaxLink>MAX_DSS1_LINKER || ISDN_nNetSideMaxLink<=0) //masked by ouyang for spy,2003.7.28
    else if (ISDN_nNetSideMaxLink > MAX_DSS1_LINKER || ISDN_nNetSideMaxLink < 0)   //added by ouyang for spy,2003.7.28
    {
        wsprintf(szErrReason, "\"%s\" out of range!", lpKey);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    // 从配置文件中读取“NetPcmLink[]=”配置项
    for (k = 0; k < ISDN_nNetSideMaxLink ; k++)
    {
        wsprintf(lpKey, "NetPcmLink[%d]", k);
        GetPrivateProfileString(lpSec, lpKey, "LocalPCM[255]", strRead, 30, lpFile);
        sscanf(strRead, "LocalPCM[%d]", &nLocalPcmNo);

        if (nLocalPcmNo == 255)
        {
            wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }
        else if (nLocalPcmNo >= nMaxPcm || nLocalPcmNo < 0)
        {
            wsprintf(szErrReason, "\"%s=\" out of range!", lpKey);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

        p = &PcmInfo[nLocalPcmNo];

        if (p->nSSx != SSX_ISDN_NET || p->nDSS1LinkId != -1)
        {
            wsprintf(szErrReason, "\"NetPcmLink[%d]=LocalPCM[%d]\" error: collision found!", k, nLocalPcmNo);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

        if (Board[p->nBId].bRunAsSpy)
        {
            wsprintf(szErrReason, "\"NetPcmLink[%d]=LocalPCM[%d]\" error: Board=%d run as spy!", k, nLocalPcmNo, p->nBId);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

		//user & net projects 2in1
		p->nDSS1LinkId = k + ISDN_nUserSideMaxLink;		//本PCM在 DSS1-NET/USER 模块中的编号。-1表示未设置


        //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        //  bUseT1Net[ k + ISDN_nUserSideMaxLink] = Board[p->nBId].bUseT1;//masked by gaoliang for sc-3679 5100驱动ISDNT1，J1接续有问题2009/10/15
		bUseT1User[ k + ISDN_nUserSideMaxLink] = Board[p->nBId].bUseT1;//added by gaoliang for sc-3679 5100驱动ISDNT1，J1接续有问题2009/10/15
        //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30

        //add by wangjiang 2002.10.29 for ISDN CRC ---begin
        wsprintf(lpKey, "NetCRCMode[%d]", k);
        nRead = GetPrivateProfileInt(lpSec, lpKey, 1, lpFile);
        ISDNCfg.ucCRCMode[nLocalPcmNo] = nRead > 0 ? 1 : 0;
        //add by wangjiang 2002.10.29 for ISDN CRC ---end
    }

    //add by JK Shi for 事件驱动状态修改,2004.11.4 begin
    nIsdnNetPend = (int) GetPrivateProfileInt("ISDN", "NetSideAutoSendAck", 1, lpFile);

    //add by JK Shi for 事件驱动状态修改,2004.11.4 end

    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin
    nWaitHangupTime = (int) GetPrivateProfileInt("ISDN", "WaitHangupTime", 1600, lpFile);

    nWaitHangup = nWaitHangupTime / 8 ;

    if (nWaitHangup < 20) nWaitHangup = 20;

    if (nWaitHangup > 10000)  nWaitHangup = 10000;

    Cfg.nMaxWaitHangup = nWaitHangup;

    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin


    return TRUE;
}



//-----------------------------------------------------------------------
// Read User Side Config
//------------------------------------------------------------------------

BOOL ReadISDNUserConfig(LPSTR lpFile)
{
    char  lpKey[50], lpSec[50], strRead[50], szErrReason[100];
    int   nRead, k,  nLocalPcmNo;
    PPCM_INFO p;

    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin
    int nWaitHangupTime, nWaitHangup;
    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, end


    strcpy(lpSec, "ISDN");

    // 从配置文件中读取“TotalUserLinker=”配置项
    strcpy(lpKey, "TotalUserLinker");
    ISDN_nUserSideMaxLink = GetPrivateProfileInt(lpSec, lpKey, 255, lpFile);

    if (ISDN_nUserSideMaxLink == 255)
    {
        wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    //else if(ISDN_nUserSideMaxLink>MAX_DSS1_LINKER || ISDN_nUserSideMaxLink<=0 )//masked by ouyang for spy,2003.6.18
    else if (ISDN_nUserSideMaxLink > MAX_DSS1_LINKER || ISDN_nUserSideMaxLink < 0)//added by ouyang for spy,2003.6.18
    {
        wsprintf(szErrReason, "\"%s\" out of range!", lpKey);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    // 从配置文件中读取“UserPcmLink[]=”配置项
    for (k = 0; k < ISDN_nUserSideMaxLink; k++)
    {
        wsprintf(lpKey, "UserPcmLink[%d]", k);
        GetPrivateProfileString(lpSec, lpKey, "LocalPCM[255]", strRead, 30, lpFile);
        sscanf(strRead, "LocalPCM[%d]", &nLocalPcmNo);

        if (nLocalPcmNo == 255)
        {
            wsprintf(szErrReason, "\"%s=\" must be specified!", lpKey);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }
        else if (nLocalPcmNo >= nMaxPcm || nLocalPcmNo < 0)
        {
            wsprintf(szErrReason, "\"%s=\" out of range!", lpKey);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

        p = &PcmInfo[nLocalPcmNo];

        if (p->nSSx != SSX_ISDN || p->nDSS1LinkId != -1)
        {
            wsprintf(szErrReason, "\"UserPcmLink[%d]=LocalPCM[%d]\" error: collision found!", k, nLocalPcmNo);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

        if (Board[p->nBId].bRunAsSpy)
        {
            wsprintf(szErrReason, "\"UserPcmLink[%d]=LocalPCM[%d]\" error: Board=%d run as spy!", k, nLocalPcmNo, p->nBId);
            strcat(szSsmErrMsg, szErrReason);
            return FALSE;
        }

		p->nDSS1LinkId = k;		//本PCM在 DSS1-NET/USER 模块中的编号。-1表示未设置		

        //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        bUseT1User[k] = Board[p->nBId].bUseT1;
        //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30

        //add by wangjiang 2002.10.29 for ISDN CRC ---begin
        wsprintf(lpKey, "UserCRCMode[%d]", k);
        nRead = GetPrivateProfileInt(lpSec, lpKey, 1, lpFile);
        ISDNCfg.ucCRCMode[nLocalPcmNo] = nRead > 0 ? 1 : 0;
        //add by wangjiang 2002.10.29 for ISDN CRC ---end
    }

    //add by JK Shi for 事件驱动状态修改,2004.11.4 begin
    nIsdnUserPend = (int) GetPrivateProfileInt("ISDN", "UserSideAutoSendAck", 1, lpFile);

    //add by JK Shi for 事件驱动状态修改,2004.11.4 end


    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin
    nWaitHangupTime = (int) GetPrivateProfileInt("ISDN", "WaitHangupTime", 1600, lpFile);

    nWaitHangup = nWaitHangupTime / 8 ;

    if (nWaitHangup < 2) nWaitHangup = 2;

    if (nWaitHangup > 1000)  nWaitHangup = 1000;

    Cfg.nMaxWaitHangup = nWaitHangup;

    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin

    return TRUE;
}



BOOL ReadISDNConfig(LPSTR  lpFile)
{
    char lpKey[50], lpSec[50], szErrReason[100], strRead[50];
    int  k, nSize = 0;
    PPCM_INFO p;

    for (k = 0; k < nMaxPcm; k++)
    {
        p = &PcmInfo[k];

        p->nDSS1LinkId = -1;   //本PCM在 DSS1-NET/USER 模块中的编号。-1表示未设置
        p->ucSysSendIFrmBufFreeItem = ISDN_SENDIFRAME_MAXITEM;
        p->pQ_LapdToDss1Status = NULL;
        p->pQ_LapdToDss1RcvIFrm = NULL;

    }

    strcpy(lpSec, "ISDN");

    wsprintf(szSsmErrMsg, "Error reading CFG-file: \n\n%s\n[%s]\n", lpFile, lpSec);

    strcpy(lpKey, "UseISDNMode");
    ISDNCfg.nUseISDNMode = GetPrivateProfileInt(lpSec, lpKey, 0, lpFile);
	
	ISDN_nNetSideMaxLink = 0;
	ISDN_nUserSideMaxLink = 0;

    switch (ISDNCfg.nUseISDNMode)
    {
    case 0:         //only use user side

        if (!ReadISDNUserConfig(lpFile))
            return FALSE;

        break;

    case 1:         //only use net side
        if (!ReadISDNNetConfig(lpFile))
            return FALSE;

        break;

    case 2:         //use both user side and net side
        if (!ReadISDNUserConfig(lpFile))
            return FALSE;

        if (!ReadISDNNetConfig(lpFile))
            return FALSE;

        break;

    default:
        wsprintf(szErrReason, "%s=\n\nparameter %s out of range!", (LPSTR) lpKey, lpKey);

        strcat(szSsmErrMsg, szErrReason);

        return FALSE;
    }

	 strcpy(lpKey, "CalloutCallerId");

    //+++start+++ added by yjl for SC-1565,2008.9.4
    
    GetPrivateProfileString(lpSec, lpKey, "", strRead, 50, lpFile);
    WORD w = strlen(strRead);

    if (w >= TxISDNCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
    {
        wsprintf(szErrReason, "CalloutCallerId=%s\n\nlength=%d of caller-ID out of range!", strRead, w);
        strcat(szSsmErrMsg, szErrReason);
        return FALSE;
    }

    memset(ISDNCfg.szCalloutCallerId, 0, TxISDNCallerIdBUFSIZE);

    for (WORD i = 0; i < w; i++)
    {
        ISDNCfg.szCalloutCallerId[i] = strRead[i];
    }

	//格式CalloutCallerId[n] 优先于格式CalloutCallerId
	//modify by yy for SC-5855
	for (k = 0; k < nMaxPcm; k++)
    {
		wsprintf(lpKey, "CalloutCallerId[%d]",k);

		GetPrivateProfileString(lpSec, lpKey, "Unknown", strRead, 50, lpFile);
		
		WORD w = strlen(strRead);
		
		if (w >= TxISDNCallerIdBUFSIZE) //modified by yjl for SC-1565,2008.9.4
		{
			wsprintf(szErrReason, "CalloutCallerId[%d]=%s\n\nlength=%d of caller-ID out of range!", k, strRead, w);
			strcat(szSsmErrMsg, szErrReason);
			return FALSE;
		}
		
		memset(ISDNCfg.szCalloutCallerIdPcm[k], 0, TxISDNCallerIdBUFSIZE);
		
		//如果当前Pcm没有找到配置项CalloutCallerId[k] 则使用CalloutCallerId
		if (strcmp(strRead,"Unknown"))
		{
			for (WORD i = 0; i < w; i++)
			{
				ISDNCfg.szCalloutCallerIdPcm[k][i] = strRead[i];
			}
		}
		else
		{
			lstrcpy(ISDNCfg.szCalloutCallerIdPcm[k],ISDNCfg.szCalloutCallerId);
		}
		
	}
	//modify by yy for SC-5855
    //+++ end +++ added by yjl for SC-1565,2008.9.4

    //add by JK Shi for Isdn消息输出, begin
    bAutoHandleIsdn = (BOOL) GetPrivateProfileInt(lpSec, "AutoHandleIsdn", 1, lpFile);

    //add by JK Shi for Isdn消息输出, end

    //add by JKS for 万腾-增加MaxWaitAutoDailAnswer 2007.12.10, 0
    int nTime;

    nTime = (BOOL) GetPrivateProfileInt(lpSec, "MaxWaitAutoDialAnswerTime", 60, lpFile);

    Cfg.wIsdnMaxWaitAutoDialAnswerTime = nTime * 1000;

    //add by JKS for 万腾-增加MaxWaitAutoDailAnswer 2007.12.10, 1

    wsprintf(szSsmErrMsg, "");

    return TRUE;
}

extern int WriteToFile1(char *filename, char* info, int flag);

// Function name : ISDN_Trasfer
// Description     : Transfer User Side Cmd, Status, IFrame between Lapd and DSS1
// Return type  : void
// Argument         : int nPcmNo, Logic Pcm No in the Total System,
void ISDN_Trasfer(int nLocalPcmId)
{
	//	UCHAR			ucTotalItem;
    PFIFOMSGITEM pItem;
    PLAPD_STATUS pLapdStatus;
    int    nIsdnMode, nLength;
    UCHAR   Buf[300];
    PPCM_INFO  p = &PcmInfo[nLocalPcmId];

    nIsdnMode = (p->nSSx == SSX_ISDN) ? USER_SIDE : NET_SIDE;

    //取出DSS1的命令并转送给LAPD

    if (DSS1UpdateLapdCommand(nIsdnMode, p->nDSS1LinkId, (PVOID *)&p->Dss1ToLapdCmd) > 0) //get new command
    {
		//printf("%s at line %d\n",__FUNCTION__,__LINE__);
        HwSendMsgToSys(DLLCMD_ISDNWriteLapdCmd,
                       p->nBId,
                       p->nBPcm,
                       sizeof(LAPDCMD),
                       (PUCHAR) &p->Dss1ToLapdCmd,
                       NULL);
    }

    //从pQ_LapdToDss1Status队列中取出LAPD状态并转送给DSS1模块
    if ((pItem = FIFO_PopMsg(p->pQ_LapdToDss1Status)) != NULL)
    {
		//printf("%s at line %d\n",__FUNCTION__,__LINE__);
        pLapdStatus = (PLAPD_STATUS) pItem->Msg.ucN;


		if ((p->LapdToDss1Status.wL2D_Status == 7 || p->LapdToDss1Status.wL2D_Status == 8) && (pLapdStatus->wL2D_Status != 7 && pLapdStatus->wL2D_Status != 8)) //只有从正常到异常才报警！
		{
			char szWarning[256] = { 0 };
			sprintf(szWarning, "WARNING:LAPD State of ISDN's link %2d changes to 0x%04x, Please Check!", p->nDSS1LinkId, pLapdStatus->wL2D_Status);
			WriteToFile1("ErrorData", szWarning, 0);
			WriteToFile1("warning.log", szWarning, 1);
		}



        p->LapdToDss1Status.wL3_Start    = pLapdStatus->wL3_Start;
        p->LapdToDss1Status.wL2D_Status  = pLapdStatus->wL2D_Status;
        p->LapdToDss1Status.wL2D_L3_Atom = pLapdStatus->wL2D_L3_Atom;

        DSS1UpdateLapdStatus(nIsdnMode, p->nDSS1LinkId, (PVOID *)pLapdStatus);

        HwSendMsgToSys(DLLCMD_ISDNLapdStatusBufFreeItem,  //更新SYS层的空闲条数
                       p->nBId,
                       p->nBPcm,
                       0,
                       NULL,
                       NULL);

        if (NO_EVENT != nEventWorkMode)   //added by xxb,for 事件驱动,2004.09.08.
        {
            EventFilter(E_CHG_ISDNStatus, nLocalPcmId, 0);
        }

		//ISDN链路命令和状态写入日志
		if(DbgLog.nSystemInfoLogEnable==OUTPUT_TO_LOG||DbgLog.nSystemInfoLogEnable==OUTPUT_TO_DEBUGVIEW)
		{
			DebugLog_ISDNStatus(p->nDSS1LinkId,nIsdnMode,p);
		}
    }

    //从pQ_LapdToDss1RcvIFrm队列中取出接收I-FRAME转送给DSS1模块
    //ucTotalItem = 0;
	//add by JK Shi for Isdn消息输出, begin

	if (bAutoHandleIsdn)	//驱动自动处理消息,add by JK Shi for Isdn消息输出
	{
//		printf("%s at line %d %d\n",__FUNCTION__,__LINE__,DSS1GetMsgInFree(nIsdnMode, p->nDSS1LinkId));
		while (DSS1GetMsgInFree(nIsdnMode, p->nDSS1LinkId) > 260 && 
			(pItem=FIFO_TryPopMsg(p->pQ_LapdToDss1RcvIFrm)) != NULL)
		{	
			
			/*
			printf("#####%s at line %d,datalen = %d#####\n",__FUNCTION__,__LINE__,pItem->Head.wDataLen);
			if (pItem->Head.wDataLen > 0)
			{
				int m;
				for (m = 0; m < sizeof(pItem->Msg.ucN); m++)
				{
					printf("%x ",pItem->Msg.ucN[m]);
				}
				printf("\n");
			}
			*/
			if(!DSS1WriteLapdMsg(nIsdnMode, p->nDSS1LinkId, pItem->Head.wDataLen, (PVOID *)pItem->Msg.ucN))	//lapd buffer is full
			{
				//printf("%s at line %d\n",__FUNCTION__,__LINE__);
#ifdef _DEBUG
				OutputDebugString("fata error: DSS1WriteLapdMsg() failed!");
#endif
				break;
			}
			else
			{
				FIFO_RmvCurMsg(p->pQ_LapdToDss1RcvIFrm);
				p->ucDllRcvIFrmCount++;
				//masked by wangjiang 2003.6.19
				//nPrintCount++;
				//PrintMsgToFile(p->nDSS1LinkId,pItem->Head.wDataLen,1,(char *)pItem->Msg.ucN);
			}
			//printf("%s at line %d,datalen = %d\n",__FUNCTION__,__LINE__,pItem->Head.wDataLen);
        }
	}
	else
	{
		while((pItem=FIFO_TryPopMsg(p->pQ_LapdToDss1RcvIFrm)) != NULL)
		{	
			if (!DSS1RXMsg(nLocalPcmId, pItem->Head.wDataLen, (PVOID *)pItem->Msg.ucN))	//buffer is full
			{
#ifdef _DEBUG
				OutputDebugString("fata error: DSS1RXMsg() failed!");
#endif
				break;
			}
			else {				
				FIFO_RmvCurMsg(p->pQ_LapdToDss1RcvIFrm);
				p->ucDllRcvIFrmCount++;
			}
			//printf("%s at line %d,datalen = %d\n",__FUNCTION__,__LINE__,pItem->Head.wDataLen);
		}
        //add by JK Shi for Isdn消息输出, end
    }
    if (p->ucDllRcvIFrmCount) //将已经送达DSS1的消息条数反馈给SYS
    {
//		printf("%s at line %d\n",__FUNCTION__,__LINE__);
        if (HwSendMsgToSys(DLLCMD_ISDNRcvIFrmBufFreeItem,  //更新SYS层的空闲条数
                           p->nBId,
                           p->nBPcm,
                           sizeof(UCHAR),
                           &p->ucDllRcvIFrmCount,
                           NULL))
        {
            p->ucDllRcvIFrmCount = 0;
        }
    }

    //add by JK Shi for Isdn消息输出, begin
    if (bAutoHandleIsdn) //驱动自动处理消息,add by JK Shi for Isdn消息输出
    {
//		printf("%s at line %d %d\n",__FUNCTION__,__LINE__,p->ucSysSendIFrmBufFreeItem);
		//+++ modify by ym for MN-1347 调换下两个条件的顺序，防止产生Err: Tx_Message failed!从而引起ISR_SendPcmMsgToDll at line 3942 send fail 
		//modify by pgy. ym 的修改不正确。不能因为为了防止产生打印而修改这个判断条件的逻辑。 应该是判断sys有空间才取消息进行发送！
		while (p->ucSysSendIFrmBufFreeItem &&
				(nLength = DSS1ReadLapdMsg(nIsdnMode, p->nDSS1LinkId, (PVOID *)Buf))     //有消息要发送
				)	//SYS层还有缓存空间
		{
			//printf("%s at line %d\n",__FUNCTION__,__LINE__);
			//masked by wangjiang 2003.6.19
			//nPrintCount++;
			//PrintMsgToFile(p->nDSS1LinkId,nLength,0,(char *)Buf);
			if( HwSendMsgToSys(	DLLCMD_ISDNSendIFrm,	
				p->nBId, 
				p->nBPcm,
				(WORD)nLength,
				Buf,
				NULL))
			{
				p->ucSysSendIFrmBufFreeItem--;
			}
			else break;

		}

    }
    else //消息被应用程序处理,add by JK Shi for Isdn消息输出
    {

		while(p->ucSysSendIFrmBufFreeItem &&								//SYS层还有缓存空间
			(1 == DSS1TXMsg(nLocalPcmId, (WORD*)&nLength, (PVOID *)Buf ) ) )						//有消息要发送
		{
			//masked by wangjiang 2003.6.19
			//nPrintCount++;
			//PrintMsgToFile(p->nDSS1LinkId,nLength,0,(char *)Buf);
			if( HwSendMsgToSys(	DLLCMD_ISDNSendIFrm,	
				p->nBId, 
				p->nBPcm,
				(WORD)nLength,
				Buf,
				NULL))
			{
				p->ucSysSendIFrmBufFreeItem--;
			}
			else break;

		}

    }

    //add by JK Shi for Isdn消息输出, end
}



//Isdn IFrame , status, command transfer, from Lapd to Dss1, and from Dss1 to Lapd
//Be Called  in the BoardClock
BOOL ISDN_OnTimer8ms()
{
	int k, ch, nUserOrNet, nDSS1LinkerNo ;

    PCH_INFO pCh;
    int i;
	char temp[200] = {0};

	//add by ym for isdn record file 2014/06/26
	unsigned char tmp_isdn_ctrl = isdn_control;
	if(tmp_isdn_ctrl != pre_isdn_control)
	{
		pre_isdn_control = isdn_control;
		if (ISDN_nUserSideMaxLink && ISDN_nNetSideMaxLink)	//两者共存，仅执行一次
		{
			DSS1_dll[NET_SIDE].ISDNControlWriteFile(pre_isdn_control);
		}
		else if (ISDN_nUserSideMaxLink)		//仅有USER
		{
			DSS1_dll[USER_SIDE].ISDNControlWriteFile(pre_isdn_control);
		}
		else if (ISDN_nNetSideMaxLink)		//仅有NET
		{
			DSS1_dll[NET_SIDE].ISDNControlWriteFile(pre_isdn_control);
		}
	}

    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (Board[PcmInfo[k].nBId].bRunAsSpy) continue;

        //support ISDN User Side.
        if (PcmInfo[k].nSSx == SSX_ISDN && PcmInfo[k].nDSS1LinkId != -1)
        {
			//printf("%s at line %d\n",__FUNCTION__,__LINE__);
            ISDN_Trasfer(k);
        }

        //support ISDN Net Side.
        if (PcmInfo[k].nSSx == SSX_ISDN_NET && PcmInfo[k].nDSS1LinkId != -1)
        {
//			printf("%s at line %d\n",__FUNCTION__,__LINE__);
            ISDN_Trasfer(k);
        }
    }
//mask by pgy for SC-4944
//     if (ISDN_nUserSideMaxLink) DSS1MainLoop(USER_SIDE);
// 
//     if (ISDN_nNetSideMaxLink) DSS1MainLoop(NET_SIDE);
//end mask by pgy for SC-4944

	if (ISDN_nUserSideMaxLink && ISDN_nNetSideMaxLink)	//两者共存，仅执行一次DSS1MainLoop
	{
		DSS1MainLoop(USER_SIDE);	//project 2in1 ,user and net use same&one dll,so call this once is enough. for every loop time 8ms!
	}
	else if (ISDN_nUserSideMaxLink)		//仅有USER
	{
		DSS1MainLoop(USER_SIDE);
	}
	else if (ISDN_nNetSideMaxLink)		//仅有NET
	{
		DSS1MainLoop(NET_SIDE);
	}

    for (k = 0; k < nMaxPcm; k++)
    {
        if (PcmInfo[k].nState != PCM_USABLE) continue;

        if (Board[PcmInfo[k].nBId].bRunAsSpy) continue;

        //support ISDN User Side.
        if (PcmInfo[k].nSSx == SSX_ISDN && PcmInfo[k].nDSS1LinkId != -1)
        {
            ISDN_Trasfer(k);
        }

        //support ISDN Net Side.
        if (PcmInfo[k].nSSx == SSX_ISDN_NET && PcmInfo[k].nDSS1LinkId != -1)
        {
            ISDN_Trasfer(k);
        }
    }
	
    for (i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState == BS_NOT_INIT) continue;

        if (Board[i].bRunAsSpy) continue;

		if (Board[i].pCh[0].nHwChType == SIP_CH) continue;  //如果板卡第一个通道是sip 则优化一下，跳过这块卡的循环。

        for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];

			if (pCh->nAppCh == -1) continue;

            if (pCh->nHwChType == ISDN_USER_CH)
                nUserOrNet = USER_SIDE;
            else if (pCh->nHwChType == ISDN_NET_CH)
                nUserOrNet = NET_SIDE;
            else continue;

            nDSS1LinkerNo = ChToLinker(nUserOrNet, pCh->nAppCh);

            if (nDSS1LinkerNo == -1) continue;

			if (pCh->CallOp.wCallStep == S_ISDN_IN_CALL_PROCEEDING)
			{
				if (pCh->nHwChType == ISDN_NET_CH)
					DSS1_dll[NET_SIDE].DSS1Alerting(nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);//modified by yy for SC-3776, 2009.11.6
				else if (pCh->nHwChType == ISDN_USER_CH)
					DSS1_dll[USER_SIDE].DSS1Alerting(nDSS1LinkerNo, pAppCh[pCh->nAppCh].nTs);//modified by yy for SC-3776, 2009.11.6
			}
        }
    }


    return TRUE;
}

void ISDN_FreeQueue()
{
    int   k;
    PPCM_INFO p;

    for (k = 0; k < nMaxPcm; k++)
    {
        p = &PcmInfo[k];

        if (p->pQ_LapdToDss1Status != NULL)
            p->pQ_LapdToDss1Status = FIFO_FreeMem(p->pQ_LapdToDss1Status);

        if (p->pQ_LapdToDss1RcvIFrm != NULL)
            p->pQ_LapdToDss1RcvIFrm = FIFO_FreeMem(p->pQ_LapdToDss1RcvIFrm);
    }
}

BOOL ISDN_InitQueue(char* pcErrMsg)
{
    int   k;
    PPCM_INFO p;
    char  szQueueName[32];
    DWORD  dwLen;

    for (k = 0; k < nMaxPcm; k++)
    {
        p = &PcmInfo[k];

        if (p->nSSx == SSX_ISDN_NET || p->nSSx == SSX_ISDN)
        {
            wsprintf(szQueueName, "Q_LapdToDss1Status[%d]", k);
            dwLen = (DWORD)(sizeof(LAPDCMD) + sizeof(FIFOMSGHEAD)) * ISDN_LAPDSTATUS_MAXITEM;
            p->pQ_LapdToDss1Status = FIFO_AllocMem(szQueueName, dwLen, pcErrMsg);

            if (p->pQ_LapdToDss1Status == NULL)
            {
                ISDN_FreeQueue();
                return FALSE;
            }

            wsprintf(szQueueName, "Q_LapdToDss1RcvIFrm[%d]", k);

            dwLen = (DWORD)(sizeof(IFRAME) + sizeof(FIFOMSGHEAD)) * ISDN_RCVIFRAME_MAXITEM;
            p->pQ_LapdToDss1RcvIFrm = FIFO_AllocMem(szQueueName, dwLen, pcErrMsg);

            if (p->pQ_LapdToDss1RcvIFrm == NULL)
            {
                ISDN_FreeQueue();
                return FALSE;
            }

            p->ucDllRcvIFrmCount = 0;
        }
    }

    //add by JK Shi for Isdn消息输出,begin
    if (bAutoHandleIsdn == FALSE)
    {
        int nBuf1 = 0, nBuf2 = 0;

        nBuf1 = sizeof(ISDN_MSG_BUFFER);
        nBuf2 = nBuf1 * nMaxPcm;

        Isdn_Msg_Buffer = (PISDN_MSG_BUFFER) GlobalAlloc(GPTR, nBuf2);
    }

    //add by JK Shi for Isdn消息输出,end

    return TRUE;
}


BOOL StartISDNHandler(LPSTR fnShConfig)
{
    //int  k;

    if (!ReadISDNConfig(fnShConfig)) return FALSE;

    if (!ISDN_InitQueue(szSsmErrMsg)) return FALSE;


#ifdef OS_UNIX
    strcpy(DSS1_dll[USER_SIDE].szDllFile , "libIsdnUser.so");
    strcpy(DSS1_dll[NET_SIDE].szDllFile , "libIsdnUser.so");
    //strcpy(DSS1_dll[NET_SIDE].szDllFile , "libIsdnNet.so");

#else
    lstrcpy(DSS1_dll[USER_SIDE].szDllFile , "IsdnUser.DLL");
	lstrcpy(DSS1_dll[NET_SIDE].szDllFile , "IsdnUser.DLL");		//user & net projects 2in1

#endif

    if (ISDN_nUserSideMaxLink)
    {
        if (!LoadDllDSS1(szSsmErrMsg, USER_SIDE)) //Load ISDN User Side Dll
            return FALSE;

        //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        if (!DSS1VarInit0(USER_SIDE, fnShConfig, bUseT1User))
            //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        {
            DSS1GetLastErrMsg(USER_SIDE, (PUCHAR) szSsmErrMsg);
            FreeDllDSS1(USER_SIDE);
            ISDN_FreeQueue();
            return FALSE;
        }
    }

    if (ISDN_nNetSideMaxLink)
    {
        if (!LoadDllDSS1(szSsmErrMsg, NET_SIDE)) //Load ISDN Net Side Dll
            return FALSE;

        //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        //if (!DSS1VarInit0(NET_SIDE, fnShConfig, bUseT1Net))//masked by gaoliang for sc-3679 5100驱动ISDNT1，J1接续有问题2009/10/15
		if (!DSS1VarInit0(NET_SIDE, fnShConfig, bUseT1User))//added by gaoliang for sc-3679 5100驱动ISDNT1，J1接续有问题2009/10/15
        //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        {
            DSS1GetLastErrMsg(NET_SIDE, (PUCHAR) szSsmErrMsg);
            FreeDllDSS1(NET_SIDE);
            ISDN_FreeQueue();
            return FALSE;
        }
    }

    SetISDNCrcMode();

    return TRUE;
}

void CloseISDNHandler()
{
    if (ISDN_nUserSideMaxLink)
        FreeDllDSS1(USER_SIDE);

    if (ISDN_nNetSideMaxLink)
        FreeDllDSS1(NET_SIDE);

    ISDN_FreeQueue();
}

void SetISDNCrcMode()
{
    int   nLocalPcm;
    PPCM_INFO p;

    for (nLocalPcm = 0; nLocalPcm < nMaxPcm; nLocalPcm++)
    {
        p = &PcmInfo[nLocalPcm];

        if (p->nState == PCM_USABLE && p->nDSS1LinkId != -1)
        {
            HwSendMsgToSys(DLLCMD_ISDNSetCRCMode,
                           p->nBId,
                           p->nBPcm,
                           1,
                           &ISDNCfg.ucCRCMode[nLocalPcm],
                           &csThreadLock);
        }
    }
}


//Add by wangjiang for cPCI 2003.4.23---begin
void ISDNOnStopBoard(int nBId)
{
    int k;
    PPCM_INFO p;

    for (k = 0; k < nMaxPcm; k++)
    {
        p = &PcmInfo[k];

        if (p->nBId != nBId) continue;

        if (p->nSSx == USER_SIDE && p->nDSS1LinkId != -1)
            DSS1StopLinker(USER_SIDE, p->nDSS1LinkId);
        else if (p->nSSx == NET_SIDE && p->nDSS1LinkId != -1)
            DSS1StopLinker(NET_SIDE, p->nDSS1LinkId);
    }
}


void ISDNOnStartBoard(int nBId)
{
    int k;
    PPCM_INFO p;

    for (k = 0; k < nMaxPcm; k++)
    {
        p = &PcmInfo[k];

        if (p->nBId != nBId) continue;

        if (p->nSSx == USER_SIDE && p->nDSS1LinkId != -1)
            DSS1StartLinker(USER_SIDE, p->nDSS1LinkId);
        else if (p->nSSx == NET_SIDE && p->nDSS1LinkId != -1)
            DSS1StartLinker(NET_SIDE, p->nDSS1LinkId);
    }

    SetISDNCrcMode();
}

//Add by wangjiang for cPCI 2003.4.23---end

//函数功能：输出SsmISDNGetStatus信息到日志文件或者DebugView
void DebugLog_ISDNStatus(int LinkerNum,int Localtype,PPCM_INFO pPcm)
{
	char buf[1024];
	
	if (Localtype==0)
	{
		wsprintf(buf,"User[%d][L2Dstatus:%x,L2D_L3Atom:%x,L3Start:%x][L3_L2D_Atom:%x,Ref_Ind:%x]",LinkerNum,pPcm->LapdToDss1Status.wL2D_Status,pPcm->LapdToDss1Status.wL2D_L3_Atom,pPcm->LapdToDss1Status.wL3_Start,
			pPcm->Dss1ToLapdCmd.wL3_L2D_Atom,pPcm->Dss1ToLapdCmd.wRef_Ind);
	}
	else
	{
		wsprintf(buf,"Net [%d][L2Dstatus:%x,L2D_L3Atom:%x,L3Start:%x][L3_L2D_Atom:%x,Ref_Ind:%x]",LinkerNum,pPcm->LapdToDss1Status.wL2D_Status,pPcm->LapdToDss1Status.wL2D_L3_Atom,pPcm->LapdToDss1Status.wL3_Start,
			pPcm->Dss1ToLapdCmd.wL3_L2D_Atom,pPcm->Dss1ToLapdCmd.wRef_Ind);
	}
	
	PrintSystemInfo(buf,FALSE);
}

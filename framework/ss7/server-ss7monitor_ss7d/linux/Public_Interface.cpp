#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "ss7monitor.h"
#ifndef MPC8309_LINUX
#include "eccontrols.h"
#include "Graphic_Ss7monitor.h"
#endif
#include "Public_Interface.h"   
/***start added by tlg for OS-1044****/
extern int Graphic_Flag; 
extern bool Graphic_ShowSNT;
extern bool Graphic_ShowSNM;
extern bool Graphic_AutoTranslate;
extern bool m_AutoTranslate;
extern bool m_ShowSNT;
extern bool m_ShowSNM;
extern int m_EnDisplayL32Msu;
extern int m_EnDisplayL23Msu;
extern int m_WriteToFile;
extern int InitApp();
extern char szStr[900];
extern PDPC   pDpc;
extern PSERVER_INFO  pSrvrInfo;
extern PLINKSET  pLinkSet_v;
extern PSS7CLIENT  pClient;
extern int  nLnkItemNo[MAX_SS7LINK];
extern PSS7LINK  pSs7LinkInfo;
extern int  nRcvMtp2StatusItem;
extern MTP2_STATUS  OldMtp2Status[MAX_SS7LINK];
extern time_t PcmStatusStartTime[16];
extern DWORD PcmStatusStartTimeCount[16];
extern DWORD g_dwTmpTimeCount[16];
extern int g_nUptime[16];
extern SS7LINK   OldSs7LinkInfo[MAX_SS7LINK];
extern SS7CLIENT  OldClientInfo[MAX_SS7_CLIENT];
extern WORD wReAllocationCnt[16];
extern L3CMD   L3CmdOld[MAX_SS7LINK];
extern int  nLnkSetItemNo[MAX_LINKSET];  // appended by cxg for multi-DPC,2002.04.02
extern void InitMtp2StatusList();
extern void PrintVision();
extern void MonitorClose();
/***end added by tlg for OS-1044****/


class CMainForm * pMainForm;

int  ShowCfgInfo()
{

#ifndef MPC8309_LINUX

    CECControl::InitStatic();
    if (LINES >= C_FORM_LINES && COLS >= C_FORM_COLS)
    {
	    if (InitApp())
	    {
		    fprintf(stdout,"InitApp Failed\n");
		    return false;
	    }	pMainForm = new CMainForm();
	    if(pMainForm != NULL)
        {
	    //if(1 == Graphic_Flag)
            {
                PrintVision();
		InitSs7PcmList();
       	        InitMtp2StatusList();
                InitClientList();
                InitDpcLIst();
             }
	
	Graphic_Flag = 1;//added by yy this must be set 0 otherwise ss7d crash.2012.06.27 
	     ReadDefaultValue();	
	     pMainForm->Refresh();
			
		
     	    if ( pMainForm ->ShowModal() == MR_OK )
	    {
			
	     }
	     FreeAndNil(pMainForm);
	}
		//pMainForm->Refresh();
		//pMainForm->ShowModal();
    }
     else
     {
	if (InitApp())
    {
    	fprintf(stdout,"InitApp Failed\n");
        return false;
    }
        printw ("%s\nWindow too small (LINES=%d COLS=%d)\nNeed(LINES=%d COLS=%d).", C_PRODUCT, LINES, COLS, C_FORM_LINES, C_FORM_COLS);
         getch();
	MonitorClose();
      }
        CECControl::FreeStatic();
#endif
	return true;
}

void DeleteAllItems(int type)
{
#ifndef MPC8309_LINUX

	switch(type)
	{
	case MTP3_CmdFromL3ToL2:	
		pMainForm ->m_TxMsuList->Clear();
		break;
	case MTP3_MsuFromL3ToL2:
		pMainForm ->m_LogList->Clear();
		break;
	case SS7LNK_L2StatusToL3:
		pMainForm ->m_Mtp2StatusList->Clear();
		break;
	case SS7LNK_L2ToL3RcvMSU:
	case SS7LNK_L2ToL3ChoMSU:
		pMainForm ->m_RcvMsuList->Clear();
		break;
  	default:
		 pMainForm ->m_LogList->Clear();
	}	
#endif
}



void InsertItem(int typelist,int Item,const char *str)
{
#ifndef MPC8309_LINUX

	switch(typelist)
	{
	case TxMsuList:
		pMainForm ->m_TxMsuList->InsertItem(Item,str);

		break;
	case Ss7PcmList:
		//pMainForm ->m_Ss7PcmList->InsertItem(Item,str);
		break;
	case ClientList:
		//pMainForm ->m_ClientList->InsertItem(Item,str);
		break;
	case DpcList:
		//pMainForm ->m_DpcList->InsertItem(Item,str);
		break;
	case LogList:
		pMainForm ->m_LogList->InsertItem(Item,str);
		break;
	case RcvMsuList:
		pMainForm ->m_RcvMsuList->InsertItem(Item,str);
		break;
	case Mtp2StatusList:
		pMainForm ->m_Mtp2StatusList->InsertItem(Item,str);
		break;
	default:
		fprintf(stdout,"\nInsertItem is failed please checked parameter!!\n");

	}
#endif
}


void SetItemText(int typelist,int nItem, int nSubItem, const char * str)
{
#ifndef MPC8309_LINUX

	switch(typelist)
	{
	case TxMsuList:
		pMainForm ->m_TxMsuList->SetSubItem(nItem,nSubItem,str);
		break;
	case Ss7PcmList:
		pMainForm ->m_Ss7PcmList->SetSubItem(nItem,nSubItem,str);
		break;
	case ClientList:
		pMainForm ->m_ClientList->SetSubItem(nItem,nSubItem,str);
		break;
	case DpcList:
		pMainForm ->m_DpcList->SetSubItem(nItem,nSubItem,str);
		break;
	case LogList:
		pMainForm ->m_LogList->SetSubItem(nItem,nSubItem,str);
		break;
	case RcvMsuList:
		pMainForm ->m_RcvMsuList->SetSubItem(nItem,nSubItem,str);
		break;
	case Mtp2StatusList:
		pMainForm ->m_Mtp2StatusList->SetSubItem(nItem,nSubItem,str);
		break;
	default:
		fprintf(stdout,"\nInsertItem is failed please checked parameter!!\n");
	}
#endif
}

void InitSs7PcmList(void)
{    
#ifndef MPC8309_LINUX

	int i,j;
	char temp[10];
   UCHAR  uc, ucItemNo;
	pMainForm ->m_Ss7PcmList->Clear();
   for (i = 0; i < pSrvrInfo->nMaxSs7Link; i++)
    {
        nLnkItemNo[i] = -1;
		sprintf(temp,"%d",i);
		pMainForm ->m_Ss7PcmList->AddItem(temp);
		for ( j = 0; j < MAX_SS7PCMLIST_COLUMN; j++ )
		{
			pMainForm ->m_Ss7PcmList->AddSubItem(i, " ");
		}
    }


	for (uc = 0, ucItemNo = 0; uc < pSrvrInfo->ucMaxLinkSet; uc++)
    {
        /* wsprintf(szStr,"%hu",uc);
         m_Ss7PcmList.SetItemText( ucItemNo, ITEM_LinkSetNo, szStr);
         nLnkSetItemNo[uc] = (int)ucItemNo;

         for(i=0; i<(pLinkSet+uc)->nMaxLink; i++)
         {
          nLnkItemNo[(pLinkSet+uc)->nArSs7LinkIndex[i]] = (int)ucItemNo;
          ucItemNo++;
         }
         */
        nLnkSetItemNo[uc] = ucItemNo;
  //      wsprintf(szStr, "%hu", uc);
        //pMainForm ->m_Ss7PcmList->SetSubItem(nLnkSetItemNo[uc], ITEM_LinkSetNo, szStr);
//		pMainForm ->m_Ss7PcmList->AddItem(szStr);//ITEM_LinkSetNo

        for (i = 0; i < (pLinkSet_v + uc)->nMaxLink; i++)
        {
            nLnkItemNo[(pLinkSet_v+uc)->nArSs7LinkIndex[i]] = ucItemNo++;
        }
    }

	for (i = 0; i < pSrvrInfo->nMaxSs7Link; i++)
    {
        if (nLnkItemNo[i] == -1) continue;

        wsprintf(szStr, "%3d @ IP[%d]:PCM[%d]", (int)i, (pSs7LinkInfo + i)->ucIpId, (pSs7LinkInfo + i)->ucLocalPcmNo);

	//	pMainForm ->m_Ss7PcmList->AddSubItem(nLnkItemNo[i]," ");//added by tlg for OS-1044
        pMainForm ->m_Ss7PcmList->SetSubItem(nLnkItemNo[i], ITEM_LinkNoAndLocalion, szStr);

        nRcvMtp2StatusItem = 0;

        memset(&OldMtp2Status, 0, sizeof(MTP2_STATUS)*MAX_SS7LINK);

        time(&PcmStatusStartTime[i]);

        //initialize TCP/IP connection information

        OldSs7LinkInfo[i].bActive = (pSs7LinkInfo + i)->bActive;

        
        if (OldSs7LinkInfo[i].bActive)
            pMainForm ->m_Ss7PcmList->SetSubItem(nLnkItemNo[i], ITEM_NetWork, IDS_Connected);

        else
            pMainForm ->m_Ss7PcmList->SetSubItem(nLnkItemNo[i], ITEM_NetWork, "");

        wsprintf(szStr, "");

			pMainForm->m_Ss7PcmList->SetSubItem(nLnkItemNo[i], ITEM_LinkStatus, szStr);

        wReAllocationCnt[i] = 0;

        wsprintf(szStr, "%d", wReAllocationCnt[i]);

        pMainForm->m_Ss7PcmList->SetSubItem(nLnkItemNo[i], ITEM_ReAllocTime, szStr);

       // ucOldLinkStatus[i] = 0XFF; //added by yxh for 16E1 ss7, 2004.08.20

        OldSs7LinkInfo[i].dwSendMsuCnt   = 0xffffffff;

        OldSs7LinkInfo[i].dwRcvMsuCnt    = 0xffffffff;

        OldSs7LinkInfo[i].dwRcvChoMsuCnt = 0xffffffff;

        OldSs7LinkInfo[i].ucLinkSync = 0xff;

        pMainForm->m_Ss7PcmList->SetSubItem(nLnkItemNo[i], ITEM_LinkSync, "");

        L3CmdOld[i].L3_L2_Indi           = 0;  // 低八位=1:启动MTP2  2:停止MTP2

        L3CmdOld[i].L3_L2_Emergy         = 0;  // 低八位=0:取消紧急 1:标志紧急

        L3CmdOld[i].L3_L2_Obstacle       = 0;  // 低八位=0:取消处理机故障  1:标志处理机故障

        L3CmdOld[i].ChangeOver           = 0;  //=1：正常倒换开始； =0：倒换结束

        L3CmdOld[i].EmergencyChangeOver  = 0;  //=1：紧急倒换开始； =0：倒换结束

        L3CmdOld[i].AFSN                 = 0;  //通知MTP2倒换开始的FSN编号

    }

    /* // masked by cxg for multi-DPC,2002.04.02
     PSPC pDpc=&pSrvrInfo->Dpc, pOpc=&pSrvrInfo->Opc;
     wsprintf(szStr,"%d.%d.%d", pDpc->ucMsa,pDpc->ucSsa, pDpc->ucSp);
     SetDlgItemText(IDC_STATIC_DPC,szStr);
     wsprintf(szStr,"%d.%d.%d", pOpc->ucMsa,pOpc->ucSsa, pOpc->ucSp);
     SetDlgItemText(IDC_STATIC_OPC,szStr);
    */
    wsprintf(szStr, "%d.%d.%d.%d", pSrvrInfo->Ip.field.dwA, pSrvrInfo->Ip.field.dwB, pSrvrInfo->Ip.field.dwC, pSrvrInfo->Ip.field.dwD);

    pMainForm->m_LblServerIP->SetTitle(szStr);
#else
	struct sysinfo info;
	sysinfo(&info);
	for (int i = 0; i < 16; i++)
    {
        //if (nLnkItemNo[i] == -1) continue;
		time(&PcmStatusStartTime[i]);
		PcmStatusStartTimeCount[i] = 0;
		g_dwTmpTimeCount[i] = 0;
		g_nUptime[i] = info.uptime;
	}
#endif
}
void InitRcvMsuList(void)
{

}

void InitMtp2StatusList(void)
{

}
    
void InitClientList(void)
{
#ifndef MPC8309_LINUX

	int i,j;

	pMainForm ->m_ClientList->Clear();
	for (i = 0; i < pSrvrInfo->ucMaxClient; i++)
    {
		sprintf(szStr,"%d",i);
		pMainForm ->m_ClientList->AddItem(szStr);
		for (j = 0; j < MAX_CLIENT_COLUMN; j++)
		{
			pMainForm ->m_ClientList->AddSubItem(i, " ");
		}
	}


	for (i = 0; i < pSrvrInfo->ucMaxClient; i++)
    {
        PIP pIp = &(pClient + i)->Ip;
        sprintf(szStr,"%d",i);
	//	pMainForm ->m_ClientList->InsertItem(i,szStr);
	//	pMainForm ->m_Ss7PcmList->AddItem(szStr);
		wsprintf(szStr, "%d.%d.%d.%d-%d", pIp->field.dwA, pIp->field.dwB, pIp->field.dwC, pIp->field.dwD, (pClient+i)->Port);
        pMainForm ->m_ClientList->SetSubItem(i, ITEM_ClientIPId, szStr);

      //  cString1.LoadString(IDS_Connected);
       // cString2.LoadString(IDS_Disconnected);

        if ((pClient + i)->bActive)
            strcpy(szStr, IDS_Connected);

//   wsprintf(szStr,"连接");
        else
           strcpy(szStr, IDS_Disconnected);

//   wsprintf(szStr,"断开");
        pMainForm ->m_ClientList->SetSubItem(i, ITEM_ClientNetWork, szStr);
    }

    PSS7CLIENT pOld = &OldClientInfo[i];
#endif
}
 
void InitDpcLIst(void)
{
#ifndef MPC8309_LINUX

	UCHAR  uc;
    int   i,j;

	pMainForm ->m_DpcList->Clear();
	for (uc = 0; uc < pSrvrInfo->ucMaxDpc; uc++)
    {
		wsprintf(szStr, "%hu", uc);
		pMainForm ->m_DpcList->AddItem(szStr);
		for (j = 0; j < MAX_DPCLIST_COLUMN; j++)
		{
			pMainForm ->m_DpcList->AddSubItem(uc, " ");
		}
	}

	for (uc = 0; uc < pSrvrInfo->ucMaxDpc; uc++)
    {
        wsprintf(szStr, "%hu", uc);
	//	pMainForm ->m_DpcList->AddItem(szStr);
        wsprintf(szStr, "%hu.%hu.%hu",
                 (pDpc + uc)->Dpc.ucMsa,
                 (pDpc + uc)->Dpc.ucSsa,
                 (pDpc + uc)->Dpc.ucSp);
        pMainForm ->m_DpcList->SetSubItem((int)uc, DPC_Dpc, szStr);

        char s[10];
        wsprintf(szStr, "%d", (pDpc + uc)->nLinkSetNo[0]);

        for (i = 1; i < (pDpc + uc)->nMaxRouter; i++)
        {
            wsprintf(s, " + %d", (pDpc + uc)->nLinkSetNo[i]);
            strcat(szStr, s);
        }

        pMainForm ->m_DpcList->SetSubItem((int)uc, DPC_DpcRouter, szStr);

    }
#endif
}

void EnDisplayL32Msu(bool bChecked)
{
	pSrvrInfo->bEnDisplayL32Msu = bChecked;
    m_EnDisplayL32Msu = bChecked;
}

void EnDisplayL23Msu(bool bChecked)
{
	m_EnDisplayL23Msu = bChecked;
    pSrvrInfo->bEnDisplayL23Msu = bChecked;
}

void DisplayWritetoLog(bool bChecked)
{
	m_WriteToFile =  bChecked;
}


void DisplaySNT(bool bChecked)
{
	Graphic_ShowSNT = bChecked;
}

void DisplaySNM(bool bChecked)
{
	Graphic_ShowSNM = bChecked;
}

void AutoTranslate(bool bChecked)
{
	Graphic_AutoTranslate = bChecked;
}


void ReadDefaultValue()
{
#ifndef MPC8309_LINUX

	Graphic_ShowSNT = m_ShowSNT;
	pMainForm ->m_ChkEnDisplaySNT->SetChecked(m_ShowSNT);
	
	Graphic_ShowSNT = m_ShowSNM;
	pMainForm ->m_ChkEnDisplaySNM->SetChecked(m_ShowSNM);
	pMainForm ->m_ChkWritetoLog->SetChecked(m_WriteToFile);
	Graphic_AutoTranslate =m_AutoTranslate;
	pMainForm ->m_ChkAutoTranslate->SetChecked(m_AutoTranslate);
#endif
}

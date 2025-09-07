//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：HwDll.cpp
//摘    要：加载硬件层函数等功能实现
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************
#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#endif

#define _HWDLL_CPP
#include "../adapter-octvoc/octvoc_source/Common.h"
#include "hwdll.h"
#include "pcm.h"
#include "shssm.h"
typedef struct OctChInfo
{
	int nChState;
	bool bDontChangeState; //是否改变通道状态
}*POctChInfo;
extern OctChInfo ActiveSessionCh[SGW_IP_CH_NUM];

BOOL GetHwInitProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpPlayProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpRecProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpFskProcAddr(int totboard, LPSTR errmsg); //added by xxh for FskEchoCancelDelay, 2005.1.10
BOOL GetHwOpRxDtmfProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpTxDtmfProcAddr(int totboard, LPSTR errmsg);
extern BOOL GetHwOpBusProcAddr(int totboard, LPSTR errmsg);
extern BOOL GetHwOpInterProcAddr(int totboard, LPSTR errmsg);

extern bool InitFwdArr(int nBId,char* strConfigFile);
BOOL GetHwOpTxToneProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpToneDetectProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpRingDetectProcAddr(int totboard, LPSTR errmsg);

BOOL GetHwOpBargeInProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpAdaptiveFilterProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpAccreditIdProcAddr(int totboard, LPSTR errmsg);
extern BOOL GetHwOpADCProcAddr(int totboard, LPSTR errmsg);
BOOL GetHwOpPolarRvrsProcAddr(int totboard, LPSTR errmsg);

BOOL GetHwOpModemProcAddr(int totboard, LPSTR errmsg); // appended by xxb, 07.06,2001
BOOL GetHwOpSerialIoProcAddr(int totboard, LPSTR errmsg); // appended by xxb, 07.06,2001
BOOL GetHwOpSoftFaxProcAddr(int totboard, LPSTR errmsg); // soft-fax mjb 2002.08.21
BOOL GetHwOpDTRCProcAddr(int totboard, LPSTR errmsg); //added by yxh for 2B+D, 2004.12.22

//BOOL ValidateDllVersion(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild, LPSTR errmsg, PUCHAR szDllFile); //append by wangjiang 2002.5.8
BOOL ValidateDllVersion(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild, LPSTR errmsg, PUCHAR szDllFile,
                        WORD wRequiredMajor, WORD wRequiredMinor, WORD  wRequiredThird, WORD wRequiredBuild); ////add by wangjiang 2002.10.23

BOOL g_bOctExist;
#define TDM_BOARD 0
BOOL LoadHwDll(int totboard, LPSTR* ppfn, LPSTR errmsg)
{
    int i;

    for (i = 0; i < totboard; i++)
        HwDll[i].hDll = NULL;

    for (i = 0; i < totboard; i++)
    {
        strcpy(HwDll[i].szDllFile, ppfn[i]);
        HwDll[i].hDll = LoadLibrary(ppfn[i]);

        if (HwDll[i].hDll == NULL)
        {
            FreeHwDll(totboard);
            wsprintf(errmsg, "Can't load module %s, the device does not exist, or the shdpci.sys 's version is too low", ppfn[i]);
            wErrorCode = C_ERROR_INIT_FAILURE;
            return FALSE;
        }
    }

    if (!GetHwInitProcAddr(totboard, errmsg))
    {
        FreeHwDll(totboard);
        wErrorCode = C_ERROR_INIT_FAILURE;
        return FALSE;
    }
#if defined(S905X_LINUX)
	g_bOctExist = 0; // HwDll[0].HwIsOctExist();
#else
	g_bOctExist = HwDll[0].HwIsOctExist();
#endif
    return TRUE;
}


void FreeHwDll(int totboard)
{
    for (int i = 0; i < totboard; i++)
    {
        if (HwDll[i].hDll != NULL)
        {
            FreeLibrary(HwDll[i].hDll);
            HwDll[i].hDll = NULL;
			if(HwDll[i].HwLinkBusToG729 != NULL) HwDll[i].HwLinkBusToG729 = NULL;//added by yy for SC-6361
        }
    }
}

BOOL GetHwProcAddr(int totboard, LPSTR errmsg)
{
    if (!GetHwOpPlayProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpRecProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpRxDtmfProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpTxDtmfProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpBusProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpInterProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpTxToneProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpToneDetectProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpRingDetectProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpFskProcAddr(totboard, errmsg)) return FALSE; //added by xxh for FskEchoCancelDelay, 2005.1.10

    if (!GetHwOpBargeInProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpAdaptiveFilterProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpAccreditIdProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpADCProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpPolarRvrsProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpPcmLinkProcAddr(totboard, errmsg)) return FALSE;

    if (!GetHwOpModemProcAddr(totboard, errmsg)) return FALSE; // appended by xxb, 07.06,2001

    if (!GetHwOpSoftFaxProcAddr(totboard, errmsg)) return FALSE; // soft-fax mjb 2002.08.21

    if (!GetHwOpSerialIoProcAddr(totboard, errmsg)) return FALSE; // appended by xxb, 07.06,2001

    if (!GetHwOpDTRCProcAddr(totboard, errmsg)) return FALSE; //added by yxh for 2B+D, 2004.12.22

    return TRUE;
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ INITIALIZATION OPERATION  @@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// BOOL HwInitBoard(int nBId, int nSysIntTime, int nIntNo, BOOL bOpenClock, LPSTR szCfgFile);
// void HwCloseBoard(int nBId)
// int HwIsr(int nBId)
// int HwGetMaxCh(int nBId)
// void HwGetErrMsg(int nBId, LPSTR errmsg)
// int HwGetBoardType(int nBId)
// int HwGetChType(int nBId, int nBCh)
// int HwGetCodecType(int nBId, int nBCh)
//  void HwRegisterFun(int nBId, int nIndex,PFNONSYSTODLLMSG pfn)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwInitProcAddr(int totboard, LPSTR errmsg)
{
    WORD wMajor, wMinor, wThird, wBuild;
	
    for (int i = 0; i < totboard; i++)
    {
#ifdef OS_UNIX
        HwDll[i].HwDelayIntTime = (LPFHw_V_I) GetProcAddress(HwDll[i].hDll, "HwDelayIntTime");

        if (HwDll[i].HwDelayIntTime == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwDelayIntTime()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

#endif

        HwDll[i].HwInitBoard = (LPFHw_B_IIIBpC) GetProcAddress(HwDll[i].hDll, "HwInitBoard");

        if (HwDll[i].HwInitBoard == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwInitBoard()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
		HwDll[i].HwShnMsgTx = (LPFHw_I_IpVI) GetProcAddress(HwDll[i].hDll, "HwShnMsgTx");
		if(HwDll[i].HwShnMsgTx == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwShnMsgTx()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwShnQueryFreeBytes = (LPFHw_dW_I) GetProcAddress(HwDll[i].hDll, "HwShnQueryFreeBytes");
		if(HwDll[i].HwShnQueryFreeBytes == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwShnQueryFreeBytes()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}				
		HwDll[i].HwShnMsgRx = (LPFHw_I_IpVIpI) GetProcAddress(HwDll[i].hDll, "HwShnMsgRx");
		if(HwDll[i].HwShnMsgRx == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwShnMsgRx()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

        //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
        HwDll[i].HwGetCardType = (LPFHw_I_I) GetProcAddress(HwDll[i].hDll, "HwGetCardType");

        if (HwDll[i].HwGetCardType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetCardType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++ END +++ modified by ys for 30c/60c/30b-fj, 2007.05.30

        HwDll[i].HwCloseBoard = (LPFHw_V_I) GetProcAddress(HwDll[i].hDll, "HwCloseBoard");

        if (HwDll[i].HwCloseBoard == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwCloseBoard()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        /*
        HwDll[i].HwSuspendClock = (LPFHw_V_IB) GetProcAddress(HwDll[i].hDll, "HwSuspendClock");
        if(HwDll[i].HwSuspendClock == NULL)
        {
         wsprintf(errmsg,"Init error: \"HwSuspendClock()\" not found! DLL=%s!",HwDll[i].szDllFile);
         return FALSE;
        }
        */

        HwDll[i].HwSendMsgToSys = (LPFHw_B_uCIWWpuCpCS) GetProcAddress(HwDll[i].hDll, "HwSendMsgToSys");

        if (HwDll[i].HwSendMsgToSys == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSendMsgToSys()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwRegisterFun = (LPFHw_V_IIpfn) GetProcAddress(HwDll[i].hDll, "HwRegisterFun");

        if (HwDll[i].HwRegisterFun == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwRegisterFun()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwQuery = (LPFHw_B_III) GetProcAddress(HwDll[i].hDll, "HwQuery");

        if (HwDll[i].HwQuery == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwQuery()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwIsr = (LPFHw_I_I) GetProcAddress(HwDll[i].hDll, "HwIsr");

        if (HwDll[i].HwIsr == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwIsr()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

		//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
		HwDll[i].HwOnRecRawData = (LPFHw_V_IpV) GetProcAddress(HwDll[i].hDll, "HwOnRecRawData");
		if(HwDll[i].HwOnRecRawData == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwOnRecRawData()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwOnRecBitFlow = (LPFHw_V_IpV) GetProcAddress(HwDll[i].hDll, "HwOnRecBitFlow");
		if(HwDll[i].HwOnRecBitFlow == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwOnRecBitFlow()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09

        HwDll[i].HwGetMaxCh = (LPFHw_I_I) GetProcAddress(HwDll[i].hDll, "HwGetMaxCh");

        if (HwDll[i].HwGetMaxCh == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetMaxCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetErrMsg = (LPFHw_V_IpC) GetProcAddress(HwDll[i].hDll, "HwGetErrMsg");

        if (HwDll[i].HwGetErrMsg == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetErrMsg()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetBoardType = (LPFHw_I_I) GetProcAddress(HwDll[i].hDll, "HwGetBoardType");

        if (HwDll[i].HwGetBoardType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetBoardType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++START+++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06
        HwDll[i].HwRdWtEeprom = (LPFHw_B_IUpVI)GetProcAddress(HwDll[i].hDll, "HwRdWtEeprom");

        if (HwDll[i].HwRdWtEeprom == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwRdWtEeprom()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++ END +++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06
		
		//+++start+++ added by netwolf for SynIPR USBKey,2011.07.20
		HwDll[i].HwGetAuthChNum = (LPFHw_W_I) GetProcAddress(HwDll[i].hDll, "HwGetAuthChNum");
		if(HwDll[i].HwGetAuthChNum == NULL)
		{
			wsprintf(errmsg, "Init error: \"HwGetAuthChNum()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
		}
		//+++ end +++ added by netwolf for SynIPR USBKey,2011.07.20

		HwDll[i].HwGetAuthExpired = (LPFHw_B_I) GetProcAddress(HwDll[i].hDll, "HwGetAuthExpired");
		if(HwDll[i].HwGetAuthExpired == NULL)
		{
			wsprintf(errmsg, "Init error: \"HwGetAuthExpired()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
		}

        HwDll[i].HwGetChType = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetChType");

        if (HwDll[i].HwGetChType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetChType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //masked  by wangjiang for Ver4.0 2003.5.20
        //if( HwDll[i].HwGetBoardType(i) != SSM_SHP_8MF
        // && HwDll[i].HwGetBoardType(i) != SSM_SHF_8A_CT_PCI ) //appended by wangjiang 11.23
        //{
        HwDll[i].HwGetCodecType = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetCodecType");

        if (HwDll[i].HwGetCodecType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetCodecType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //}
        //else
        //{
        HwDll[i].HwGetBoardState = (LPFHw_I_I)GetProcAddress(HwDll[i].hDll, "HwGetBoardState");

        if (HwDll[i].HwGetBoardState == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetBoardState()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //}
        HwDll[i].HwRawMessage = (LPFHw_RawMessage)GetProcAddress(HwDll[i].hDll,"HwRawMessage");
        if(NULL == HwDll[i].HwRawMessage)
        {
            wsprintf(errmsg,"Init error: \"HwRawMessage()\" not found! DLL=%s!",HwDll[i].szDllFile);
            return FALSE;   
        } 

        HwDll[i].HwGetDllVersion = (LPFHw_V_pWpWpWpW) GetProcAddress(HwDll[i].hDll, "HwGetDllVersion");

        if (HwDll[i].HwGetDllVersion == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetDllVersion()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
        else
        {
            HwDll[i].HwGetDllVersion(&wMajor, &wMinor, &wThird, &wBuild);

            //masked by wangjiang for Ver4.0 2003.5.20
            //if(HwDll[i].HwGetBoardType(i) != SSM_SHD_X0A_CT_PCI
            // && HwDll[i].HwGetBoardType(i) != SSM_SHT_16A_CT_PCI
            // && HwDll[i].HwGetBoardType(i) != SSM_SHT_8A_PCI
            // && HwDll[i].HwGetBoardType(i) != SSM_SHT_16B_CT_PCI
            // && HwDll[i].HwGetBoardType(i) != SSM_SHT_8B_PCI
            // ) //if not the new dll, validate with the old version.
            {
                if (!ValidateDllVersion(wMajor,
                                        wMinor,
                                        wThird,
                                        wBuild,
                                        errmsg,
                                        (PUCHAR) HwDll[i].szDllFile,
                                        4, 3, 0, 0)) //add by wangjiang 2003.7.18
                {
                    return FALSE;
                }
            }

            //else
            /* //masked by wangjiang 2003.7.18
            {
             if(!ValidateDllVersion( wMajor,
                   wMinor,
                   wThird,
                   wBuild,
                   errmsg,
                   (PUCHAR) HwDll[i].szDllFile,
                   3,5,0,0))
             {
              return FALSE;
             }
            }
            */

        }

        /*//add by wangjiang for 增加坐席摘机设置 2003.3.3----Begin
        if( HwDll[i].HwGetBoardType(i) == SHT_16A_CT_PCI
         || HwDll[i].HwGetBoardType(i) == SHT_8A_PCI
         || HwDll[i].HwGetBoardType(i) == SHT_16B_CT_PCI
         || HwDll[i].HwGetBoardType(i) == SHT_8B_PCI
         ||  HwDll[i].HwGetBoardType(i) == SHT_16A
         || HwDll[i].HwGetBoardType(i) == SHP_8AIV
         || HwDll[i].HwGetBoardType(i) == SHP_8AI)
        {*/
        HwDll[i].HwGetUserHookFilterTime = (LPFHw_W_II) GetProcAddress(HwDll[i].hDll, "HwGetUserHookFilterTime");

        if (HwDll[i].HwGetUserHookFilterTime == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetUserHookFilterTime()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //}
        //add by wangjiang for 增加坐席摘机设置 2003.3.3----end

        //masked by wangjiang for Ver4.0 2003.5.20
        //if( HwDll[i].HwGetBoardType(i) != SSM_SHP_8MF
        // && HwDll[i].HwGetBoardType(i) != SSM_SHF_8A_CT_PCI )
        {

            HwDll[i].HwGetFlag = (LPFHw_I_IIIpL) GetProcAddress(HwDll[i].hDll, "HwGetFlag");

            if (HwDll[i].HwGetFlag == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        //+++start+++ added by xxh for SetListenVlmInConf, 2005.11.16
        //masked by xxh for setcontact in conf, 2008.1.31
        //HwDll[i].HwSetFlag= (LPFHw_B_IIII) GetProcAddress(HwDll[i].hDll, "HwSetFlag");
        //added by xxh for setcontact in conf, 2008.1.31
        HwDll[i].HwSetFlag = (LPFHw_B_IIIII) GetProcAddress(HwDll[i].hDll, "HwSetFlag");

        if (HwDll[i].HwSetFlag == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++end+++  added by xxh for SetListenVlmInConf, 2005.11.16

        //if( HwDll[i].HwGetBoardType(i) == SSM_SHT_16A_CT_PCI) //masked by wangjiang for cPCI 2003.4.23
        {
            HwDll[i].HwSetSerialNo = (LPFHw_V_IdW) GetProcAddress(HwDll[i].hDll, "HwSetSerialNo");

            if (HwDll[i].HwSetSerialNo == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetSerialNo()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        //add by wangjiang for 10楼设置总线连接音量 2003.7.23---begin
        HwDll[i].HwGetSpeakVolume = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetSpeakVolume");

        if (HwDll[i].HwGetSpeakVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetSpeakVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //add by wangjiang for 10楼设置总线连接音量 2003.7.23---end


        //if(QueryIsPciBoard(i)) //masked by wangjiang for Ver4.0 2003.5.20
        {
            HwDll[i].HwGetSerialNo = (LPFHw_dW_I) GetProcAddress(HwDll[i].hDll, "HwGetSerialNo");

            if (HwDll[i].HwGetSerialNo == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetSerialNo()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            //add by wangjiang for cPCI 2003.4.23-----begin
            HwDll[i].HwGetDeviceLocation = (LPFHw_B_IpUpU) GetProcAddress(HwDll[i].hDll, "HwGetDeviceLocation");

            if (HwDll[i].HwGetDeviceLocation == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetDeviceLocation()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwReInit812 = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwReInit812");

            if (HwDll[i].HwReInit812 == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwReInit812()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            //add by wangjiang for cPCI 2003.4.23-----end

        }

        //++Start++add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15
        HwDll[i].HwGetDisablePolarReverseFlag = (LPFHw_W_II) GetProcAddress(HwDll[i].hDll, "HwGetDisablePolarReverseFlag");

        if (HwDll[i].HwGetDisablePolarReverseFlag == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetDisablePolarReverseFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //++End++add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15

        //++Start++added by ouyang for spy,2003.7.28
        HwDll[i].HwGetSpyFlag = (LPFHw_B_I) GetProcAddress(HwDll[i].hDll, "HwGetSpyFlag");

        if (HwDll[i].HwGetSpyFlag == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetSpyFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //++End++added by ouyang for spy,2003.7.28

        //+++START+++ added by yxh for 深圳海力邦, 2004.11.15
        HwDll[i].HwGetToneAnalyzeAtRcvFskInfo = (LPFHw_B_IPDW)GetProcAddress(HwDll[i].hDll, "HwGetToneAnalyzeAtRcvFskInfo");

        if (HwDll[i].HwGetToneAnalyzeAtRcvFskInfo == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetToneAnalyzeAtRcvFskInfo()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++ END +++ added by yxh for 深圳海力邦, 2004.11.15


        //+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
        HwDll[i].HwGetCardType = (LPFHw_I_I) GetProcAddress(HwDll[i].hDll, "HwGetCardType");

        if (HwDll[i].HwGetCardType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetCardType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
        //+++START+++ added by helei, merged by jyp for voip-group,2006.12.25
        HwDll[i].HwStartTxIPDataToRtp = (LPFHw_B_IIIPDW)GetProcAddress(HwDll[i].hDll, "HwStartTxIPDataToRtp");

        if (HwDll[i].HwStartTxIPDataToRtp == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwStartTxIPDataToRtp()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwCloseIPChan = (LPFHw_B_II)GetProcAddress(HwDll[i].hDll, "HwCloseIPChan");

        if (HwDll[i].HwCloseIPChan == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwCloseIPChan()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwRegTxIPDataToRtp = (LPFHw_V_BpV)GetProcAddress(HwDll[i].hDll, "HwRegTxIPDataToRtp");

        if (HwDll[i].HwRegTxIPDataToRtp == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwRegTxIPDataToRtp()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwRegRxIPDataFromRtp = (LPFHw_V_BpV)GetProcAddress(HwDll[i].hDll, "HwRegRxIPDataFromRtp");

        if (HwDll[i].HwRegRxIPDataFromRtp == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwRegTxIPDataFromRtp()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStartRxIPDataFromRtp = (LPFHw_B_IIIPDW)GetProcAddress(HwDll[i].hDll, "HwStartRxIPDataFromRtp");

        if (HwDll[i].HwStartRxIPDataFromRtp == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwRegRxDataFromRtp()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwOnRcvOutBandDtmf = (LPFHw_B_IIC)GetProcAddress(HwDll[i].hDll, "HwOnRcvOutBandDtmf");

        if (HwDll[i].HwOnRcvOutBandDtmf == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwOnRcvOutBandDtmf()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwRegCloseIPChanAck = (LPFHw_V_BpV)GetProcAddress(HwDll[i].hDll, "HwRegCloseIPChanAck");

        if (HwDll[i].HwRegCloseIPChanAck == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwRegCloseIPChanAck()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++END+++ added by helei, merged by jyp for voip-group,2006.12.25


        HwDll[i].HwGetWhetherAllowingStateMachineTimeoutInSpyISDN =
            (LPFHw_B_I)GetProcAddress(HwDll[i].hDll, "HwGetWhetherAllowingStateMachineTimeoutInSpyISDN");

        if (HwDll[i].HwGetWhetherAllowingStateMachineTimeoutInSpyISDN == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwGetWhetherAllowingStateMachineTimeoutInSpyISDN()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }


		//+++start+++ added by netwolf for sc-4345
        HwDll[i].HwChange2DMA =
            (LPFHw_B_IIp4345)GetProcAddress(HwDll[i].hDll, "HwChange2DMA");

        if (HwDll[i].HwChange2DMA == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwChange2DMA()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
		//+++ end +++ added by netwolf for sc-4345

        HwDll[i].HwDeviceIOCmd =
            (LPFHw_B_IUC)GetProcAddress(HwDll[i].hDll, "HwDeviceIOCmd");

        if (HwDll[i].HwDeviceIOCmd == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwDeviceIOCmd()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

		HwDll[i].HwDeviceIOCmd2 =
			(LPFHw_B_IPW)GetProcAddress(HwDll[i].hDll, "HwDeviceIOCmd2");

		if (HwDll[i].HwDeviceIOCmd2 == NULL)
		{
			wsprintf(errmsg, "Init error:\"HwDeviceIOCmd2()\" not found! DLL=%s!", HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwDeviceIOSDHLoopBack =
			(LPFHw_B_II)GetProcAddress(HwDll[i].hDll, "HwDeviceIOSDHLoopBack");

		if (HwDll[i].HwDeviceIOSDHLoopBack == NULL)
		{
			wsprintf(errmsg, "Init error:\"HwDeviceIOSDHLoopBack()\" not found! DLL=%s!", HwDll[i].szDllFile);
			return FALSE;
		}

        HwDll[i].HwGetIsAnalogToRec =
            (LPFHw_B_II)GetProcAddress(HwDll[i].hDll, "HwGetIsAnalogToRec");

        if (HwDll[i].HwGetIsAnalogToRec == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwGetIsAnalogToRec()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }


		//+++start+++ added by netwolf for v.34,2010.05.20
		HwDll[i].HwSetChType = (LPFHw_II_FaxVox)GetProcAddress(HwDll[i].hDll, "HwSetChType");
		if(HwDll[i].HwSetChType == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetChType()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		

         HwDll[i].HwSetRecReadOffset =
            (LPFHwSetRecReadOffset)GetProcAddress(HwDll[i].hDll, "HwSetRecReadOffset");

		HwDll[i].HwSetChState = (LPFHw_II_FaxVox)GetProcAddress(HwDll[i].hDll, "HwSetChState");
		if(HwDll[i].HwSetChState == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetChState()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}	
		//+++ end +++ added by netwolf for v.34,2010.05.20


        if (HwDll[i].HwSetRecReadOffset == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwSetRecReadOffset()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
		
				//++start+++add by cyq for iprr and ipra
		HwDll[i].HwUSBKeySerial = 
			(LPFHw_B_IPUSBS)GetProcAddress(HwDll[i].hDll,"HwUSBKeySerial");
		if (HwDll[i].HwUSBKeySerial == NULL)
        {
            wsprintf(errmsg, "Init error:\"HwUSBKeySerial()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
		//++ end +++add by cyq for iprr and ipra
		HwDll[i].HwSetChV8Speed = (LPFHw_II_FaxVox)GetProcAddress(HwDll[i].hDll, "HwSetChV8Speed");
		if(HwDll[i].HwSetChV8Speed == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetChV8Speed()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}		

		HwDll[i].HwIsOctExist = (LPFHw_III_IsOctExist)GetProcAddress(HwDll[i].hDll,"HwIsOctExist");
		if(NULL == HwDll[i].HwIsOctExist)
		{
			wsprintf(errmsg,"Init error: \"HwIsOctExist()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;			
		}

		HwDll[i].HwConnectOctTerms = (LPFHw_III_ConnectOctTerms)GetProcAddress(HwDll[i].hDll,"HwConnectOctTerms");
		if(NULL == HwDll[i].HwConnectOctTerms)
		{
			wsprintf(errmsg,"Init error: \"HwConnectOctTerms()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;					
		}
		
		HwDll[i].HwDisconnectTerms = (LPFHw_III_DisconnectTerms)GetProcAddress(HwDll[i].hDll,"HwDisconnectTerms");
		if(NULL == HwDll[i].HwDisconnectTerms)
		{
			wsprintf(errmsg,"Init error: \"HwDisconnectTerms()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwInitOctBoard = (LPFHw_III_InitOctBoard)GetProcAddress(HwDll[i].hDll,"HwInitOctBoard");
		if(NULL == HwDll[i].HwInitOctBoard)
		{
			wsprintf(errmsg,"Init error: \"HwInitOctBoard()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwResetOctBoard = (LPFHw_III_ResetOctBoard)GetProcAddress(HwDll[i].hDll,"HwResetOctBoard");
		if(NULL == HwDll[i].HwResetOctBoard)
		{
			wsprintf(errmsg,"Init error: \"HwResetOctBoard()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwCloseOctBoard = (LPFHw_III_CloseOctBoard)GetProcAddress(HwDll[i].hDll,"HwCloseOctBoard");
		if(NULL == HwDll[i].HwCloseOctBoard)
		{
			wsprintf(errmsg,"Init error: \"HwCloseOctBoard()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwActiveRtpSession = (LPFHw_III_ActiveRtpSession)GetProcAddress(HwDll[i].hDll,"HwActiveRtpSession");
		if(NULL == HwDll[i].HwActiveRtpSession)
		{
			wsprintf(errmsg,"Init error: \"HwActiveRtpSession()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwDeActiveRtpSession = (LPFHw_II_DeActiveRtpSession)GetProcAddress(HwDll[i].hDll,"HwDeActiveRtpSession");
		if(NULL == HwDll[i].HwDeActiveRtpSession)
		{
			wsprintf(errmsg,"Init error: \"HwDeActiveRtpSession()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwStartCapture = (LPFHw_III_StartCapture)GetProcAddress(HwDll[i].hDll,"HwStartCapture");
		if(NULL == HwDll[i].HwStartCapture)
		{
			wsprintf(errmsg,"Init error: \"HwStartCapture()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwStopCapture = (LPFHw_III_StopCapture)GetProcAddress(HwDll[i].hDll,"HwStopCapture");
		if(NULL == HwDll[i].HwStopCapture)
		{
			wsprintf(errmsg,"Init error: \"HwStopCapture()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;	
		}

		HwDll[i].HwStartRecorder = (LPFHw_III_StartRecorder)GetProcAddress(HwDll[i].hDll, "HwStartRecorder");
		if (NULL == HwDll[i].HwStartRecorder)
		{
			wsprintf(errmsg, "Init error: \"HwStartRecorder()\" not found! DLL=%s!", HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwStopRecorder = (LPFHw_III_StopRecorder)GetProcAddress(HwDll[i].hDll, "HwStopRecorder");
		if (NULL == HwDll[i].HwStopRecorder)
		{
			wsprintf(errmsg, "Init error: \"HwStopRecorder()\" not found! DLL=%s!", HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwSetLoopBack = (LPFHw_I_SetLoopBack)GetProcAddress(HwDll[i].hDll, "HwSetLoopBack");
		if (NULL == HwDll[i].HwSetLoopBack)
		{
			wsprintf(errmsg, "Init error: \"HwSetLoopBack()\" not found! DLL=%s!", HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwSetPTT = (LPFHw_I_SetPTT)GetProcAddress(HwDll[i].hDll, "HwSetPTT");
		if (NULL == HwDll[i].HwSetPTT)
		{
			wsprintf(errmsg, "Init error: \"HwSetPTT()\" not found! DLL=%s!", HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwGetHardwareMessage = (LPFHw_I_GetHardwareMessage)GetProcAddress(HwDll[i].hDll, "HwGetHardwareMessage");
		if(HwDll[i].HwGetHardwareMessage == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwGetHardwareMessage()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwSetOctSyslogLevel = (LPFHW_III_SetOctSyslogLevel)GetProcAddress(HwDll[i].hDll, "HwSetOctSyslogLevel");
		if(HwDll[i].HwSetOctSyslogLevel == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetOctSyslogLevel()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwModifyT38Attribute = (LPFHw_I_ModifyT38Attribute)GetProcAddress(HwDll[i].hDll, "HwModifyT38Attribute");
		if(HwDll[i].HwModifyT38Attribute == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwModifyT38Attribute()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwAddMemToList = (LPFHw_I_AddMemToList)GetProcAddress(HwDll[i].hDll, "HwAddMemToList");
		if(HwDll[i].HwAddMemToList == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwAddMemToList()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwStartPlayList = (LPFHw_I_StartPlayList)GetProcAddress(HwDll[i].hDll, "HwStartPlayList");
		if(HwDll[i].HwStartPlayList == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwStartPlayList)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwFreeIndexData = (LPFHw_I_FreeIndexData)GetProcAddress(HwDll[i].hDll, "HwFreeIndexData");
		if(HwDll[i].HwFreeIndexData == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwFreeIndexData)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
	
		HwDll[i].HwSetHookVT = (LPFHw_B_IIDWDWB)GetProcAddress(HwDll[i].hDll, "HwSetHookVT");
		if(HwDll[i].HwSetHookVT == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwSetHookVT)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwSetLineFeed = (LPFHw_B_IIW)GetProcAddress(HwDll[i].hDll, "HwSetLineFeed");
		if(HwDll[i].HwSetLineFeed == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwSetLineFeed)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
	
		HwDll[i].HwReloadCfg = (LPFHw_B_V)GetProcAddress(HwDll[i].hDll, "HwReloadCfg");
		if(HwDll[i].HwReloadCfg == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwReloadCfg)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwStartSendRFC2833 = (LPFHw_I_IIICpC)GetProcAddress(HwDll[i].hDll, "HwStartSendRFC2833");
		if(HwDll[i].HwStartSendRFC2833 == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwStartSendRFC2833)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwStopSendRFC2833 = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwStopSendRFC2833");
		if(HwDll[i].HwStopSendRFC2833 == NULL)
		{
			wsprintf(errmsg,"Init error: \"(HwStopSendRFC2833)\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwChangeFaxMode= (LPFHw_I_ChangeFaxMode)GetProcAddress(HwDll[i].hDll, "HwChangeFaxMode");
        if(HwDll[i].HwChangeFaxMode == NULL)
        {
        	wsprintf(errmsg,"Init error: \"(HwChangeFaxMode)\" not found! DLL=%s!",HwDll[i].szDllFile);
        	return FALSE;
        }
#ifdef S905X_LINUX
			HwDll[i].HwSend2833DT = (LPFHw_V_IIC)GetProcAddress(HwDll[i].hDll, "HwSend2833DT");
			if(HwDll[i].HwSend2833DT == NULL)
			{
				wsprintf(errmsg,"Init error: \"HwSend2833DT()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}

			HwDll[i].HwCheckRTPTimeOut = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwCheckRTPTimeOut");
			if(HwDll[i].HwCheckRTPTimeOut == NULL)
			{
				wsprintf(errmsg,"Init error: \"HwCheckRTPTimeOut()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}

			HwDll[i].HwSetRTPTimeout = (LPFHw_I_I)GetProcAddress(HwDll[i].hDll, "HwSetRTPTimeout");
			if (HwDll[i].HwSetRTPTimeout == NULL)
			{
				wsprintf(errmsg,"Init error: \"HwSetRTPTimeout()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}

			HwDll[i].HwResetRTPTime = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwResetRTPTime");
			if(HwDll[i].HwResetRTPTime == NULL)
			{
				printf("cejin..\n");
				wsprintf(errmsg,"Init error: \"HwResetRTPTime()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}

			HwDll[i].HwSetDSCP = (LPFHw_I_I)GetProcAddress(HwDll[i].hDll, "HwSetDSCP");
			if (HwDll[i].HwSetDSCP == NULL)
			{
				wsprintf(errmsg,"Init error: \"HwSetDSCP()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}

			HwDll[i].HwSetEncrypt = (LPFHw_V_IIUCUC)GetProcAddress(HwDll[i].hDll, "HwSetEncrypt");
			if (HwDll[i].HwSetEncrypt == NULL)
			{
				wsprintf(errmsg,"Init error: \"HwSetEncrypt()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}

			HwDll[i].HwSetSRTP = (LPFHw_SRTPMessage)GetProcAddress(HwDll[i].hDll, "HwSetSRTP");
			if (HwDll[i].HwSetSRTP == NULL)
			{
				wsprintf(errmsg,"Init error: \"HwSetSRTP()\" not found! DLL=%s!",HwDll[i].szDllFile);
				return FALSE;
			}
#endif
   }

    return TRUE;
}

#ifdef OS_UNIX
void HwDelayIntTime(int nBId)
{
    return HwDll[nBId].HwDelayIntTime(nBId);
}

#endif

BOOL HwInitBoard(int nBId, int nSysIntTime, int nIntNo, BOOL bOpenClock, LPSTR szCfgFile)
{
    //add by wangjiang 2002.10.11 for CPCI ---begin
    static char szCfg2[256];

    if (szCfgFile != NULL)
        lstrcpy(szCfg2, szCfgFile);

    //add by wangjiang 2002.10.11 for CPCI ---end

    //return HwDll[nBId].HwInitBoard(nBId, nSysIntTime, nIntNo, bOpenClock, szCfgFile);
    return HwDll[nBId].HwInitBoard(nBId, nSysIntTime, nIntNo, bOpenClock, szCfg2); //changed by wangjiang for CPCI 2002.10.11
}

//+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
int HwGetCardType(int nBId)
{
    return HwDll[nBId].HwGetCardType(nBId);
}

//+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14

void HwCloseBoard(int nBId)
{
    HwDll[nBId].HwCloseBoard(nBId);
}

void HwRegisterFun(int nBId, int nIndex, PFNONSYSTODLLMSG pfn)
{
    HwDll[nBId].HwRegisterFun(nBId, nIndex, pfn);
}

int HwIsr(int nBId)
{
    return HwDll[nBId].HwIsr(nBId);
}

//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
void HwOnRecBitFlow(int nBId, LPVOID p)
{
	HwDll[nBId].HwOnRecBitFlow(nBId, p);
}

void HwOnRecRawData(int nBId, LPVOID p)
{
	HwDll[nBId].HwOnRecRawData(nBId, p);
}
//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09

void HwSuspendClock(int nBId, BOOL bSuspend)
{
    HwDll[nBId].HwSuspendClock(nBId, bSuspend);
}


int HwGetMaxCh(int nBId)
{
    return HwDll[nBId].HwGetMaxCh(nBId);
}

void HwGetErrMsg(int nBId, LPSTR errmsg)
{
    HwDll[nBId].HwGetErrMsg(nBId, errmsg);
}

//RETURN:
// 0 = SHP-8U
// 1 = SHP-8AIV
// 2 = SHT-16A
int HwGetBoardType(int nBId)
{
    return HwDll[nBId].HwGetBoardType(nBId);
}

//RETURN:
// 0 = ANALOG_CH,
// 1 = INTER_CH,
// 2 = USER_CH,
// 3 = REC_CH,
// 4 = SS1_CH,
// 5 = FAX_CH,
// 6 = TUP_CH
int HwGetChType(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetChType(nBId, nBCh);
}

//RETURN:
// 0 = A_LAW_ONLY
// 1 = U_LAW_ONLY
// 2 = A_U_ADPCM
//  -1
int HwGetCodecType(int nBId, int nBCh)
{
    //return HwDll[nBId].HwGetCodecType(nBId,nBCh); // masked by xxb 07.16.2001

    // appended by xxb 07.16.2001 ++++++
    if (HwDll[nBId].HwGetCodecType)
        return HwDll[nBId].HwGetCodecType(nBId, nBCh);

    return -1;

    // appended by xxb 07.16.2001 ------
}


BOOL HwQueryOp(int nBId, int nBCh, int nQueryType)
{
    return HwDll[nBId].HwQuery(nQueryType, nBId, nBCh);
}

// appended by xxb 07.16.2001 ++++++
// only used by fax
int HwGetBoardState(int nBId)
{
    return HwDll[nBId].HwGetBoardState(nBId);

}

// appended by xxb 07.16.2001 ++++++


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@ PLAY OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// int  HwGetDfltPlayCodec(int nBId, int nBCh);
// void HwSetPlayVolume(int nBId, int nBCh, int nVolume);
// void HwSetDSPF(int nBId, int nBCh, BOOL bDspf);
// void HwSetBISPF(int nBId, int nBCh, BOOL bBispf);
// BOOL HwGetDSPF(int nBId, int nBCh);
// BOOL HwGetBISPF(int nBId, int nBCh);
// void HwStartPlay(int nBId, int nBCh, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset, int nFormat);
// void HwStopPlay(int nBId, int nBCh);
// DWORD HwGetPlayedLen(int nBId, int nBCh);
// DWORD HwGetPlayOffset(int nBId, int nBCh);
// void HwSetStopPlayOffset(int nBId, int nBCh, DWORD dwStopPlayOffset);
// int  HwChkPlay(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpPlayProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpPlay)) tot++;
        }

        if (!tot) continue; //no channel supporting play-operation

        //add mjb for op-playdest 2002.08.29
        HwDll[i].HwSetPlayDest = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetPlayDest");

        if (HwDll[i].HwSetPlayDest == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetPlayDest()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetDfltPlayCodec = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetDfltPlayCodec");

        if (HwDll[i].HwGetDfltPlayCodec == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetDfltPlayCodec()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwSetPlayVolume = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetPlayVolume");

        if (HwDll[i].HwSetPlayVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetPlayVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStartPlay = (LPFHw_V_IIIpV) GetProcAddress(HwDll[i].hDll, "HwStartPlay");

        if (HwDll[i].HwStartPlay == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStartPlay()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStopPlay = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStopPlay");

        if (HwDll[i].HwStopPlay == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStopPlay()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetPlayedLen = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetPlayedLen");

        if (HwDll[i].HwGetPlayedLen == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetPlayedLen()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetPlayOffset = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetPlayOffset");

        if (HwDll[i].HwGetPlayOffset == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetPlayOffset()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }


        HwDll[i].HwSetStopPlayOffset = (LPFHw_V_IIdW) GetProcAddress(HwDll[i].hDll, "HwSetStopPlayOffset");

        if (HwDll[i].HwSetStopPlayOffset == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetStopPlayOffset()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        /*
        HwDll[i].HwChkPlay = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwChkPlay");
        if(HwDll[i].HwChkPlay == NULL)
        {
         wsprintf(errmsg,"Init error: \"HwChkPlay()\" not found! DLL=%s!",HwDll[i].szDllFile);
         return FALSE;
        }
        */

        HwDll[i].HwGetHSPF = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetHSPF");

        if (HwDll[i].HwGetHSPF == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetHSPF()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRxDtmf)) tot++;
        }

        if (tot)   //at least 1 channel supporting RxDtmf
        {
            HwDll[i].HwSetDSPF = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSetDSPF");

            if (HwDll[i].HwSetDSPF == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetDSPF()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetDSPF = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetDSPF");

            if (HwDll[i].HwGetDSPF == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetDSPF()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwSetDTMFStopPlayCharSet = (LPFHw_I_IIpC) GetProcAddress(HwDll[i].hDll, "HwSetDTMFStopPlayCharSet");

            if (HwDll[i].HwSetDTMFStopPlayCharSet == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetDTMFStopPlayCharSet()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetDTMFStopPlayCharSet = (LPFHw_I_IIpC) GetProcAddress(HwDll[i].hDll, "HwGetDTMFStopPlayCharSet");

            if (HwDll[i].HwGetDTMFStopPlayCharSet == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetDTMFStopPlayCharSet()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        //added by mjb for 放音上总线的数据是否录回来 2003.01.14
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRecBack)) tot++;
        }

        if (tot)
        {
            //数字卡
            //added by mjb for 放音上总线的数据是否录回来 2003.01.14
            HwDll[i].HwSetRecBack = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetRecBack");

            if (HwDll[i].HwSetRecBack == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetRecBack()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpBargeIn)) tot++;
        }

        if (tot)   //at least 1 channel bargein
        {
            HwDll[i].HwSetBISPF = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSetBISPF");

            if (HwDll[i].HwSetBISPF == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetBISPF()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetBISPF = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetBISPF");

            if (HwDll[i].HwGetBISPF == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetBISPF()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

//add mjb for op-playdest 2002.08.29]
void HwSetPlayDest(int nBId, int nBCh, int nSelDest)
{
    HwDll[nBId].HwSetPlayDest(nBId, nBCh, nSelDest);
    return;
}

//added by mjb for 放音上总线的数据是否录回来 2003.01.14
void HwSetRecBack(int nBId, int nBCh, int nRecBack)
{
    HwDll[nBId].HwSetRecBack(nBId, nBCh, nRecBack);
    return;
}

int HwGetDfltPlayCodec(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetDfltPlayCodec(nBId, nBCh);
}


//PARAMETERS:
// nVolume: linear playing volume, scale=-7~6, default=0=0DB, 1=+3DB, -7=quiet
void HwSetPlayVolume(int nBId, int nBCh, int nVolume)
{
    HwDll[nBId].HwSetPlayVolume(nBId, nBCh, nVolume);
}

void HwSetDSPF(int nBId, int nBCh, BOOL bDspf)
{
    HwDll[nBId].HwSetDSPF(nBId, nBCh, bDspf);
}

BOOL HwGetHSPF(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetHSPF(nBId, nBCh);
}

BOOL HwGetDSPF(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetDSPF(nBId, nBCh);
}

void HwSetBISPF(int nBId, int nBCh, BOOL bBispf)
{
    HwDll[nBId].HwSetBISPF(nBId, nBCh, bBispf);
}

BOOL HwGetBISPF(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetBISPF(nBId, nBCh);
}

int HwSetDTMFStopPlayCharSet(int nBId, int nBCh, LPCSTR lpstrDtmfCharSet)
{
    return HwDll[nBId].HwSetDTMFStopPlayCharSet(nBId, nBCh, (LPSTR)lpstrDtmfCharSet);
}

int HwGetDTMFStopPlayCharSet(int nBId, int nBCh, LPSTR lpstrDtmfCharSet)
{
    return HwDll[nBId].HwGetDTMFStopPlayCharSet(nBId, nBCh, lpstrDtmfCharSet);
}

//int WINAPI HwStartPlay(int nBId,int nBCh,int nFormat,PVOICEIOINFO ppbi)
void HwStartPlay(int nBId, int nBCh, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset, int nFormat)
{
    PCH_INFO pChInfo = &Board[nBId].pCh[nBCh];
    PVOICEIOINFO ppbi = &pChInfo->PlayOp.PlayBufferInfo;

    //ppbi->dwEndOffset = 0xFFFFFFFF;
    ppbi->dwFlag = BUF_STREAM;
    ppbi->pucBuffer = pBuf;
    ppbi->dwBufSize = dwBufSize;
    ppbi->dwNextOffset = dwStartOffset;
    HwDll[nBId].HwStartPlay(nBId, nBCh, nFormat, ppbi);
}

void HwStopPlay(int nBId, int nBCh)
{
    HwDll[nBId].HwStopPlay(nBId, nBCh);
}

DWORD HwGetPlayedLen(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetPlayedLen(nBId, nBCh);
}

DWORD HwGetPlayOffset(int nBId, int nBCh)
{
    PCH_INFO pChInfo = &Board[nBId].pCh[nBCh];
    PVOICEIOINFO ppbi = &pChInfo->PlayOp.PlayBufferInfo;
    return ppbi->dwNextOffset;
    //return HwDll[nBId].HwGetPlayOffset(nBId, nBCh);
}

//PARAMETERS:
// dwStopPlayOffset: stop-play offset in play buffer
//NOTE:
// Offset of stoping play must be great than or equal to 0 and less than BufferSize.
// Any value outside the scope specified above will be considered by driver as message of
// loop-playing command.
void HwSetStopPlayOffset(int nBId, int nBCh, DWORD dwStopPlayOffset)
{
    //HwDll[nBId].HwSetStopPlayOffset(nBId, nBCh, dwStopPlayOffset);
    PCH_INFO pChInfo = &Board[nBId].pCh[nBCh];
    PVOICEIOINFO ppbi = &pChInfo->PlayOp.PlayBufferInfo;

    ppbi->dwEndOffset = dwStopPlayOffset;
}

//RETURN:
// 0=CHKPLAY_PLAYING: playing
// 1=CHKPLAY_NORMAL_END: all data has been finished
// 2=CHKPLAY_DTMF_END: play operation is stopped by DTMF key
// 3=CHKPLAY_BURGEIN: play operation is stopped by barging in voice

int HwChkPlay(int nBId, int nBCh)
{
    //return HwDll[nBId].HwChkPlay(nBId, nBCh);
    return 0;
}






//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@ RECORD OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// int  HwGetDfltRecCodec(int nBId, int nBCh);
// void HwSetRecVolume(int nBId, int nBCh, int nVolume);
// void HwSetRecMixer(int nBId, int nBCh, BOOL bRecMixer, int nVolume);
// BOOL HwGetRecMixer(int nBId, int nBCh, int* pnVolume);
// void HwStartRecord(int nBId, int nBCh, LPBYTE pBuf, DWORD dwSize, DWORD dwStartOffset, int nCodec);
// void HwStopRecord(int nBId, int nBCh);
// DWORD HwGetRecOffset(int nBId, int nBCh);
// DWORD HwGetRecordedLen(int nBId, int nBCh);
// void HwSetRecAGC(int nBId, int nBCh, BOOL bEnable);
// BOOL HwGetRecAGCSwitch(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpRecProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRecord)) tot++;
        }

        if (!tot) continue; //no channel supporting play-operation

        HwDll[i].HwGetDfltRecCodec = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetDfltRecCodec");

        if (HwDll[i].HwGetDfltRecCodec == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetDfltRecCodec()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwSetRecVolume = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetRecVolume");

        if (HwDll[i].HwSetRecVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetRecVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStartRecord = (LPFHw_V_IIpYdWdWI) GetProcAddress(HwDll[i].hDll, "HwStartRecord");

        if (HwDll[i].HwStartRecord == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStartRecord()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStopRecord = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStopRecord");

        if (HwDll[i].HwStopRecord == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStopRecord()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetRecOffset = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetRecOffset");

        if (HwDll[i].HwGetRecOffset == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetRecOffset()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetRecordedLen = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetRecordedLen");

        if (HwDll[i].HwGetRecordedLen == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetRecordedLen()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

		//+++start+++	added by wangfeng for synIPR, 2011.06.29
		HwDll[i].HwIPRRecData = (LPFHw_V_IpVoid) GetProcAddress(HwDll[i].hDll, "HwIPRRecData");
		if(HwDll[i].HwIPRRecData == NULL)
		{
			wsprintf(errmsg, "Init error: \"HwIPRRecData()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
		}

		HwDll[i].HwIPRGetRecVlm = (LPFHw_V_IIpNpN) GetProcAddress(HwDll[i].hDll, "HwIPRGetRecVlm");
		if(HwDll[i].HwIPRGetRecVlm == NULL)
		{
			wsprintf(errmsg, "Init error: \"HwIPRGetRecVlm()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
		}

		HwDll[i].HwIPRGetMixerType = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwIPRGetMixerType");
		if(HwDll[i].HwIPRGetMixerType == NULL)
		{
			wsprintf(errmsg, "Init error: \"HwIPRGetMixerType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
		}

		HwDll[i].HwIPRGetInBandDTMFChk = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwIPRGetInBandDTMFChk");
		if(HwDll[i].HwIPRGetInBandDTMFChk == NULL)
		{
			wsprintf(errmsg, "Init error: \"HwIPRGetInBandDTMFChk()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
		}
		//+++ end +++	added by wangfeng for synIPR, 2011.06.29

        HwDll[i].HwChkRecord = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwChkRecord");

        if (HwDll[i].HwChkRecord == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwChkRecord()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++start+++ added by xxh for 10f, 2004.5.16
        HwDll[i].HwSetNoModuleChBusRec = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetNoModuleChBusRec");

        if (HwDll[i].HwSetNoModuleChBusRec == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetNoModuleChBusRec\" not found! DLL=%s", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetNoModuleChBusRec = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetNoModuleChBusRec");

        if (HwDll[i].HwGetNoModuleChBusRec == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetNoModuleChBusRec\" not found! DLL=%s", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++end+++  added by xxh for 10f, 2004.5.16

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOp(i, ch, HW_QUERY_OpRecAGC)) tot++;

        if (tot)
        {
            HwDll[i].HwSetRecAGC = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSetRecAGC");

            if (HwDll[i].HwSetRecAGC == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetRecAGC()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetRecAGCSwitch = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetRecAGCSwitch");

            if (HwDll[i].HwGetRecAGCSwitch == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetRecAGCSwitch()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOp(i, ch, HW_QUERY_OpSetRecMixer)) tot++;

        if (tot)
        {
            HwDll[i].HwSetRecMixer = (LPFHw_V_IIBI) GetProcAddress(HwDll[i].hDll, "HwSetRecMixer");

            if (HwDll[i].HwSetRecMixer == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetRecMixer()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetRecMixer = (LPFHw_B_IIpN) GetProcAddress(HwDll[i].hDll, "HwGetRecMixer");

            if (HwDll[i].HwGetRecMixer == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetRecMixer()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }


//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
            /*   //+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
               HwDll[i].HwSetG729RecMixer = (LPFHw_V_IIBI) GetProcAddress(HwDll[i].hDll, "HwSetG729RecMixer");
               if(HwDll[i].HwSetG729RecMixer == NULL)
               {
                wsprintf(errmsg,"Init error: \"HwSetG729RecMixer()\" not found! DLL=%s!",HwDll[i].szDllFile);
                return FALSE;
               }
            */          //+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRxDtmf)) tot++;
        }

        if (tot)   //at least 1 channel supporting RxDtmf
        {
            /*
            HwDll[i].HwSetDSRF = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSetDSRF");
            if(HwDll[i].HwSetDSRF == NULL)
            {
             wsprintf(errmsg,"Init error: \"HwSetDSRF()\" not found! DLL=%s!",HwDll[i].szDllFile);
             return FALSE;
            }

            HwDll[i].HwGetDSRF = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetDSRF");
            if(HwDll[i].HwGetDSRF == NULL)
            {
             wsprintf(errmsg,"Init error: \"HwGetDSRF()\" not found! DLL=%s!",HwDll[i].szDllFile);
             return FALSE;
            }*/
            HwDll[i].HwGetHSRF = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetHSRF");

            if (HwDll[i].HwGetHSRF == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetHSRF()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwSetDTMFStopRecCharSet = (LPFHw_I_IIpC) GetProcAddress(HwDll[i].hDll, "HwSetDTMFStopRecCharSet");

            if (HwDll[i].HwSetDTMFStopRecCharSet == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetDTMFStopRecCharSet()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetDTMFStopRecCharSet = (LPFHw_I_IIpC) GetProcAddress(HwDll[i].hDll, "HwGetDTMFStopRecCharSet");

            if (HwDll[i].HwGetDTMFStopRecCharSet == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetDTMFStopRecCharSet()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            // void WINAPI HwSetRecListen(int nBId, int nBCh, void *pvoid)
            HwDll[i].HwSetRecListen = (LPFHw_V_IIpV) GetProcAddress(HwDll[i].hDll, "HwSetRecListen");

            if (HwDll[i].HwSetRecListen == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetRecListen()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    // Appended by xxb,2002.10.24 ++++
    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpMp3Rec)) tot++;
        }

        if (!tot) continue; //no channel supporting play-operation

        HwDll[i].HwStartMp3Record = (LPFHw_V_IIIpYdWdWI) GetProcAddress(HwDll[i].hDll, "HwStartMp3Record");

        if (HwDll[i].HwStartMp3Record == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStartMp3Record()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStopMp3Record = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStopMp3Record");

        if (HwDll[i].HwStopMp3Record == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStopMp3Record()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetMp3RecOffset = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetMp3RecOffset");

        if (HwDll[i].HwGetMp3RecOffset == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetMp3RecOffset()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetMp3RecordedLen = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetMp3RecordedLen");

        if (HwDll[i].HwGetMp3RecordedLen == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetMp3RecordedLen()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwSetMp3RecVolume = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetMp3RecVolume");

        if (HwDll[i].HwSetMp3RecVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetMp3RecVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwChkMp3Record = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwChkMp3Record");

        if (HwDll[i].HwChkMp3Record == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwChkMp3Record()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOp(i, ch, HW_QUERY_OpRecAGC)
                    && HwQueryOp(i, ch, HW_QUERY_OpMp3Rec)) tot++;

        if (tot)
        {
            HwDll[i].HwSetMp3RecAGC = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSetMp3RecAGC");

            if (HwDll[i].HwSetMp3RecAGC == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetMp3RecAGC()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetMp3RecAGCSwitch = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetMp3RecAGCSwitch");

            if (HwDll[i].HwGetMp3RecAGCSwitch == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetMp3RecAGCSwitch()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    // Appended by xxb,2002.10.24 ----

    //+++start+++ added by cxq for gsm, 2006.12.26
    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpGsmRec)) tot++;
        }

        if (!tot) continue; //no channel supporting play-operation

        HwDll[i].HwStartGsmRecord = (LPFHw_V_IIIpYdWdWI) GetProcAddress(HwDll[i].hDll, "HwStartGsmRecord");

        if (HwDll[i].HwStartGsmRecord == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStartGsmRecord()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwStopGsmRecord = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStopGsmRecord");

        if (HwDll[i].HwStopGsmRecord == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwStopGsmRecord()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwSetGsmRecVolume = (LPFHw_V_III) GetProcAddress(HwDll[i].hDll, "HwSetGsmRecVolume");

        if (HwDll[i].HwSetGsmRecVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetGsmRecVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
    }

    //+++ end +++ added by cxq for gsm, 2006.12.26

    return TRUE;
}



int HwGetDfltRecCodec(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetDfltRecCodec(nBId, nBCh);
}

//+++end+++  added by xxh for 10f, 2004.5.16
void HwSetNoModuleChBusRec(int nBId, int nBCh, int nBusRec)
{
    HwDll[nBId].HwSetNoModuleChBusRec(nBId, nBCh, nBusRec);
}

//+++end+++  added by xxh for 10f, 2004.5.16

void HwSetRecVolume(int nBId, int nBCh, int nVolume)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

    pCh->RecOp.nRecVolume = nVolume;

    if (p->nCodec == MP3
            && p->bEnMp3Rec == 1
            && p->nRecType != REC_NULL)
    {
        //+++start+++ added by xxh for 10f, 2004.5.16
        if (p->bNoModuleChBusRec && nVolume == -7)
        {
            nVolume     = 0;
            pCh->RecOp.nRecVolume = 0;
        }

        //+++end+++  added by xxh for 10f, 2004.5.16
        HwDll[nBId].HwSetMp3RecVolume(nBId, nBCh, nVolume);
    }

    //+++start+++ added by cxq for gsm, 2006.12.26
    else if (p->nCodec == GSM
             && p->bEnGsmRec
             && p->nRecType != REC_NULL)
    {
        //+++start+++ added by xxh for 10f, 2004.5.16
        if (p->bNoModuleChBusRec && nVolume == -7)
        {
            nVolume     = 0;
            pCh->RecOp.nRecVolume = 0;
        }

        //+++end+++  added by xxh for 10f, 2004.5.16
        HwDll[nBId].HwSetGsmRecVolume(nBId, nBCh, nVolume);
    }

    //+++ end +++ added by cxq for gsm, 2006.12.26
    else
    {
        //+++start+++ added by xxh for 10f, 2004.5.16
        if (p->bNoModuleChBusRec)
        {
            nVolume   = -7;
            p->nRecVolume = -7;
        }

        //+++end+++  added by xxh for 10f, 2004.5.16
        HwDll[nBId].HwSetRecVolume(nBId, nBCh, nVolume);
    }
}

void HwSetRecMixer(int nBId, int nBCh, BOOL bRecMixer, int nVolume)
{
    HwDll[nBId].HwSetRecMixer(nBId, nBCh, bRecMixer, nVolume);
}

//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
//+++START+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
// void HwSetG729RecMixer(int nBId, int nBCh, BOOL bRecMixer, int nVolume)
// {
//  HwDll[nBId].HwSetG729RecMixer(nBId, nBCh, bRecMixer, nVolume);
// }
//+++END+++added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647

//RETURN:
// TRUE: record mixer is enabled
// FALSE: record mixer is disabled
BOOL HwGetRecMixer(int nBId, int nBCh, int* pnVolume)
{
    return HwDll[nBId].HwGetRecMixer(nBId, nBCh, pnVolume);
}

/*
void HwSetDSRF(int nBId, int nBCh, BOOL bDspf)
{
 HwDll[nBId].HwSetDSRF(nBId, nBCh, bDspf);
}

BOOL HwGetDSRF(int nBId, int nBCh)
{
 return HwDll[nBId].HwGetDSRF(nBId, nBCh);
}
*/

BOOL HwGetHSRF(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetHSRF(nBId, nBCh);
}

int HwChkRecord(int nBId, int nBCh)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

    if (p->nCodec == MP3 && p->bEnMp3Rec == 1) // Appended by xxb,2002.10.24
        return HwDll[nBId].HwChkMp3Record(nBId, nBCh);
    else
        return HwDll[nBId].HwChkRecord(nBId, nBCh);
}

int HwSetDTMFStopRecCharSet(int nBId, int nBCh, LPCSTR lpstrDtmfCharSet)
{
    return HwDll[nBId].HwSetDTMFStopRecCharSet(nBId, nBCh, (LPSTR)lpstrDtmfCharSet);
}

int HwGetDTMFStopRecCharSet(int nBId, int nBCh, LPSTR lpstrDtmfCharSet)
{
    return HwDll[nBId].HwGetDTMFStopRecCharSet(nBId, nBCh, lpstrDtmfCharSet);
}

void HwStartRecord(int nBId, int nBCh, LPBYTE pBuf, DWORD dwSize, DWORD dwStartOffset, int nCodec)
{
    BOOL bAGCSwitch;
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    //+++START+++ added by helei, merged by jyp for voip-group,2007.1.8
    PBOARD_INFO pB = &Board[nBId];
    //+++ END +++ added by helei, merged by jyp for voip-group,2007.1.8
    PREC_OP  p = &pCh->RecOp;

	//start add by cy for recagc switch 2011.4.15
	if(Board[nBId].nAutoRecAgcSwitch!=0xffff)
		SetRecAGC(pCh,Board[nBId].nAutoRecAgcSwitch);
	//end add by cy for recagc switch 2011.4.15

    if (nCodec == MP3 && p->bEnMp3Rec == 1) // Appended by xxb,2002.10.24
    {
        HwDll[nBId].HwStartMp3Record(nBId, nBCh, pCh->BusOp.nToBusCh, pBuf, dwSize, dwStartOffset, nCodec);

        //Appended by xxb,2002.10.31 ++++
        bAGCSwitch = HwDll[nBId].HwGetRecAGCSwitch(nBId, nBCh);
        HwDll[nBId].HwSetMp3RecAGC(nBId, nBCh, bAGCSwitch);//Modified by xxb,2002.11.01

        //+++start+++ added by xxh for 10f, 2004.5.16

        if (pCh->RecOp.bNoModuleChBusRec && pCh->RecOp.nRecVolume == -7)
            pCh->RecOp.nRecVolume = 0;

        //+++end+++  added by xxh for 10f, 2004.5.16

        HwDll[nBId].HwSetMp3RecVolume(nBId, nBCh, pCh->RecOp.nRecVolume);

        //Appended by xxb,2002.10.31 ----
    }

    //+++start+++ added by cxq for gsm, 2006.12.26
// else if(nCodec==GSM && !Board[pAppCh[nBCh].nBId].bRunAsSpy)
    /*DTP卡GSM录音的下总线由dsp自动完成，无需指定,故应该使用HwStartRecord的格式。
    但是由于A3中没有板卡型号的信息，只有在hwdll中将HwStartGsmRecord转化为HwStartRecord命令*/
    else if (nCodec == GSM) //modified by jyp, for SC-1271, 2008-7-2
    {
        HwDll[nBId].HwStartGsmRecord(nBId, nBCh, pCh->BusOp.nToBusCh, pBuf, dwSize, dwStartOffset, pCh->RecOp.nRecVolume);
    }

    //+++ end +++ added by cxq for gsm, 2006.12.26
    else
        HwDll[nBId].HwStartRecord(nBId, nBCh, pBuf, dwSize, dwStartOffset, nCodec);

    pCh->RecOp.nHwRecording = 1;//added by xxb, for 增加硬件在同一中断时间内停止启动命令的防错保护,2004.07.14
}

void HwStopRecord(int nBId, int nBCh)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

	//start add by cy for recagc switch 2011.4.15
	if(Board[nBId].nAutoRecAgcSwitch!=0xffff)
		SetRecAGC(pCh,4);//5311修改为初始化dst板卡直流分离打开。
	//end add by cy for recagc switch 2011.4.15
	
    if (p->nCodec == MP3 && p->bEnMp3Rec == 1) // Appended by xxb,2002.10.24
        HwDll[nBId].HwStopMp3Record(nBId, nBCh);
    else if (p->nCodec == GSM && p->bEnGsmRec)//added by cxq for gsm, 2006.12.26
        HwDll[nBId].HwStopGsmRecord(nBId, nBCh);
    else
        HwDll[nBId].HwStopRecord(nBId, nBCh);
}

DWORD HwGetRecOffset(int nBId, int nBCh)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

    if (p->nCodec == MP3 && p->bEnMp3Rec == 1) // Appended by xxb,2002.10.24
        return HwDll[nBId].HwGetMp3RecOffset(nBId, nBCh);
    else
        return HwDll[nBId].HwGetRecOffset(nBId, nBCh);

}

DWORD HwGetRecordedLen(int nBId, int nBCh)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

    if (p->nCodec == MP3 && p->bEnMp3Rec == 1) // Appended by xxb,2002.10.24
        return HwDll[nBId].HwGetMp3RecordedLen(nBId, nBCh);
    else
        return HwDll[nBId].HwGetRecordedLen(nBId, nBCh);
}

//+++start+++	added by wangfeng for synIPR, 2011.06.29
void HwIPRRecData(int nBId, PFIFOMSGITEM pItem)
{
	HwDll[nBId].HwIPRRecData(nBId, pItem);
}

void HwIPRGetRecVlm(int nBId, int nBCh, int* pnRecPriVlm, int* pnRecSecVlm)
{
	HwDll[nBId].HwIPRGetRecVlm(nBId, nBCh, pnRecPriVlm, pnRecSecVlm);
}

HWDLL_CPP int HwIPRGetMixerType(int nBId, int nBCh)
{
	return HwDll[nBId].HwIPRGetMixerType(nBId, nBCh);
}

HWDLL_CPP BOOL HwIPRGetInBandDTMFChk(int nBId, int nBCh)
{
	return HwDll[nBId].HwIPRGetInBandDTMFChk(nBId, nBCh);
}
//+++ end +++	added by wangfeng for synIPR, 2011.06.29
//+++start+++ added by netwolf for SynIPR USBKey,2011.07.20
HWDLL_CPP WORD HwGetAuthChNum(int nBId)
{
	return HwDll[nBId].HwGetAuthChNum(nBId);
}
//+++ end +++ added by netwolf for SynIPR USBKey,2011.07.20

HWDLL_CPP BOOL HwGetAuthExpired(int nBId)
{
	return HwDll[nBId].HwGetAuthExpired(nBId);
}

//void HwSetRecAGC(int nBId, int nBCh, BOOL bEnable)	//masked by wangfeng for sc-4650, 2010.04.30
void HwSetRecAGC(int nBId, int nBCh, int nAGCSwitch)	//added by wangfeng for sc-4650, 2010.04.30
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

    if (p->nCodec == MP3
            && p->bEnMp3Rec == 1
            && p->nRecType != REC_NULL) // Appended by xxb,2002.10.24
        //HwDll[nBId].HwSetMp3RecAGC(nBId, nBCh, bEnable);	//masked by wangfeng for sc-4650, 2010.04.30
		HwDll[nBId].HwSetMp3RecAGC(nBId, nBCh, nAGCSwitch);	//added by wangfeng for sc-4650, 2010.04.30
    else
        //HwDll[nBId].HwSetRecAGC(nBId, nBCh, bEnable);	//masked by wangfeng for sc-4650, 2010.04.30
		HwDll[nBId].HwSetRecAGC(nBId, nBCh, nAGCSwitch);	//added by wangfeng for sc-4650, 2010.04.30
}

BOOL HwGetRecAGCSwitch(int nBId, int nBCh)
{
    PCH_INFO pCh = &Board[nBId].pCh[nBCh];
    PREC_OP  p = &pCh->RecOp;

    if (p->nCodec == MP3
            && p->bEnMp3Rec == 1)
    {
        return HwDll[nBId].HwGetMp3RecAGCSwitch(nBId, nBCh);
    }
    else
    {
        return HwDll[nBId].HwGetRecAGCSwitch(nBId, nBCh);
    }
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@   RxDTMF OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpRxDtmfProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRxDtmf)) tot++;
        }

        if (tot)
        {
            /*
            HwDll[i].HwGetDT = (LPFHw_I_IIpC)GetProcAddress(HwDll[i].hDll, "HwGetDT");
            if( HwDll[i].HwGetDT == NULL )
            {
             wsprintf(errmsg,"Init error: \"HwGetDT()\" not found! DLL=%s!",HwDll[i].szDllFile);
             return FALSE;
            }
            */

            HwDll[i].HwGetIsRcvDtmfOnIdle = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetIsRcvDtmfOnIdle");

            if (HwDll[i].HwGetIsRcvDtmfOnIdle == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetIsRcvDtmfOnIdle()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

/*
int HwGetDT(int nBId,int nBCh, char *pcDtmf )
{
 return HwDll[nBId].HwGetDT(nBId,nBCh, pcDtmf);
}
*/

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ TXDTMF OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// void HwSendFlash(int nBId, int nBCh, WORD wTxFlashTime);
// BOOL HwChkTxFlash(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpTxDtmfProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpTxDtmf)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwGetTxDtmfPara = (LPFHw_V_IIpWpW) GetProcAddress(HwDll[i].hDll, "HwGetTxDtmfPara");

            if (HwDll[i].HwGetTxDtmfPara == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetTxDtmfPara()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }


        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpTxFlash)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwChkTxFlash = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwChkTxFlash");

            if (HwDll[i].HwChkTxFlash == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwChkTxFlash()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}



//PARAMETERS:
// wTxFlashTime: flash time in ms
void HwSendFlash(int nBId, int nBCh, WORD wTxFlashTime)
{
    //HwDll[nBId].HwSendFlash(nBId, nBCh, wTxFlashTime);
    FIFOMSGITEM  Item;

    Item.Head.wPara = nBCh;
    Item.Head.wDataLen = sizeof(WORD);
    Item.Msg.wN[0] = wTxFlashTime;

    HwSendMsgToSys(DLLCMD_SENDFLASH,
                   nBId,
                   Item.Head.wPara,
                   Item.Head.wDataLen,
                   (unsigned char *)Item.Msg.wN,
                   NULL);
}

void HwGetTxDtmfPara(int nBId, int nBCh, PWORD pwOnTime, PWORD pwOffTime)
{
    HwDll[nBId].HwGetTxDtmfPara(nBId, nBCh, pwOnTime, pwOffTime);
}

//RETURN:
// TRUE: Hardware layer is sending a flash
// FALSE: end of sending flash
BOOL HwChkTxFlash(int nBId, int nBCh)
{
    return HwDll[nBId].HwChkTxFlash(nBId, nBCh);
}




//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ SEND TONE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// BOOL HwGetTxTonePara(int nBId, int nBCh, int* pnFreq1, int* pnVolume1, int* pnFreq2, int* pnVolume2)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpTxToneProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot, totEnSetTxTonePara;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0, totEnSetTxTonePara = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpTxTone)) tot++;

            if (HwQueryOp(i, ch, HW_QUERY_OpSetTxTonePara)) totEnSetTxTonePara++;
        }

        if (totEnSetTxTonePara)
        {
            HwDll[i].HwGetTxTonePara = (LPFHw_B_IIpIpIpIpI) GetProcAddress(HwDll[i].hDll, "HwGetTxTonePara");

            if (HwDll[i].HwGetTxTonePara == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetTxTonePara()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ TONE ANALYZE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// WORD HwGetPeakBW(int nBId, int nBCh);
// void HwSetIsToneFlag(int nBId, int nBCh, BOOL bIsTone); //appended by CXG for 放宽背靠背忙音检测条件,2001.11.22
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpToneDetectProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpToneDetect)) tot++;
        }

        if (tot)
        {
            //+++BEGIN+++ unmasked by xxb,for SsmGetPeakFrq always 0 error,2004.02.10
            HwDll[i].HwGetPeakBW = (LPFHw_W_II) GetProcAddress(HwDll[i].hDll, "HwGetPeakBW");

            if (HwDll[i].HwGetPeakBW == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPeakBW()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            //+++END+++ unmasked by xxb,for SsmGetPeakFrq always 0 error,2004.02.10

            BOOL bIsDigital = FALSE;

            //if(!lstrcmpi(HwDll[i].szDllFile, "Shd-60a.dll")) //masked by wangjiang for fix bug 2003.5.18
            if (!lstrcmpi(HwDll[i].szDllFile, FILENAME_SHD_X0A_CPCI)) //add by wangjiang for fix bug 2003.5.18
                bIsDigital = TRUE;

            //if(!lstrcmpi(HwDll[i].szDllFile, "Shdpci.dll"))  //masked by wangjiang 2003.5.18
            if (!lstrcmpi(HwDll[i].szDllFile, FILENAME_SHD_X0A_CT)) //add by wangjiang 2003.5.18
                bIsDigital = TRUE;

            //++Start++added by mengjin for USB,2005.6.2
            if (!lstrcmpi(HwDll[i].szDllFile, FILENAME_SHT_XA_USB))
                bIsDigital     = TRUE;

            //++End++added by mengjin for USB,2005.6.2

            if (!bIsDigital)  // 数字卡不调用此函数。added by mengjin for USB,2005.6.2.补充:USB卡也不调用该函数
            {
                HwDll[i].HwSetIsToneFlag = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSetIsToneFlag");

                if (HwDll[i].HwSetIsToneFlag == NULL)
                {
                    wsprintf(errmsg, "Init error: \"HwSetIsToneFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
                    return FALSE;
                }
            }
            else HwDll[i].HwSetIsToneFlag = NULL; //Appended by wangjiang 1.10
        }
    }

    return TRUE;
}

WORD HwGetPeakBW(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetPeakBW(nBId, nBCh); //unmasked by xxb,for SsmGetPeakFrq always 0 error,2004.02.10
    //return 0;//masked by xxb,for SsmGetPeakFrq always 0 error,2004.02.10
}

void HwSetIsToneFlag(int nBId, int nBCh, BOOL bIsTone)
{
    if (HwDll[nBId].HwSetIsToneFlag != NULL)
    {
        HwDll[nBId].HwSetIsToneFlag(nBId, nBCh, bIsTone);
    }

}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ RING DETECT OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// void HwStartRingDetect(int nBId, int nBCh);
// void HwCloseRingDetect(int nBId, int nBCh);
// BOOL HwGetRingFlag(int nBId, int nBCh);
// void HwInitCallerIdAnalizer(int nBId, int nBCh);
// void HwStartCallerIdReceiver(int nBId, int nBCh);
// void HwCloseCallerIdReceiver(int nBId, int nBCh);
// int HwGetCallerIdStyle(int nBId, int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpRingDetectProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpRingDetect)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwGetRingFlag = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetRingFlag");

            if (HwDll[i].HwGetRingFlag == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetRingFlag()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwStartRingDetect = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStartRingDetect");

            if (HwDll[i].HwStartRingDetect == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwStartRingDetect()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwCloseRingDetect = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwCloseRingDetect");

            if (HwDll[i].HwCloseRingDetect == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwCloseRingDetect()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpCallerId)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwInitCallerIdAnalizer = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwInitCallerIdAnalizer");

            if (HwDll[i].HwInitCallerIdAnalizer == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwInitCallerIdAnalizer()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwStartCallerIdReceiver = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStartCallerIdReceiver");

            if (HwDll[i].HwStartCallerIdReceiver == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwStartCallerIdReceiver()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwCloseCallerIdReceiver = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwCloseCallerIdReceiver");

            if (HwDll[i].HwCloseCallerIdReceiver == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwCloseCallerIdReceiver()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetCallerIdStyle = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetCallerIdStyle");

            if (HwDll[i].HwGetCallerIdStyle == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetCallerIdStyle()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

void HwStartRingDetect(int nBId, int nBCh)
{
    HwDll[nBId].HwStartRingDetect(nBId, nBCh);
}

void HwCloseRingDetect(int nBId, int nBCh)
{
    HwDll[nBId].HwCloseRingDetect(nBId, nBCh);
}

BOOL HwGetRingFlag(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetRingFlag(nBId, nBCh);
}

//Start caller Id analization process of hardware layer
void HwInitCallerIdAnalizer(int nBId, int nBCh)
{
    HwDll[nBId].HwInitCallerIdAnalizer(nBId, nBCh);
}

//restart callerID receiving process on hardware board
void HwStartCallerIdReceiver(int nBId, int nBCh)
{
    HwDll[nBId].HwStartCallerIdReceiver(nBId, nBCh);
}

//close callerID receiving function on hardware board
void HwCloseCallerIdReceiver(int nBId, int nBCh)
{
    HwDll[nBId].HwCloseCallerIdReceiver(nBId, nBCh);
}

int HwGetCallerIdStyle(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetCallerIdStyle(nBId, nBCh);
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ CALL OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// void HwPickup(int nBId,int nBCh);
// void HwHangup(int nBId,int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

void HwPickup(int nBId, int nBCh)
{
    if (!HwSendMsgToSys(DLLCMD_PICKUP,
                        nBId,
                        nBCh,
                        0,
                        NULL,
                        NULL))
    {
#ifdef _DEBUG
        DbgPrint("fatal error @HwPickup(%d,%d) HwSendMsgToSys invoke error!!", nBId, nBCh);
#endif
    }
}

void HwHangup(int nBId, int nBCh)
{
    if (!HwSendMsgToSys(DLLCMD_HANGUP,
                        nBId,
                        nBCh,
                        0,
                        NULL,
                        NULL))
    {
#ifdef _DEBUG
        DbgPrint("fatal error @HwHangup(%d,%d) HwSendMsgToSys invoke error!!", nBId, nBCh);
#endif
    }
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ BARGEIN OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// WORD HwGetBargeInSens(int nBId,int nBCh);
// WORD HwGetIsBargeInDtrmTime(int nBId,int nBCh)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpBargeInProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpBargeIn)) tot++;
        }

        if (tot)
        {

            HwDll[i].HwGetBargeInSens = (LPFHw_W_II) GetProcAddress(HwDll[i].hDll, "HwGetBargeInSens");

            if (HwDll[i].HwGetBargeInSens == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetBargeInSens()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetIsBargeInDtrmTime = (LPFHw_W_II) GetProcAddress(HwDll[i].hDll, "HwGetIsBargeInDtrmTime");

            if (HwDll[i].HwGetIsBargeInDtrmTime == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetIsBargeInDtrmTime()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            /*
            //+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
            HwDll[i].HwGetBargeInEnergy = (LPFHw_V_IIpDW) GetProcAddress(HwDll[i].hDll, "HwGetBargeInEnergy");
            if(HwDll[i].HwGetBargeInEnergy == NULL)
            {
             wsprintf(errmsg,"Init error: \"HwGetBargeInEnergy()\" not found! DLL=%s!",HwDll[i].szDllFile);
             return FALSE;
            }
            //+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
            */

            //LPFHw_I_II   HwGetIsDetectBIOnIdle;
            HwDll[i].HwGetIsDetectBIOnIdle = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetIsDetectBIOnIdle");

            if (HwDll[i].HwGetIsDetectBIOnIdle == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetIsDetectBIOnIdle()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}




WORD HwGetBargeInSens(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetBargeInSens(nBId, nBCh);
}


WORD HwGetIsBargeInDtrmTime(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetIsBargeInDtrmTime(nBId, nBCh);
}

/*
//+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
void HwGetBargeInEnergy(int nBId,int nBCh,LPDWORD lpdwEng)
{
 HwDll[nBId].HwGetBargeInEnergy(nBId, nBCh, lpdwEng);
}
//+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
*/

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ ADAPTIVE FILTER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// void HwSwitchAdaptiveFilter(int nBId,int nBCh, BOOL bRun)
// void HwSwitchAdaptiveFilterStudy(int nBId,int nBCh, BOOL bRun)
// BOOL HwGetAdaptiveFilter(int nBId,int nBCh)
// BOOL HwGetAdaptiveFilterStudy(int nBId,int nBCh)
// void HwSaveEchoKillerPara(int nBId,int nBCh);
// DWORD HwGetEchoKillerRatio(int nBId,int nBCh);
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

BOOL GetHwOpAdaptiveFilterProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpAdaptiveFilter)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwSwitchAdaptiveFilter = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSwitchAdaptiveFilter");

            if (HwDll[i].HwSwitchAdaptiveFilter == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSwitchAdaptiveFilter()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwSwitchAdaptiveFilterStudy = (LPFHw_V_IIB) GetProcAddress(HwDll[i].hDll, "HwSwitchAdaptiveFilterStudy");

            if (HwDll[i].HwSwitchAdaptiveFilterStudy == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSwitchAdaptiveFilterStudy()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetAdaptiveFilter = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetAdaptiveFilter");

            if (HwDll[i].HwGetAdaptiveFilter == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetAdaptiveFilter()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetAdaptiveFilterStudy = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetAdaptiveFilterStudy");

            if (HwDll[i].HwGetAdaptiveFilterStudy == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetAdaptiveFilterStudy()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwSaveEchoKillerPara = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwSaveEchoKillerPara");

            if (HwDll[i].HwSaveEchoKillerPara == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSaveEchoKillerPara()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetEchoKillerRatio = (LPFHw_dW_II) GetProcAddress(HwDll[i].hDll, "HwGetEchoKillerRatio");

            if (HwDll[i].HwGetEchoKillerRatio == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetEchoKillerRatio()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        //++Start++added by ouyang for adjustfilter,2003.3.19
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
        {
            if (HwQueryOp(i, ch, HW_QUERY_OpDelayFilterSize)) tot++;
        }

        if (tot)
        {
            HwDll[i].HwSetDelayFilterSize = (LPFHw_V_IIW) GetProcAddress(HwDll[i].hDll, "HwSetDelayFilterSize");

            if (HwDll[i].HwSwitchAdaptiveFilter == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwSetDelayFilterSize()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetDelayFilterSize = (LPFHw_W_II) GetProcAddress(HwDll[i].hDll, "HwGetDelayFilterSize");

            if (HwDll[i].HwSwitchAdaptiveFilter == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetDelayFilterSize()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }

        //++End++added by ouyang for adjustfilter,2003.3.19
    }

    return TRUE;
}

void HwSwitchAdaptiveFilter(int nBId, int nBCh, BOOL bRun)
{
    HwDll[nBId].HwSwitchAdaptiveFilter(nBId, nBCh, bRun);
}

void HwSwitchAdaptiveFilterStudy(int nBId, int nBCh, BOOL bRun)
{
    HwDll[nBId].HwSwitchAdaptiveFilterStudy(nBId, nBCh, bRun);
}

BOOL HwGetAdaptiveFilter(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetAdaptiveFilter(nBId, nBCh);
}

BOOL HwGetAdaptiveFilterStudy(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetAdaptiveFilterStudy(nBId, nBCh);
}

void HwSaveEchoKillerPara(int nBId, int nBCh)
{
    HwDll[nBId].HwSaveEchoKillerPara(nBId, nBCh);
}

DWORD HwGetEchoKillerRatio(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetEchoKillerRatio(nBId, nBCh);
}

//++Start++added by ouyang for adjustfilter,2003.3.19
void HwSetDelayFilterSize(int nBId, int nBCh, WORD wSize)
{
    HwDll[nBId].HwSetDelayFilterSize(nBId, nBCh, wSize);
}

WORD HwGetDelayFilterSize(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetDelayFilterSize(nBId, nBCh);
}

//++End++added by ouyang for adjustfilter,2003.3.19

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ ACCREDIT_ID OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// DWORD HwGetAccreditId(int nBId)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

BOOL GetHwOpAccreditIdProcAddr(int totboard, LPSTR errmsg)
{
    for (int i = 0; i < totboard; i++)
    {
        if (HwQueryOp(i, -1, HW_QUERY_OpAccreditId))
        {
            HwDll[i].HwGetAccreditId = (LPFHw_dW_I) GetProcAddress(HwDll[i].hDll, "HwGetAccreditId");

            if (HwDll[i].HwGetAccreditId == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetAccreditId()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

DWORD HwGetAccreditId(int nBId)
{
    return HwDll[nBId].HwGetAccreditId(nBId);
}









//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POWER-AMPLIFIER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

//PARAMETERS:
// nBCh: =-1: set power-amplifier volume of whole board
//   >=0: set power-amplifier volume of single channel on board
void HwSetPowerAmpVlm(int nBId, int nBCh, int nVolume)
{
    //HwDll[nBId].HwSetPowerAmpVlm(nBId, nBCh, nVolume);
    UCHAR ucVolume;

    ucVolume = (UCHAR)nVolume;

    if (!HwSendMsgToSys(DLLCMD_SETPOWERAMPVLM,
                        nBId,
                        nBCh,
                        sizeof(UCHAR),
                        &ucVolume,
                        NULL))
    {
#ifdef _DEBUG
        DbgPrint("fatal error HwSetPowerAmpVlm(%d,%d,%d) HwSendMsgToSys invoke error!!", nBId, nBCh, nVolume);
#endif
    }
}



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POLAR REVERSE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
// BOOL HwGetPolarRvrs(int nBId, int nBCh)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpPolarRvrsProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
//++++start++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
//   if(HwQueryOp(i,ch,HW_QUERY_OpPolarRvrs)) tot++;
//+++++end+++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
//++++start++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
            if (HwQueryOp(i, ch, HW_QUERY_OpDetectPolarRvrs)) tot++;

//+++++end+++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
        if (tot)
        {
            HwDll[i].HwGetPolarRvrs = (LPFHw_B_II) GetProcAddress(HwDll[i].hDll, "HwGetPolarRvrs");

            if (HwDll[i].HwGetPolarRvrs == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetPolarRvrs()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

//++++start++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
//   //add by wangjiang 2002.8.14---begin
//   if( HwDll[i].HwGetBoardType(i) == SSM_SHT_16B_CT_PCI //add by wangjiang 2002.8.19
//    || HwDll[i].HwGetBoardType(i) == SSM_SHT_8B_PCI  //add by mjb 2002.09.19
//    || HwDll[i].HwGetBoardType(i) == SSM_SHT_16B_CT_CPCI   //Add by wangjiang for cPCI 2003.4.23
//           || HwDll[i].HwGetBoardType(i) == SSM_SHT_XA_USB)     //addded by mengjin for USB,2005.6.1
//   {
//    HwDll[i].HwSetPolarState = (LPFHw_I_IIUC) GetProcAddress(HwDll[i].hDll, "HwSetPolarState");
//    if(HwDll[i].HwSetPolarState == NULL)
//    {
//     wsprintf(errmsg,"Init error: \"HwSetPolarState()\" not found! DLL=%s!",HwDll[i].szDllFile);
//     return FALSE;
//    }
//    //add by wangjiang 2002.8.14---end
//   }
//+++++end+++++ masked by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
        }

//++++start++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOp(i, ch, HW_QUERY_OpSendPolarRvrs)
                    || HwQueryOp(i, ch, HW_QUERY_OpSetUnimoduleState))//added by gaoliang for SC-1806 调用函数SsmSetUnimoduleState对联合模块断开连接操作，函数返回提示为操作失败 /2008/10/15
            {
                tot++;
                break;
            }

        if (tot)
        {
            //add by wangjiang 2002.8.14---begin
            if (HwDll[i].HwGetBoardType(i) == SSM_SHT_16B_CT_PCI //add by wangjiang 2002.8.19
                    || HwDll[i].HwGetBoardType(i) == SSM_SHT_8B_PCI  //add by mjb 2002.09.19
                    || HwDll[i].HwGetBoardType(i) == SSM_SHT_16B_CT_CPCI   //Add by wangjiang for cPCI 2003.4.23
                    || HwDll[i].HwGetBoardType(i) == SSM_SHT_XA_USB	//addded by mengjin for USB,2005.6.1
					|| HwDll[i].HwGetBoardType(i) == SSM_SHF_4D_PCI	//added by netwolf for SHF,2011.01.07
					)     
            {
                HwDll[i].HwSetPolarState = (LPFHw_I_IIUC) GetProcAddress(HwDll[i].hDll, "HwSetPolarState");

                if (HwDll[i].HwSetPolarState == NULL)
                {
                    wsprintf(errmsg, "Init error: \"HwSetPolarState()\" not found! DLL=%s!", HwDll[i].szDllFile);
                    return FALSE;
                }

                //add by wangjiang 2002.8.14---end
            }
        }

//+++++end+++++  added by jyp for 070329-bug-技术部-修正外线通道支持SsmSetPolarState的bug, 2007.4.16
    }

    return TRUE;
}

BOOL HwGetPolarRvrs(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetPolarRvrs(nBId, nBCh);
}

//ADD by wangjiang 2002.8.14---BEGIN
int  HwSetPolarState(int nBId, int nBCh, UCHAR ucState)
{
    return HwDll[nBId].HwSetPolarState(nBId, nBCh, ucState);
}

//ADD by wangjiang 2002.8.14---END

// appended by xxb 07.16.2001 ++++++
// 增加Fax功能 新增函数 2001.7.4
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ MODEM OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//BOOL HwQueryOpModem(int nBId, int nBCh)
//int HwEnableCh(int nBId,int nBCh)
//int HwDisableCh(int nBId,int nBCh)
//int HwResetCh(int nBId,int nBCh)
//int HwCheckResetCh(int nBId,int nBCh)
//int HwGetLSR(int nBId,int nBCh,unsigned char *retu)
//int HwGetMSR(int nBId,int nBCh,unsigned char *retu)
//int HwGetRTS(int nBId,int nBCh)
//int HwGetCTS(int nBId,int nBCh)
//int HwGetOH(int nBId,int nBCh)
//int HwDetectCarry(int nBId,int nBCh)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpModemProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOpModem(i, ch)) tot++;

        if (tot)
        {
            HwDll[i].HwEnableCh  = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwEnableCh");

            if (HwDll[i].HwEnableCh == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwEnableCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwDisableCh = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwDisableCh");

            if (HwDll[i].HwDisableCh == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwDisableCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwResetCh  = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwResetCh");

            if (HwDll[i].HwResetCh == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwResetCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwCheckResetCh = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwCheckResetCh");

            if (HwDll[i].HwCheckResetCh == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwCheckResetCh()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetLSR  = (LPFHw_I_IIpY)GetProcAddress(HwDll[i].hDll, "HwGetLSR");

            if (HwDll[i].HwGetLSR == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetLSR()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetMSR  = (LPFHw_I_IIpY)GetProcAddress(HwDll[i].hDll, "HwGetMSR");

            if (HwDll[i].HwGetMSR == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetMSR()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetRTS  = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetRTS");

            if (HwDll[i].HwGetRTS == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetRTS()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetCTS  = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetCTS");

            if (HwDll[i].HwGetCTS == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetCTS()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetOH  = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetOH");

            if (HwDll[i].HwGetOH == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetOH()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwDetectCarry = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwDetectCarry");

            if (HwDll[i].HwDetectCarry == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwDetectCarry()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

BOOL HwQueryOpModem(int nBId, int nBCh)
{
    return HwDll[nBId].HwQuery(HW_QUERY_OpModem, nBId, nBCh);
}

int HwEnableCh(int nBId, int nBCh)
{
    return HwDll[nBId].HwEnableCh(nBId, nBCh);
}

int HwDisableCh(int nBId, int nBCh)
{
    return HwDll[nBId].HwDisableCh(nBId, nBCh);
}

int HwResetCh(int nBId, int nBCh)
{
    return HwDll[nBId].HwResetCh(nBId, nBCh);
}

int HwCheckResetCh(int nBId, int nBCh)
{
    return HwDll[nBId].HwCheckResetCh(nBId, nBCh);
}

int HwGetLSR(int nBId, int nBCh, unsigned char *retu)
{
    return HwDll[nBId].HwGetLSR(nBId, nBCh, retu);
}

int HwGetMSR(int nBId, int nBCh, unsigned char *retu)
{
    return HwDll[nBId].HwGetMSR(nBId, nBCh, retu);
}

int HwGetRTS(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetRTS(nBId, nBCh);
}

int HwGetCTS(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetCTS(nBId, nBCh);
}

int HwGetOH(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetOH(nBId, nBCh);
}

int HwDetectCarry(int nBId, int nBCh)
{
    return HwDll[nBId].HwDetectCarry(nBId, nBCh);
}

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ DTRC OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//+++START+++ added by yxh for 2B+D, 2004.12.22
BOOL GetHwOpDTRCProcAddr(int totboard, LPSTR errmsg)
{
    int i;

    for (i = 0; i < totboard; i++)
    {
        //+++START+++ added by yxh for Siemens AC, 2005.07.15
        HwDll[i].HwGetPhoneType = (LPFHw_W_II)GetProcAddress(HwDll[i].hDll, "HwGetPhoneType");

        if (HwDll[i].HwGetPhoneType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetPhoneType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        //+++ END +++ added by yxh for Siemens AC, 2005.07.15
        HwDll[i].HwGetPBXType = (LPFHw_W_I)GetProcAddress(HwDll[i].hDll, "HwGetPBXType");

        if (HwDll[i].HwGetPBXType == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetPBXType()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

		//+++start+++	added by wangfeng for sc-3566, 2009.09.18
		HwDll[i].HwGetChannelSet = (LPFHw_W_II)GetProcAddress(HwDll[i].hDll, "HwGetChannelSet");
		
        if (HwDll[i].HwGetChannelSet == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetChannelSet()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
		//+++ end +++	added by wangfeng for sc-3566, 2009.09.18		

        HwDll[i].HwSetDTRCMixerVolume = (LPFHw_V_IIIII) GetProcAddress(HwDll[i].hDll, "HwSetDTRCMixerVolume");

        if (HwDll[i].HwSetDTRCMixerVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetDTRCMixerVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetDTRCMixerVolume = (LPFHw_V_IIIPIPI) GetProcAddress(HwDll[i].hDll, "HwGetDTRCMixerVolume");

        if (HwDll[i].HwGetDTRCMixerVolume == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetDTRCMixerVolume()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

		//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
		HwDll[i].HwRecRawData = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwRecRawData");
		if(HwDll[i].HwRecRawData == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwRecRawData()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwStopRecRawData = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStopRecRawData");
		if(HwDll[i].HwStopRecRawData == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwStopRecRawData()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwSetRecRawCtrl0 = (LPFHw_V_IIW) GetProcAddress(HwDll[i].hDll, "HwSetRecRawCtrl0");
		if(HwDll[i].HwSetRecRawCtrl0 == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetRecRawCtrl0()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwSetRecRawCtrl1 = (LPFHw_V_IIW) GetProcAddress(HwDll[i].hDll, "HwSetRecRawCtrl1");
		if(HwDll[i].HwSetRecRawCtrl1 == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetRecRawCtrl1()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}

		HwDll[i].HwStartRecBitFlow = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStartRecBitFlow");
		if(HwDll[i].HwStartRecBitFlow == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwStartRecBitFlow()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		HwDll[i].HwStopRecBitFlow = (LPFHw_V_II) GetProcAddress(HwDll[i].hDll, "HwStopRecBitFlow");
		if(HwDll[i].HwStopRecBitFlow == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwStopRecBitFlow()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09
		//+++start+++	added by wangfeng for os-414, 2011.09.01
		HwDll[i].HwSetVoxChSelect = (LPFHw_V_IIW) GetProcAddress(HwDll[i].hDll, "HwSetVoxChSelect");
		if(HwDll[i].HwSetVoxChSelect == NULL)
		{
			wsprintf(errmsg,"Init error: \"HwSetVoxChSelect()\" not found! DLL=%s!",HwDll[i].szDllFile);
			return FALSE;
		}
		//+++ end +++	added by wangfeng for os-414, 2011.09.01
    }

    return TRUE;
}

WORD HwGetPBXType(int nBId)
{
    return HwDll[nBId].HwGetPBXType(nBId);
}

BOOL HwQueryOpDTRC(int nBId, int nBCh)
{
    return HwDll[nBId].HwQuery(HW_QUERY_OpDTR, nBId, nBCh);
}

void HwSetDTRCMixerVolume(int nBId, int nBCh, int nGroup, int nVolume1, int nVolume2)
{
    HwDll[nBId].HwSetDTRCMixerVolume(nBId, nBCh, nGroup, nVolume1, nVolume2);
    return;
}

void HwGetDTRCMixerVolume(int nBId, int nBCh, int nGroup, int* pnVolume1, int* pnVolume2)
{
    HwDll[nBId].HwGetDTRCMixerVolume(nBId, nBCh, nGroup, pnVolume1, pnVolume2);
    return;
}

//+++ END +++ added by yxh for 2B+D, 2004.12.22

//+++START+++ added by yxh for Siemens AC, 2005.07.15
WORD HwGetPhoneType(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetPhoneType(nBId, nBCh);
}

//+++ END +++ added by yxh for Siemens AC, 2005.07.15

//+++start+++	added by wangfeng for sc-3566, 2009.09.18
WORD HwGetChannelSet(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetChannelSet(nBId, nBCh);
}
//+++ end +++	added by wangfeng for sc-3566, 2009.09.18

//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09
void HwRecRawData(int nBId, int nBCh)
{
	HwDll[nBId].HwRecRawData(nBId, nBCh);
	return;
}

void HwStopRecRawData(int nBId, int nBCh)
{
	HwDll[nBId].HwStopRecRawData(nBId, nBCh);
	return;
}

void HwSetRecRawCtrl0(int nBId, int nBCh, WORD wCtrlData)
{
	HwDll[nBId].HwSetRecRawCtrl0(nBId,nBCh, wCtrlData);
}

void HwSetRecRawCtrl1(int nBId, int nBCh, WORD wCtrlData)
{
	HwDll[nBId].HwSetRecRawCtrl1(nBId,nBCh, wCtrlData);
}

void HwStartRecBitFlow(int nBId, int nBCh)
{
	HwDll[nBId].HwStartRecBitFlow(nBId, nBCh);
	return;
}

void HwStopRecBitFlow(int nBId, int nBCh)
{
	HwDll[nBId].HwStopRecBitFlow(nBId, nBCh);
	return;
}
//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09

//+++start+++	added by wangfeng for os-414, 2011.09.01
void HwSetVoxChSelect(int nBId, int nBCh, WORD wVoxChSelect)
{
	HwDll[nBId].HwSetVoxChSelect(nBId, nBCh, wVoxChSelect);
}
//+++ end +++	added by wangfeng for os-414, 2011.09.01

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ SERIAL PORT IO OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//BOOL HwQueryOpSerialIo(int nBId, int nBCh)
//int  HwReadRxBuf(int nBId, int nBCh, int nLen, char *lpcRxBuf)
//int  HwGetRxBufLen(int nBId,int nBCh)
//void HwClearRxBuf(int nBId,int nBCh)

//int  HwWriteTxBuf(int nBId,int nBCh, int nLen, char * lpcTxBuf)
//int  HwWriteTxBuf_S(int nBId,int nBCh, char *s)
//int  HwWriteTxBuf_C(int nBId,int nBCh, char buf)
//int  HwGetTxBufRemain(int nBId,int nBCh)
//int  HwGetTxBufLen(int nBId,int nBCh)
//void HwClearTxBuf(int nBId,int nBCh)
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
BOOL GetHwOpSerialIoProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOpSerialIo(i, ch)) tot++;

        if (tot)
        {
            HwDll[i].HwReadRxBuf = (LPFHw_I_IIIpC)GetProcAddress(HwDll[i].hDll, "HwReadRxBuf");

            if (HwDll[i].HwReadRxBuf == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwReadRxBuf()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

			//+++start+++ added by netwolf for 防止数据读取过头,2010.11.17
			HwDll[i].HwTryReadRxBuf = (LPFHw_I_IIIIpC)GetProcAddress(HwDll[i].hDll, "HwTryReadRxBuf");
            if (HwDll[i].HwTryReadRxBuf == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwTryReadRxBuf()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
			//+++ end +++ added by netwolf for 防止数据读取过头,2010.11.17

            HwDll[i].HwGetRxBufLen = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetRxBufLen");

            if (HwDll[i].HwGetRxBufLen == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetRxBufLen()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwClearRxBuf = (LPFHw_V_II)GetProcAddress(HwDll[i].hDll, "HwClearRxBuf");

            if (HwDll[i].HwClearRxBuf == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwClearRxBuf()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwWriteTxBuf = (LPFHw_I_IIIpC)GetProcAddress(HwDll[i].hDll, "HwWriteTxBuf");

            if (HwDll[i].HwWriteTxBuf == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwWriteTxBuf()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwWriteTxBuf_S = (LPFHw_I_IIpC)GetProcAddress(HwDll[i].hDll, "HwWriteTxBuf_S");

            if (HwDll[i].HwWriteTxBuf_S == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwWriteTxBuf_S()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwWriteTxBuf_C = (LPFHw_I_IIC)GetProcAddress(HwDll[i].hDll, "HwWriteTxBuf_C");

            if (HwDll[i].HwWriteTxBuf_C == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwWriteTxBuf_C()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetTxBufRemain = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetTxBufRemain");

            if (HwDll[i].HwGetTxBufRemain == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetTxBufRemain()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwGetTxBufLen = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetTxBufLen");

            if (HwDll[i].HwGetTxBufLen == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetTxBufLen()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwClearTxBuf = (LPFHw_V_II)GetProcAddress(HwDll[i].hDll, "HwClearTxBuf");

            if (HwDll[i].HwClearTxBuf == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwClearTxBuf()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

BOOL HwQueryOpSerialIo(int nBId, int nBCh)
{
    return HwDll[nBId].HwQuery(HW_QUERY_OpSerialIo, nBId, nBCh);
}

int  HwReadRxBuf(int nBId, int nBCh, int nLen, char *lpcRxBuf)
{
	PCH_INFO pCh = &Board[nBId].pCh[nBCh];
	PFAX_OP pFaxOp = &pCh->FaxOp;
	int nRet = HwDll[nBId].HwReadRxBuf(nBId, nBCh, nLen, lpcRxBuf);
	if(nRet == -1)
	{
		pFaxOp->ucStopLink = 1;
		pFaxOp->bFaxToPhone=1;	
		return 0;	
	}
	else
		return nRet;
}

//+++start+++ added by netwolf for 防止数据读取过头，2010.11.17
int  HwTryReadRxBuf(int nBId, int nBCh, int nLen, char *lpcRxBuf)
{
	PCH_INFO pCh = &Board[nBId].pCh[nBCh];
	PFAX_OP pFaxOp = &pCh->FaxOp;
	int nRet = HwDll[nBId].HwTryReadRxBuf(nBId, nBCh, nLen, lpcRxBuf);
	if(nRet == -1)
	{
		pFaxOp->ucStopLink = 1;
		pFaxOp->bFaxToPhone=1;
		return 0;	
	}
	else 
		return nRet;
}
//+++ end +++ added by netwolf for 防止数据读取过头，2010.11.17

int  HwGetRxBufLen(int nBId, int nBCh)
{
	PCH_INFO pCh = &Board[nBId].pCh[nBCh];
	PFAX_OP pFaxOp = &pCh->FaxOp;
	int nRet = HwDll[nBId].HwGetRxBufLen(nBId, nBCh);
	if(nRet == -1)
	{
		pFaxOp->ucStopLink = 1;
		pFaxOp->bFaxToPhone=1;	
		return 0;	
	}
	else 
		return nRet;
}

void HwClearRxBuf(int nBId, int nBCh)
{
    HwDll[nBId].HwClearRxBuf(nBId, nBCh);
}

int  HwWriteTxBuf(int nBId, int nBCh, int nLen, char * lpcTxBuf)
{
    return HwDll[nBId].HwWriteTxBuf(nBId, nBCh, nLen, lpcTxBuf);
}

int  HwWriteTxBuf_S(int nBId, int nBCh, char *s)
{
    return HwDll[nBId].HwWriteTxBuf_S(nBId, nBCh, s);
}

int  HwWriteTxBuf_C(int nBId, int nBCh, char buf)
{
    return HwDll[nBId].HwWriteTxBuf_C(nBId, nBCh, buf);
}

int  HwGetTxBufRemain(int nBId, int nBCh)
{
	PCH_INFO pCh = &Board[nBId].pCh[nBCh];
	PFAX_OP pFaxOp = &pCh->FaxOp;
	int nRet = HwDll[nBId].HwGetTxBufRemain(nBId, nBCh);
	if(nRet == -1)
	{
		pFaxOp->bFaxToPhone=1;	
		pFaxOp->ucStopLink = 1;
		return 0;	
	}
	else 
		return nRet;
}

int  HwGetTxBufLen(int nBId, int nBCh)
{
	PCH_INFO pCh = &Board[nBId].pCh[nBCh];
	PFAX_OP pFaxOp = &pCh->FaxOp;
	int nRet = HwDll[nBId].HwGetTxBufLen(nBId, nBCh);
	if(nRet == -1)
	{
		pFaxOp->ucStopLink = 1;
		pFaxOp->bFaxToPhone=1;
		return 0;	
	}
	else 
		return nRet;
}

void HwClearTxBuf(int nBId, int nBCh)
{
    HwDll[nBId].HwClearTxBuf(nBId, nBCh);
}

// appended by xxb 07.16.2001 ------

//add by wangjiang 2002.5.23------begin
DWORD HwGetSerialNo(int nBId)
{
    return HwDll[nBId].HwGetSerialNo(nBId);
}

//add by wangjiang 2002.5.23------end

//+++start+++ added by xxh for FskEchoCancelDelay, 2005.1.10
BOOL GetHwOpFskProcAddr(int totboard, LPSTR errmsg)
{
    for (int i = 0; i < totboard; i++)
    {
        HwDll[i].HwSetFskEchoCancDelay = (LPFHw_I_III) GetProcAddress(HwDll[i].hDll, "HwSetFskEchoCancDelay");

        if (HwDll[i].HwSetFskEchoCancDelay == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwSetFskEchoCancDelay()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }

        HwDll[i].HwGetFskEchoCancDelay = (LPFHw_I_II) GetProcAddress(HwDll[i].hDll, "HwGetFskEchoCancDelay");

        if (HwDll[i].HwGetFskEchoCancDelay == NULL)
        {
            wsprintf(errmsg, "Init error: \"HwGetFskEchoCancDelay()\" not found! DLL=%s!", HwDll[i].szDllFile);
            return FALSE;
        }
    }

    return TRUE;
}

int HwSetFskEchoCancDelay(int nBId, int nBCh, int nFlag)
{
    nFlag = nFlag > 0 ? 1 : 0;
    return HwDll[nBId].HwSetFskEchoCancDelay(nBId, nBCh, nFlag);
}

int HwGetFskEchoCancDelay(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetFskEchoCancDelay(nBId, nBCh);
}

//+++end+++  added by xxh for FskEchoCancelDelay, 2005.1.10


//append by wangjiang 2002.5.8------begin
BOOL ValidateDllVersion(WORD wMajor, WORD wMinor, WORD wThird, WORD wBuild, LPSTR errmsg, PUCHAR szDllFile,
                        WORD wRequiredMajor, WORD wRequiredMinor, WORD  wRequiredThird, WORD wRequiredBuild) ////add by wangjiang 2002.10.23
{
    //WORD wRequiredMajor, wRequiredMinor, wRequiredThird, wRequiredBuild;
    char szTemp[100];

    //masked by wangjiang 2002.10.23
// wRequiredMajor = 3;
// wRequiredMinor = 4;
// wRequiredThird = 0;
// wRequiredBuild = 0;

// if(wMajor >= wRequiredMajor
//  && wMinor >= wRequiredMinor
//  && wThird >= wRequiredThird
//  && wBuild >= wRequiredBuild )
//  return TRUE;

    //add by wangjiang 2003.7.18---begin

    if (wMajor > wRequiredMajor)
        return TRUE;

    if (wMajor == wRequiredMajor && wMinor > wRequiredMinor)
        return TRUE;

    if (wMajor == wRequiredMajor && wMinor == wRequiredMinor && wThird > wRequiredThird)
        return TRUE;

    if (wMajor == wRequiredMajor && wMinor == wRequiredMinor && wThird == wRequiredThird
            && wBuild >= wRequiredBuild)
        return TRUE;

    //add by wangjiang 2003.7.18---end

    //else //masked by wangjiang 2003.7.18
    {
        wsprintf(errmsg, "%s", szDllFile);
//  wsprintf(szTemp, " 文件的版本为 %d.%d.%d.%d，请使用%d.%d.%d.%d 版本以上的该文件。", wMajor, wMinor, wThird, wBuild, //masked by wangjiang for 不再输出中文错误信息 2003.9.1
        wsprintf(szTemp, "Current version %d.%d.%d.%d is too old! Ver. %d.%d.%d.%d or above is required!", wMajor, wMinor, wThird, wBuild, //add by wangjiang for 不再输出中文错误信息 2003.9.1
                 wRequiredMajor, wRequiredMinor, wRequiredThird, wRequiredBuild);
        strcat(errmsg, szTemp);
        return FALSE;
    }
}

//append by wangjiang 2002.5.8------end

// soft-fax mjb 2002.08.21 ++++++
BOOL GetHwOpSoftFaxProcAddr(int totboard, LPSTR errmsg)
{
    int i, ch, tot;

    for (i = 0; i < totboard; i++)
    {
        for (ch = 0, tot = 0; ch < HwGetMaxCh(i); ch++)
            if (HwQueryOpSoftFax(i, ch)) tot++;

        if (tot)
        {
            HwDll[i].HwGetRTS = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwGetRTS");

            if (HwDll[i].HwGetRTS == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwGetRTS()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }

            HwDll[i].HwDetectCarry = (LPFHw_I_II)GetProcAddress(HwDll[i].hDll, "HwDetectCarry");

            if (HwDll[i].HwDetectCarry == NULL)
            {
                wsprintf(errmsg, "Init error: \"HwDetectCarry()\" not found! DLL=%s!", HwDll[i].szDllFile);
                return FALSE;
            }
        }
    }

    return TRUE;
}

BOOL HwQueryOpSoftFax(int nBId, int nBCh)
{
    return HwDll[nBId].HwQuery(HW_QUERY_OpSoftFax, nBId, nBCh);
}

// soft-fax mjb 2002.08.21 ------

void HwSetSerialNo(int nBId, DWORD dwSerialNo)
{
    HwDll[nBId].HwSetSerialNo(nBId, dwSerialNo);
}

BOOL HwSendMsgToSys(UCHAR ucCmd, int nBId, int nBCh, WORD wLen, PUCHAR pucData, CRITICAL_SECTION* pCS)
{
	if (Board[nBId].nType == SSM_IPR_R_SOFT || Board[nBId].nType ==SSM_IPR_A_SOFT)
		return FALSE;
    return HwDll[nBId].HwSendMsgToSys(ucCmd, nBId, (WORD)nBCh, wLen, pucData, pCS);
}

//add by wangjiang for 增加坐席摘机设置 2003.3.3---begin
WORD HwGetUserHookFilterTime(int nBId, int nBCh)
{
    return HwDll[nBId].HwGetUserHookFilterTime(nBId, nBCh);
}

//add by wangjiang for 增加坐席摘机设置 2003.3.3---begin


//add by wangjiang for cPCI 2003.4.23---begin
BOOL HwGetDeviceLocation(int nBId, UCHAR * pucBus, UCHAR * pucDevice)
{
    return HwDll[nBId].HwGetDeviceLocation(nBId, pucBus, pucDevice);
}

//+++START+++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06
BOOL HwRdWtEeprom(int nBId, UCHAR ucRdWtFlag, PVOID pV, int nLen)
{
    return HwDll[nBId].HwRdWtEeprom(nBId, ucRdWtFlag, pV, nLen);
}

//+++ END +++ added by yxh for 051121-new-北京慧点-使用9052、9030芯片的卡增加读写EEPROM中固定8字节接口, 2005.12.06

void HwReInit812(int nBId, BOOL bOpenClock)
{
    HwDll[nBId].HwReInit812;
}

//add by wangjiang for cPCI 2003.4.23---end

void HwSetChPickupState(int nBId, int nBCh, BOOL bPickup)
{
    FIFOMSGITEM  Item;

    Item.Head.ucCommand = DLLCMD_SetChPickupState;
    Item.Head.wPara = nBCh;
    Item.Head.wDataLen = sizeof(UCHAR);
    Item.Msg.ucN[0] = (bPickup ? 1 : 0);

    HwSendMsgToSys(Item.Head.ucCommand,
                   nBId,
                   Item.Head.wPara,
                   Item.Head.wDataLen,
                   (unsigned char *)Item.Msg.ucN,
                   NULL);
}

//++++START++++ added by cqb for 031124 : 传是否忽略电压检测到SYS层 , 2003.11.24
void HwSetIgnoreLineVoltage(int nBId, int nBCh, BOOL bEnable)
{
    FIFOMSGITEM  Item;

    Item.Head.ucCommand = DLLCMD_SetIgnoreLineVoltage;
    Item.Head.wPara = nBCh;
    Item.Head.wDataLen = sizeof(UCHAR);
    Item.Msg.ucN[0] = (bEnable ? 1 : 0);

    HwSendMsgToSys(Item.Head.ucCommand,
                   nBId,
                   Item.Head.wPara,
                   Item.Head.wDataLen,
                   (unsigned char *)Item.Msg.ucN,
                   NULL);
}

//++++END++++

//+++Start+++ added by mengjin for USB卡Line0输出, 2006.03.13
int HwSetLine0OutTo(BOOL bEnable)
{
    FIFOMSGITEM  Item;

    Item.Head.ucCommand = DLLCMD_SetLine0To;
    Item.Head.wPara = 0;
    Item.Head.wDataLen = sizeof(UCHAR);
    Item.Msg.ucN[0] = (bEnable ? 3 : 4);
    return HwSendMsgToSys(Item.Head.ucCommand,
                          0,
                          Item.Head.wPara,
                          Item.Head.wDataLen,
                          (unsigned char *)Item.Msg.ucN,
                          NULL);
}

//+++End+++ added by mengjin for USB卡Line0输出, 2006.03.13

//++start++add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15
WORD HwGetDisablePolarReverseFlag(int nBId, int nBCh)
{
    if (HwDll[nBId].HwGetDisablePolarReverseFlag == NULL)
        return 0;
    else
        return HwDll[nBId].HwGetDisablePolarReverseFlag(nBId, nBCh);
}

//++End++add by wangjiang for 增加坐席摘机设置 2003.3.3---begin
/*      //masked by xxh for 会议放背景音成员可听可不听,2004.12.08
int LTM_Join(int nGrpId, int nMaxSpeaking,int nBId, int nBCh)
{
 if(HwDll[nBId].LTM_Join == NULL)
  return -1;
 else
  return HwDll[nBId].LTM_Join(nGrpId, nMaxSpeaking, nBId, nBCh);
}
*/
// +++BEGIN+++ modify  by xxb, for 会议放背景音成员可听可不听,2004.12.08
int LTM_Join(int nGrpId, int nMaxSpeaking, WORD wJoinMode, int nBId, int nBCh)
{
    if (HwDll[nBId].LTM_Join == NULL)
        return -1;
    else
        return HwDll[nBId].LTM_Join(nGrpId, nMaxSpeaking, wJoinMode, nBId, nBCh);
} //+++END+++ modify  by xxb, for 会议放背景音成员可听可不听,2004.12.08


int LTM_Exit(int nGrpId, int nMaxSpeaking, int nBId, int nBCh)
{
    if (HwDll[nBId].LTM_Exit == NULL)
        return -1;
    else
        return HwDll[nBId].LTM_Exit(nGrpId, nMaxSpeaking, nBId, nBCh);
}

int LTM_Connect(int nBId, int nLTM, int nGrpId, int nSpeaks, PLTM_LINKINFO pLI,
				PLTM_LINKINFO pLIResult,BOOL bAllChQuiet,BOOL WhetherHavePowerWhenQuiet)
{
    if (HwDll[nBId].LTM_Connect == NULL)
        return -1;
    else
        return HwDll[nBId].LTM_Connect(nBId, nLTM, nGrpId, nSpeaks, pLI, pLIResult,  bAllChQuiet,WhetherHavePowerWhenQuiet);
}

void LTM_CheckOut(int nBId, int nLTM, int nGrpId, int nBus)
{
    if (HwDll[nBId].LTM_CheckOut == NULL)
        return;
    else
        HwDll[nBId].LTM_CheckOut(nBId, nLTM, nGrpId, nBus);
}

//+++START+++ added by helei, merged by jyp for voip-group,2006.12.25
void HwRegTxIPDataToRtp(BOOL bH323, LPVOID lpTxIPDataToRtp)
{
    int  nBId = 0;

    for (nBId = 0 ; nBId < Cfg.nTotalBoards; nBId++)
    {
        HwDll[nBId].HwRegTxIPDataToRtp(bH323, lpTxIPDataToRtp);
    }

    return;
}

void HwRegRxIPDataFromRtp(BOOL bH323, LPVOID lpRxIPDataFromRtp)
{
    int  nBId = 0;

    for (nBId = 0; nBId < Cfg.nTotalBoards; nBId++)
    {
        HwDll[nBId].HwRegRxIPDataFromRtp(bH323, lpRxIPDataFromRtp);
    }

    return;
}

BOOL HwStartRxIPDataFromRtp(int nBId, int nBCh, int nCodec, PDWORD pdwRxUser)
{

    return HwDll[nBId].HwStartRxIPDataFromRtp(nBId, nBCh, nCodec, pdwRxUser);

}

BOOL HwOnRcvOutBandDtmf(int nBId, int nBCh, CHAR cDtmf)
{
    BOOL ret;
    ret = HwDll[nBId].HwOnRcvOutBandDtmf(nBId, nBCh, cDtmf);
    return(ret);
}

BOOL HwStartTxIPDataToRtp(int nBId, int nBCh, int nCodec, PDWORD pdwUser)
{
    BOOL ret;

    ret = HwDll[nBId].HwStartTxIPDataToRtp(nBId, nBCh, nCodec, pdwUser);

    return(ret);
}

BOOL HwCloseIPChan(int nBId, int nBCh)
{
    return HwDll[nBId].HwCloseIPChan(nBId, nBCh);
}


//+++START+++ added by helei, merged by jyp for voip-group,2006.12.28
void HwRegCloseIPChanAck(BOOL bH323, LPVOID lpCloseIPChanAck)
{
    int nBId = 0;

    for (nBId = 0 ; nBId < Cfg.nTotalBoards; nBId++)
    {
        HwDll[nBId].HwRegCloseIPChanAck(bH323, lpCloseIPChanAck);
    }

    return;
}

//+++ END +++ added by helei, merged by jyp for voip-group,2006.12.28

//+++ END +++ added by helei, merged by jyp for voip-group,2006.12.25

//+++start+++ added by cxq for SHT-16C-CT/PCI/EC, 2007.07.25
void HwSetAdjustCtl(int nBId, int nBCh, BOOL bEnable)
{
    FIFOMSGITEM  Item;

    Item.Head.ucCommand = DLLCMD_SetAdjustCtl;
    Item.Head.wPara = nBCh;
    Item.Head.wDataLen = sizeof(UCHAR);
    Item.Msg.ucN[0] = (bEnable ? 1 : 0);

    HwSendMsgToSys(Item.Head.ucCommand,
                   nBId,
                   Item.Head.wPara,
                   Item.Head.wDataLen,
                   (unsigned char *)Item.Msg.ucN,
                   NULL);
}

//+++ end +++ added by cxq for SHT-16C-CT/PCI/EC, 2007.07.25

BOOL HwGetWhetherAllowingStateMachineTimeoutInSpyISDN(int nBId)
{
    return HwDll[nBId].HwGetWhetherAllowingStateMachineTimeoutInSpyISDN(nBId);
}

// +++Start+++ added by hunnad for SHN240B, 2008.1.16
int HwShnMsgRx(int nBId, void * RawBuffer, int RawBufferLength, int * DataRecievedLength)
{
	return HwDll[nBId].HwShnMsgRx(nBId, RawBuffer, RawBufferLength, DataRecievedLength);
}
int HwShnMsgTx(int nBId, void * RawData, int RawDataLength)
{
	return HwDll[nBId].HwShnMsgTx(nBId, RawData, RawDataLength);
}
// +++End+++ added by hunnad for SHN240B, 2008.1.16
//+++start+++ added by netwolf for BIP-41
DWORD HwShnQueryFreeBytes(int nBId)
{
	return HwDll[nBId].HwShnQueryFreeBytes(nBId);
}
BOOL HwDeviceIOCmd(int nBId,UCHAR ucParam)
{
	return HwDll[nBId].HwDeviceIOCmd(nBId,ucParam);
}

BOOL HwDeviceIOCmd2(int nBId, PWORD cmdBuffer)
{
	return HwDll[nBId].HwDeviceIOCmd2(nBId, cmdBuffer);
}

BOOL HwDeviceIOSDHLoopBack(int nBId, int nMode)
{
	return HwDll[nBId].HwDeviceIOSDHLoopBack(nBId, nMode);
}
//+++ end +++ added by netwolf for BIP-41
//+++start+++ added by netwolf for sc-4345
void HwChange2DMA(int nBId)
{
	HwDll[nBId].HwChange2DMA(nBId);
}

//+++ end +++ added by netwolf for sc-4345

//+++start+++ added by netwolf for v.34,2010.05.20
void HwSetChType(int nBId, int nBCh, WORD wChType)
{
	HwDll[nBId].HwSetChType(nBId, nBCh, wChType);
}

void HwSetChState(int nBId, int nBCh, WORD wChState)
{
	HwDll[nBId].HwSetChState(nBId, nBCh, wChState);
}
//+++ end +++ added by netwolf for v.34,2010.05.20

//+++start+++ add by cyq for iprr and ipra
HWDLL_CPP DWORD HwUSBKeySerial(int nBId,int nIndex)
{
	return HwDll[nBId].HwUSBKeySerial(nIndex);
}
//+++ end +++ add by cyq for iprr and ipra

void HwSetChV8Speed(int nBId, int nBCh, WORD wChState)
{
	HwDll[nBId].HwSetChV8Speed(nBId, nBCh, wChState);
}

int HwConnectOctTerms(int nCh1,int nCh2)
{
	return HwDll[0].HwConnectOctTerms(0,nCh1,nCh2);
}

int HwDisconnectTerms(int ch1,int ch2)
{
	return HwDll[0].HwDisconnectTerms(0,ch1,ch2);
}

#if defined(S905X_LINUX)
int HwActiveRtpSession(int nBId,int nBCh,int nPayload,int nRtpPayload, int nPtime, int nDynTvNumber, int nSendDTMFType, int nFaxMode, PCHAR pIP,int nPort)
{
	ActiveSessionCh[nBCh].nChState ++;
	return HwDll[nBId].HwActiveRtpSession(nBId,nBCh,nPayload,nRtpPayload,nPtime,nDynTvNumber,nSendDTMFType,nFaxMode,pIP,nPort);
}
#else
int HwActiveRtpSession(int nBId, int octid, int nBCh, int nPayload, int nRtpPayload, int nPtime, int nAmrAlign, int nSendDTMFType, int nFaxMode)
{
	return HwDll[nBId].HwActiveRtpSession(nBId, octid, nBCh, nPayload, nRtpPayload, nPtime, nAmrAlign, nSendDTMFType, nFaxMode);
}
#endif

int HwDeActiveRtpSession(int nBId,int nBCh)
{
	return HwDll[nBId].HwDeActiveRtpSession(nBId,nBCh);
}

int HwStartCapture(int nBId, int nCh,int nTimeOut)
{
	return HwDll[0].HwStartCapture(nBId,nCh,nTimeOut);
}

int HwStopCapture(int nBId, int nCh)
{
	return HwDll[0].HwStopCapture(nBId,nCh);
}

int HwStartRecorder(int nBId, int nCh)
{
	return HwDll[0].HwStartRecorder(nBId, nCh);
}

int HwSetLoopBack(int nBId,int nPcmNo, int dwMode)
{
	return HwDll[0].HwSetLoopBack(nBId,nPcmNo, dwMode);
}

int HwSetPTT(int nBId,int nCh, int operation)
{
	return HwDll[nBId].HwSetPTT(nBId,nCh, operation);
}

int HwStopRecorder(int nBId, int nCh)
{
	return HwDll[0].HwStopRecorder(nBId, nCh);
}

//#define OCT_BOARD_NUM 2
BOOL HwInitOctBoard(char* strConfigFile)
{
	BOOL bRtn = TRUE;
	int i;

	for(i = 0;i < OCT_BOARD_NUM;++i)
	{
		bRtn = HwDll[i].HwInitOctBoard(i,strConfigFile);
		if(FALSE == bRtn)
		{
			break;
		}
	}

	if(FALSE == bRtn)
	{
		CloseBoard(__LINE__);
		return FALSE;
	}

#if defined(SBC_500)||defined(SBC_1000)||defined(SBC60)
	HwDll[0].HwInitOctBoard(1,strConfigFile);	//传递传真等参数到oct
#endif

	return TRUE;
}

BOOL HwResetOctBoard(int nBId,char* strConfigFile)
{
	BOOL bRtn = TRUE;
	bRtn = HwDll[nBId].HwResetOctBoard(nBId,strConfigFile);
	return bRtn;
}

BOOL HwCloseOctBoard()
{
	for (int i = 0;i < OCT_BOARD_NUM;++i)
	{
		HwDll[i].HwCloseOctBoard(i);
	}
	return TRUE;
}

void HwGetHardwareMessage(unsigned short *message)
{
	HwDll[IP_BOARD_ID].HwGetHardwareMessage(message);
}

void HwSetOctSyslogLevel(int nLevel)
{
	HwDll[IP_BOARD_ID].HwSetOctSyslogLevel(nLevel);
}

#if defined(S905X_LINUX)
void HwModifyT38Attribute(int nBCh, PS905X_T38_ATTR pT38Attr)
{
	HwDll[IP_BOARD_ID].HwModifyT38Attribute(nBCh, (PVOID)pT38Attr);
}
#else
void HwModifyT38Attribute(int nBCh, WORD *pBuf)
{
        HwDll[IP_BOARD_ID].HwModifyT38Attribute(nBCh, pBuf);
}
#endif
void HwAddMemToList(unsigned char *buf, unsigned int len, int format, int index)
{
	HwDll[TDM_BOARD].HwAddMemToList(buf, len, format, index);
}
void HwStartPlayList(int nBId, int nBCh, unsigned short wListLen, unsigned short *pwList, int nFormat)
{
    PCH_INFO pChInfo = &Board[nBId].pCh[nBCh];
    HwDll[TDM_BOARD].HwStartPlayList(nBId, nBCh, wListLen, pwList, nFormat,pChInfo->PlayOp.bCallWait);
}
void HwFreeIndexData(int index)
{
	HwDll[TDM_BOARD].HwFreeIndexData(index);
}
void HwChangeFaxMode(int nBId, int nBCh, PS905X_FAX_ATTR pFaxAttr)
{
	HwDll[nBId].HwChangeFaxMode(nBId, nBCh, (PVOID)pFaxAttr);
} 
BOOL HwSetHookVT(int nBId, int nBCh, DWORD dwMinTime, DWORD dwMaxTime, BOOL bFlash)
{
	return HwDll[nBId].HwSetHookVT(nBId, nBCh, dwMinTime, dwMaxTime, bFlash);
}

BOOL HwSetLineFeed(int nBId, int nBCh, WORD wLineFeed)
{
	return HwDll[nBId].HwSetLineFeed(nBId, nBCh, wLineFeed);
}
void HwStartDetectVoice(int nBId, int nBCh, UCHAR ucFlag)
{
	if (!HwSendMsgToSys(DLLCMD_START_DETECT_VOICE,
		nBId,
		nBCh,
		sizeof(UCHAR),
		&ucFlag,
		NULL))
    {
#ifdef _DEBUG
        DbgPrint("fatal error HwStartDetectVoice(%d,%d) HwSendMsgToSys invoke error!!", nBId, nBCh);
#endif
    }
}
int HwRawMessage(int nBId, WORD wPara, UCHAR uCommand, WORD wDataLen, void* pData)
{
    if (HwDll[nBId].HwRawMessage != NULL)
        return HwDll[nBId].HwRawMessage(nBId, wPara, uCommand, wDataLen, pData);
    return -1;
}
#ifdef S905X_LINUX
void HwSend2833DT(int nBId, int nBCh, char cDt)
{
	HwDll[nBId].HwSend2833DT(nBId, nBCh, cDt);
}
int HwCheckRTPTimeOut(int nBid,int nBCh)
{
	return	HwDll[nBid].HwCheckRTPTimeOut(nBid,nBCh);
}
int HwSetRTPTimeout(int nTimeout)
{
	return	HwDll[0].HwSetRTPTimeout(nTimeout);
}
int HwResetRTPTime(int nBid,int nBCh)
{
	return	HwDll[nBid].HwResetRTPTime(nBid,nBCh);
}
int HwSetDSCP(int nDSCP)
{
	return	HwDll[0].HwSetDSCP(nDSCP);
}

void HwSetEncrypt(int nBId,int nBCh, UCHAR enc_flag, UCHAR enc11_value)
{
	HwDll[nBId].HwSetEncrypt(nBId,nBCh,enc_flag,enc11_value);
}

void HwSetSRTP(int nBId, int nBCh, int suite, char *key_send, int key_send_len, unsigned int ssrc_send, char *key_recv, int key_recv_len, int srtp_flag)
{
	HwDll[nBId].HwSetSRTP(nBId, nBCh, suite, key_send, key_send_len, ssrc_send, key_recv, key_recv_len, srtp_flag);
}

#endif

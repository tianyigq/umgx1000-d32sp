//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Mtp3.h
//摘    要：7号信令MTP3层函数声明
//
#ifndef MTP3_H
#define MTP3_H

#ifdef OS_UNIX
#ifdef  __cplusplus
extern "C"
{
#endif
#endif
    typedef int (WINAPI* MTP3CALLBACK_I_II)(int, int);
    typedef void (WINAPI* MTP3_V_V)(void);
    typedef BOOL (WINAPI* MTP3_B_I)(int);
    typedef int (WINAPI* MTP3_I_L)(LONG);
    typedef LONG(WINAPI* MTP3_L_L)(LONG);
    typedef int (WINAPI* MTP3_I_IL)(int, LONG);
    typedef BOOL (WINAPI* MTP3_B_II)(int, int);
    typedef int (WINAPI* MTP3_I_IIdWdWI)(int, DWORD, DWORD, int);
    typedef int (WINAPI* MTP3_I_IIpML)(int, int, PMSU, LONG);
    typedef int (WINAPI* MTP3_I_pML)(PMSU, LONG);
    typedef int (WINAPI* MTP3_I_IpSL)(int, PMTP2_STATUS, LONG);
    typedef BOOL (WINAPI* MTP3_B_L)(LONG);

    typedef BOOL (WINAPI* MTP3_B_IpUC)(int, PUCHAR);
    typedef DWORD (WINAPI* MTP3_DW_IpUC)(int, PUCHAR);
    typedef BOOL (WINAPI* MTP3_B_V)();

    typedef int (WINAPI* MTP3_I_IpML)(int, PMSU, LONG);
    typedef int (WINAPI* MTP3_I_IpCL)(int, PL3CMD, LONG);
    typedef int (WINAPI* MTP3_I_IpML)(int, PMSU, LONG);
    typedef int (WINAPI* MTP3_I_fpLUC)(MTP3CALLBACK_I_II, UCHAR);
    typedef UINT(WINAPI* MTP3_U_v)(void);    //add by wangjiang 2002.5.16
    typedef void (WINAPI* MTP3_V_L)(LONG);      //added by ouyang for 周期性发smlt消息,2003.8.6
    typedef void (WINAPI* MTP3_GW_SETCHANGEOVER)();    //added by liuby for 双网关 05.2.1
	typedef void (WINAPI* MTP3_V_LL)(LONG, LONG);	//added by fw for SC-4491, 2010.5.17
#ifdef OS_UNIX
#ifdef __cplusplus
}

#endif
#endif

MTP3_I_IIdWdWI   Mtp3RegisterLinkSet;
MTP3_B_II    Mtp3LoginLink;
MTP3_B_II    Mtp3LogoutLink;
MTP3_I_IL    Mtp3CheckUnregisterSs7Link;
MTP3_I_IL    Mtp3GetL23RFreeBytes;
MTP3_I_IL    Mtp3GetL23CFreeBytes;
MTP3_I_IL    Mtp3GetL32;
MTP3_I_IIpML   Mtp3WriteL2ToL3Msu;
MTP3_I_pML    Mtp3WriteL4ToL3Msu;
MTP3_L_L    Mtp3GetL43FreeBytes;
MTP3_L_L    Mtp3OnTimer;
MTP3_B_I    Mtp3GetLinkSetUsable;
MTP3_I_IpSL    Mtp3WriteLinkStatus;
MTP3_I_IpML    Mtp3ReadL3ToL4Msu;
MTP3_I_IpCL    Mtp3ReadL3ToL2Cmd;
MTP3_I_IpML    Mtp3ReadL3ToL2Msu;
MTP3_I_fpLUC   Mtp3SetCallbackFunc;// modify by xxb, for Ss7子业务字段可配置,2005.02.28
MTP3_V_V    Mtp3Close;
MTP3_U_v    GetVer; //add by wangjiang 2002.5.16

//added by ouyang 2002.10.15 for double gateway
MTP3_B_IpUC       MTP3WriteInfo;
MTP3_DW_IpUC      MTP3ReadInfo;
MTP3_B_V                MTP3CheckBufferEmpty;

MTP3_V_L                StartSLTM;     //added by ouyang for 周期性发smlt消息,2003.8.6
MTP3_L_L  Mtp3SetIsSTP; //added by xxb,for ss7可配置为信令转接点,2004.02.11
MTP3_GW_SETCHANGEOVER   Mtp3_GWSetChangeOver;//added by liuby for 双网关 05.2.1

MTP3_V_LL MTP3_Set_Apogee_DPC;	//added by fw for SC-4491, 2010.5.17
MTP3_V_LL MTP3_Set_Local_OPC;	//added by fw for SC-4491, 2010.5.17

HINSTANCE  hMtp3Dll;

BOOL LoadMtp3Dll(LPSTR errmsg)
{

#ifdef OS_MSWIN
    char szMtp3DllFile[] = "MTP3.DLL";
#elif  defined(OS_UNIX)
    char szMtp3DllFile[] = "libMtp3.so"  ;
#endif
    UINT uRequiredVer;

    hMtp3Dll = LoadLibrary(szMtp3DllFile);

    if (hMtp3Dll == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed: loading MTP3 module failed\"%s\"!", szMtp3DllFile);

        return FALSE;
    }

    // modify by xxb, for Ss7子业务字段可配置,2005.02.28
    Mtp3SetCallbackFunc = (MTP3_I_fpLUC) GetProcAddress(hMtp3Dll, "Mtp3SetCallbackFunc");

    if (Mtp3SetCallbackFunc == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed: \"Mtp3SetCallbackFunc()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3Close = (MTP3_V_V) GetProcAddress(hMtp3Dll, "Mtp3Close");

    if (Mtp3Close == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed :\"Mtp3Close()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3RegisterLinkSet = (MTP3_I_IIdWdWI) GetProcAddress(hMtp3Dll, "Mtp3RegisterLinkSet");

    if (Mtp3RegisterLinkSet == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed :\"Mtp3RegisterLinkSet()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3LoginLink = (MTP3_B_II) GetProcAddress(hMtp3Dll, "Mtp3LoginLink");

    if (Mtp3LoginLink == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3LoginLink()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3LogoutLink = (MTP3_B_II) GetProcAddress(hMtp3Dll, "Mtp3LogoutLink");

    if (Mtp3LogoutLink == NULL)
    {

//++++++++++START++++++++ appended by wy for linux transplant Sun May  9 18:48:35 CST 2004
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3LogoutLink()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3CheckUnregisterSs7Link = (MTP3_I_IL) GetProcAddress(hMtp3Dll, "QueryLogoutOk");

    if (Mtp3CheckUnregisterSs7Link == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"QueryLogoutOk()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3GetL23RFreeBytes = (MTP3_I_IL) GetProcAddress(hMtp3Dll, "Mtp3GetL23RFreeBytes");

    if (Mtp3GetL23RFreeBytes == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3GetL23RFreeBytes()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3GetL23CFreeBytes = (MTP3_I_IL) GetProcAddress(hMtp3Dll, "Mtp3GetL23CFreeBytes");

    if (Mtp3GetL23CFreeBytes == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3GetL23CFreeBytes()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3GetL32 = (MTP3_I_IL) GetProcAddress(hMtp3Dll, "GetMTP3TFree");

    if (Mtp3GetL32 == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"GetMTP3TFree()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }


    Mtp3WriteL2ToL3Msu = (MTP3_I_IIpML) GetProcAddress(hMtp3Dll, "Mtp3WriteL2ToL3Msu");

    if (Mtp3WriteL2ToL3Msu == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3WriteL2ToL3Msu()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3WriteL4ToL3Msu = (MTP3_I_pML) GetProcAddress(hMtp3Dll, "Mtp3WriteL4ToL3Msu");

    if (Mtp3WriteL4ToL3Msu == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3WriteL4ToL3Msu()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3GetL43FreeBytes = (MTP3_L_L) GetProcAddress(hMtp3Dll, "GetL4Free");

    if (Mtp3GetL43FreeBytes == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"GetL4Free()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3WriteLinkStatus = (MTP3_I_IpSL) GetProcAddress(hMtp3Dll, "Mtp3WriteLinkStatus");

    if (Mtp3WriteLinkStatus == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3WriteLinkStatus()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3ReadL3ToL4Msu = (MTP3_I_IpML) GetProcAddress(hMtp3Dll, "Mtp3ReadL3ToL4Msu");

    if (Mtp3ReadL3ToL4Msu == NULL)
    {
        wsprintf(errmsg, "Loading MTP3 Layer of NO.7 Server failed: \"Mtp3ReadL3ToL4Msu()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3ReadL3ToL2Cmd = (MTP3_I_IpCL) GetProcAddress(hMtp3Dll, "Mtp3ReadL3ToL2Cmd");

    if (Mtp3ReadL3ToL2Cmd == NULL)
    {
        wsprintf(errmsg, "Loading MTP3 Layer of NO.7 Server failed: \"Mtp3ReadL3ToL2Cmd()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3ReadL3ToL2Msu = (MTP3_I_IpML) GetProcAddress(hMtp3Dll, "Mtp3ReadL3ToL2Msu");

    if (Mtp3ReadL3ToL2Msu == NULL)
    {
        wsprintf(errmsg, "Loading MTP3 Layer of NO.7 Server failed: \"Mtp3ReadL3ToL2Msu()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3OnTimer = (MTP3_L_L) GetProcAddress(hMtp3Dll, "Mtp3OnTimer");

    if (Mtp3OnTimer == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3OnTimer()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    Mtp3GetLinkSetUsable = (MTP3_B_I) GetProcAddress(hMtp3Dll, "Mtp3GetLinkSetUsable");

    if (Mtp3GetLinkSetUsable == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3GetLinkSetUsable()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    //add by wangjiang 2002.5.16-----begin
    GetVer = (MTP3_U_v) GetProcAddress(hMtp3Dll, "GetVer");

    if (Mtp3GetLinkSetUsable == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"GetVer()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }
    else
    {
        uRequiredVer = 20001;

        if (GetVer() < uRequiredVer)
        {
            wsprintf(errmsg, "Starting NO.7 Server failed : current version mtp3 %d, please update to %d version。", GetVer(), uRequiredVer);

            FreeLibrary(hMtp3Dll);
            return FALSE;
        }
    }

    //add by wangjiang 2002.5.16-----end

    //added by ouyang 2002.10.15----begin
    MTP3WriteInfo = (MTP3_B_IpUC)GetProcAddress(hMtp3Dll, "MTP3WriteInfo");

    if (MTP3WriteInfo == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"MTP3WriteInfo()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    MTP3ReadInfo = (MTP3_DW_IpUC)GetProcAddress(hMtp3Dll, "MTP3ReadInfo");

    if (MTP3ReadInfo == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"MTP3ReadInfo()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    MTP3CheckBufferEmpty = (MTP3_B_V)GetProcAddress(hMtp3Dll, "MTP3CheckBufferEmpty");

    if (MTP3CheckBufferEmpty == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"MTP3CheckBufferEmpty()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    //added by ouyang 2002.10.15 ---------end

    //++START++added by ouyang for 周期性发smlt消息,2003.8.6
    StartSLTM = (MTP3_V_L)GetProcAddress(hMtp3Dll, "StartSLTM");

    if (MTP3CheckBufferEmpty == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"StartSLTM()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

//++END++added by ouyang for 周期性发smlt消息,2003.8.6
    //+++BEGIN+++ added by xxb,for ss7可配置为信令转接点,2004.02.11
    Mtp3SetIsSTP = (MTP3_L_L)GetProcAddress(hMtp3Dll, "Mtp3SetIsSTP");

    if (Mtp3SetIsSTP == NULL)
    {
        wsprintf(errmsg, "Starting NO.7 Server failed : \"Mtp3SetIsSTP()\" not found! %s!", szMtp3DllFile);

        FreeLibrary(hMtp3Dll);
        return FALSE;
    }//+++END+++ added by xxb,for ss7可配置为信令转接点,2004.02.11

    //++Start++added by liuby for 双网关 05.2.1
    Mtp3_GWSetChangeOver = (MTP3_GW_SETCHANGEOVER)GetProcAddress(hMtp3Dll, "GWSetChangeOver");

    if (Mtp3_GWSetChangeOver == NULL)
    {
        wsprintf(errmsg, "Start No.7 Server failed: \"GWSetChangeOver()\" not found! %s!", szMtp3DllFile);
        FreeLibrary(hMtp3Dll);
        return FALSE;
    }

    //++End++added by liuby for 双网关 05.2.1

	//+++start+++ added by fw for SC-4491, 2010.5.17
	MTP3_Set_Apogee_DPC = (MTP3_V_LL)GetProcAddress(hMtp3Dll, "Set_Apogee_DPC");
	if (NULL == MTP3_Set_Apogee_DPC)
	{
		wsprintf(errmsg, "Start No.7 Server failed: \"Set_Apogee_DPC()\" not found! %s!", szMtp3DllFile);
		FreeLibrary(hMtp3Dll);
		return FALSE;
	}

	MTP3_Set_Local_OPC = (MTP3_V_LL)GetProcAddress(hMtp3Dll, "Set_Local_OPC");
	if (NULL == MTP3_Set_Local_OPC)
	{
		wsprintf(errmsg, "Start No.7 Server failed: \"Set_Local_OPC()\" not found! %s!", szMtp3DllFile);
		FreeLibrary(hMtp3Dll);
		return FALSE;
	}
	//+++end+++ added by fw for SC-4491, 2010.5.17

    return TRUE;
}



void FreeMtp3Dll()
{
    if (hMtp3Dll != NULL)
    {
        FreeLibrary(hMtp3Dll);
        hMtp3Dll = NULL;
    }
}

#endif

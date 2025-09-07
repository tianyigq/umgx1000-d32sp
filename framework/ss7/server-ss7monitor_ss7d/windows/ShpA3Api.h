typedef BOOL (WINAPI* SHPA3_I_pCpC)(LPSTR, LPSTR);
typedef BOOL (WINAPI* SHPA3_I_V)(void);
typedef BOOL (WINAPI* SHPA3_V_pC)(LPSTR);

SHPA3_I_pCpC SsmStartCti;
SHPA3_I_V  SsmCloseCti;
SHPA3_V_pC  SsmGetLastErrMsg;

HINSTANCE  hDllShpA3;

BOOL LoadDllShpA3(LPSTR errmsg)
{
    char szDllFile[] = "Shp_A3.DLL";

    hDllShpA3 = LoadLibrary(szDllFile);

    if (hDllShpA3 == NULL)
    {
        wsprintf(errmsg, "启动语音卡硬件设备驱动程序失败: 无法加载Shp_A3.dll模块!");
        return FALSE;
    }

    SsmStartCti = (SHPA3_I_pCpC) GetProcAddress(hDllShpA3, "SsmStartCti");

    if (SsmStartCti == NULL)
    {
        wsprintf(errmsg, "启动语音卡硬件设备驱动程序失败: \"SsmStartCti()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllShpA3);
        return FALSE;
    }

    SsmCloseCti = (SHPA3_I_V) GetProcAddress(hDllShpA3, "SsmCloseCti");

    if (SsmCloseCti == NULL)
    {
        wsprintf(errmsg, "启动语音卡硬件设备驱动程序失败: \"SsmCloseCti()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllShpA3);
        return FALSE;
    }

    SsmGetLastErrMsg = (SHPA3_V_pC) GetProcAddress(hDllShpA3, "SsmGetLastErrMsg");

    if (SsmGetLastErrMsg == NULL)
    {
        wsprintf(errmsg, "启动语音卡硬件设备驱动程序失败: \"SsmGetLastErrMsg()\" not found! DLL=%s!", szDllFile);
        FreeLibrary(hDllShpA3);
        return FALSE;
    }

    return TRUE;
}

void FreeDllShpA3()
{
    if (hDllShpA3 != NULL)
    {
        FreeLibrary(hDllShpA3);
        hDllShpA3 = NULL;
    }
}






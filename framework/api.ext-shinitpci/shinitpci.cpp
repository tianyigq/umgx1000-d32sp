

/************************************
  REVISION LOG ENTRY
  Revision By: ...
  Revised on 02-7-1 16:47:24
  Comments: ...
 ************************************/

#include "../../common/platform/compat.h"

#ifdef OS_MSWIN
#include <windows.h>
#include <winioctl.h>
#pragma warning( disable : 4101 )
#endif

#include <stdio.h>
#include "Ioctlcmd.h"

#include "shinitpci.h"



#define MAX_BOARD   20 //by xxb 8-->20,2005.05.27

typedef struct tagSYS_CONFIG
{
    int  nTotalBoards;
    int  nSysIntNo;
    int  nSysIntTime;
    int  nWhoApplySysInt;
    int  nWhoSupplySysClock;

    int  nMaxAppCh;
    DWORD dwSysPcmNo;

    char pszModel[MAX_BOARD][50];
    DWORD dwSerialNumber[MAX_BOARD];

}SYS_CONFIG, *PSYS_CONFIG;


static SYS_CONFIG Cfg;
char lpErrMsg[300];

BOOL ReadReg();

#ifdef OS_MSWIN
BOOL WINAPI DllMain(HANDLE hModule, DWORD dwReason, LPVOID lpReserved)
{
    HANDLE hMapObject = NULL;

    switch (dwReason)
    {
    case DLL_PROCESS_ATTACH:
        memset(&Cfg, 0, sizeof(SYS_CONFIG)); //added by lgj for 24DST Release, 2007.01.15
        ReadReg();
        break;

    case DLL_THREAD_ATTACH:
        break;

    case DLL_THREAD_DETACH:
        break;

    case DLL_PROCESS_DETACH:
        break;

    default:
        break;
    }

    return true;
}

#elif defined(OS_UNIX)
void shdpciso_init(void)__attribute__((constructor));
void shdpciso_init(void)
{
    ReadReg();
}

#endif

// Function name : ReadShConfigFile
// Description     : Read values from shconfigfile or from the registry.
// Return type  : BOOL
// Argument         : LPSTR lpFile
// Argument         : BOOL bReadFromReg
/*
BOOL ReadReg( )
{
 LPCTSTR lpSec, lpKey;
 int nRet;

 HKEY hReadKey;
 LONG IRc;
 DWORD dwDataType;
 DWORD dwLength;
 DWORD dwSerialNumber;
 DWORD dwIndex=0;
 char cSubKey[100];
 int  nBId=0;
 int  nPci8=0;
 int  nPci16=0;
 int  nPci60=0;
 int  nPci8Fax=0;
 char szDeviceName[100];
 HANDLE hDevice;
 BOOL bResult;
 DWORD dwBytes;


 for (int nSlot=0; nSlot<30; nSlot++)
 {

  sprintf(cSubKey, "%s%d", "System\\Synway\\SlotNumber", nSlot);
  IRc=RegOpenKeyEx(HKEY_LOCAL_MACHINE,
   cSubKey,
   NULL,
   KEY_READ,
   &hReadKey);
   if(IRc!= ERROR_SUCCESS)
   continue;
  if (nBId == 0)
  {
   Cfg.nTotalBoards = 0;
  }

  dwLength = sizeof(dwSerialNumber);


  char pTempModel[200];
  long lBufSize = 200;

  DWORD dwBoardType;
  IRc = RegQueryValueEx(hReadKey,
   "BoardType",
   NULL,
   &dwDataType,
   (LPBYTE) &dwBoardType,
   &dwLength);

  if(IRc!= ERROR_SUCCESS)
  {
   wsprintf(lpErrMsg, "Can not read from Registry");
   return FALSE;
  }

  switch (dwBoardType)
  {
  case 0x6:
   wsprintf(szDeviceName,"\\\\.\\Shf-8a-pci-%d",nPci8Fax);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci8Fax++;
    lstrcpy( pTempModel ,"SHF-8A-CT/PCI");
    bResult = DeviceIoControl( hDevice,
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
   }
   break;
  case 0x7:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel ,"SHD-60A-CT/SS1");
    bResult = DeviceIoControl( hDevice,
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
   }
   break;
  case 0x9:
   wsprintf(szDeviceName,"\\\\.\\Sht-16a-pci-%d",nPci16);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci16++;
    lstrcpy( pTempModel , "SHT-16A-CT/PCI");
    bResult = DeviceIoControl( hDevice,
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
   }
   break;
  case 0xa:
   wsprintf(szDeviceName,"\\\\.\\Sht-8a-pci-%d",nPci8);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci8++;
    lstrcpy( pTempModel , "SHT-8A/PCI");
    bResult = DeviceIoControl( hDevice,
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
   }
   break;
  case 0xb:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-60A-CT/SS7");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;
  case 0xc:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-60A-CT/ISDN");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;
  case 0x1d:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-30A-CT/SS1");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;
  case 0x1e:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-30A-CT/SS7");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;
  case 0x1f:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-30A-CT/ISDN");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;

  case 0xd:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-120A-CT/SS1");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;

  case 0xe:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-120A-CT/SS7");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;
  case 0xf:
   wsprintf(szDeviceName,"\\\\.\\Pci9050-%d",nPci60);
   hDevice = CreateFile(szDeviceName,
        0,
        0,
        NULL,
        CREATE_NEW,
        FILE_ATTRIBUTE_NORMAL,
        NULL
        );
   if( hDevice == INVALID_HANDLE_VALUE )
    continue;
   else
   {
    nPci60++;
    lstrcpy( pTempModel , "SHD-120A-CT/ISDN");
    bResult = DeviceIoControl( hDevice, //add by wangjiang 2002.5.20
       IOCTL_HwGetSerialNum,NULL,0,
       &dwSerialNumber,
       sizeof(DWORD) ,&dwBytes,0);

    CloseHandle(hDevice);
    Cfg.nWhoSupplySysClock = nBId;
   }
   break;
//add by wangjiang for 8B 16B 2003.3.15----begin
 case 0x24:
  wsprintf(szDeviceName,"\\\\.\\Sht-16a-pci-%d",nPci16);
  hDevice = CreateFile(szDeviceName,
       0,
       0,
       NULL,
       CREATE_NEW,
       FILE_ATTRIBUTE_NORMAL,
       NULL
       );
  if( hDevice == INVALID_HANDLE_VALUE )
   continue;
  else
  {
   nPci16++;
   lstrcpy( pTempModel , "SHT-16B-CT/PCI");
   bResult = DeviceIoControl( hDevice,
      IOCTL_HwGetSerialNum,NULL,0,
      &dwSerialNumber,
      sizeof(DWORD) ,&dwBytes,0);

   CloseHandle(hDevice);
  }
  break;

 case 0x25:
  wsprintf(szDeviceName,"\\\\.\\Sht-16a-pci-%d",nPci16);
  hDevice = CreateFile(szDeviceName,
       0,
       0,
       NULL,
       CREATE_NEW,
       FILE_ATTRIBUTE_NORMAL,
       NULL
       );
  if( hDevice == INVALID_HANDLE_VALUE )
   continue;
  else
  {
   nPci16++;
   lstrcpy( pTempModel , "SHT-16B-CT/PCI/FAX");
   bResult = DeviceIoControl( hDevice,
      IOCTL_HwGetSerialNum,NULL,0,
      &dwSerialNumber,
      sizeof(DWORD) ,&dwBytes,0);

   CloseHandle(hDevice);
  }
  break;

 case 0x26:
  wsprintf(szDeviceName,"\\\\.\\Sht-8a-pci-%d",nPci8);
  hDevice = CreateFile(szDeviceName,
       0,
       0,
       NULL,
       CREATE_NEW,
       FILE_ATTRIBUTE_NORMAL,
       NULL
       );
  if( hDevice == INVALID_HANDLE_VALUE )
   continue;
  else
  {
   nPci8++;
   lstrcpy( pTempModel , "SHT-8B/PCI");
   bResult = DeviceIoControl( hDevice,
      IOCTL_HwGetSerialNum,NULL,0,
      &dwSerialNumber,
      sizeof(DWORD) ,&dwBytes,0);

   CloseHandle(hDevice);
  }
  break;

 case 0x27:
  wsprintf(szDeviceName,"\\\\.\\Sht-8a-pci-%d",nPci8);
  hDevice = CreateFile(szDeviceName,
       0,
       0,
       NULL,
       CREATE_NEW,
       FILE_ATTRIBUTE_NORMAL,
       NULL
       );
  if( hDevice == INVALID_HANDLE_VALUE )
   continue;
  else
  {
   nPci8++;
   lstrcpy( pTempModel , "SHT-8B/PCI/FAX");
   bResult = DeviceIoControl( hDevice,
      IOCTL_HwGetSerialNum,NULL,0,
      &dwSerialNumber,
      sizeof(DWORD) ,&dwBytes,0);

   CloseHandle(hDevice);
  }
  break;

//add by wangjiang for 8B 16B 2003.3.15----end
  default:
   wsprintf(lpErrMsg, "unknown Board Model: %x", dwBoardType);
   return FALSE;
  }


  Cfg.nTotalBoards ++;
//  Cfg.BoardCfgArray.SetSize(Cfg.nTotalBoards);

  lstrcpy(Cfg.pszModel[nBId] , pTempModel);
  Cfg.dwSerialNumber[nBId] = dwSerialNumber;

  nBId++;
  if (IRc == ERROR_SUCCESS || IRc == ERROR_NO_MORE_ITEMS)
   RegCloseKey(hReadKey);
 }

 if(nBId == 0)
 {
  wsprintf(lpErrMsg, "can not find Pci Boards");
  return FALSE;
 }


 return TRUE;

}
*/


//add by wangjiang for Ver4.0 2003.6.10

//add by wangjiang for 4.0 2003.4.24----begin

// Fill the second string with the board model, according to ucBoardModel
BOOL FillBoardModel(UCHAR ucBoardModel, char * pTempModel)
{
    switch (ucBoardModel)
    {
    case 0x7:
        lstrcpy(pTempModel, "SHD-60A-CT/SS1");
        break;
    case 0xb:
        lstrcpy(pTempModel, "SHD-60A-CT/SS7");
        break;
    case 0xc:
        lstrcpy(pTempModel, "SHD-60A-CT/ISDN");
        break;
    case 0xd:
        lstrcpy(pTempModel, "SHD-120A-CT/SS1");
        break;
    case 0xe:
        lstrcpy(pTempModel, "SHD-120A-CT/SS7");
        break;
    case 0xf:
        lstrcpy(pTempModel, "SHD-120A-CT/ISDN");
        break;
    case 0x1d:
        lstrcpy(pTempModel, "SHD-30A-CT/SS1");
        break;
    case 0x1e:
        lstrcpy(pTempModel, "SHD-30A-CT/SS7");
        break;
    case 0x1f:
        lstrcpy(pTempModel, "SHD-30A-CT/ISDN");
        break;
    case 0x9:
        lstrcpy(pTempModel, "SHT-16A-CT/PCI");
        break;
    case 0xa:
        lstrcpy(pTempModel, "SHT-8A/PCI");
        break;
    case 0x24:
        lstrcpy(pTempModel, "SHT-16B-CT/PCI");
        break;
    case 0x43:
        lstrcpy(pTempModel, "DST-1600");
        break;
    case 0x25:
        lstrcpy(pTempModel , "SHT-16B-CT/PCI/FAX");
        break;
    case 0x26:
        lstrcpy(pTempModel , "SHT-8B/PCI");
        break;
    case 0x27:
        lstrcpy(pTempModel , "SHT-8B/PCI/FAX");
        break;
    case 0x16:
        lstrcpy(pTempModel, "SHD-30A/CPCI");
        break;
    case 0x17:
        lstrcpy(pTempModel, "SHD-60A/CPCI");
        break;
    case 0x18:
        lstrcpy(pTempModel, "SHD-120A/CPCI");
        break;
    case 0x14:
        lstrcpy(pTempModel, "SHT-16B-CT/CPCI");
        break;
    case 0x32:
        lstrcpy(pTempModel, "SHT-16B-CT/CPCI/FAX");
        break;
    case 0x20:
        lstrcpy(pTempModel, "SHD-30A-CT/FJ");
        break;
    case 0x15:
        lstrcpy(pTempModel, "SHD-60A-CT/FJ");
        break;
    case 0x29:
        lstrcpy(pTempModel, "SHD-60B-CT/PCI/FAX");
        break;
    case 0x28:
        lstrcpy(pTempModel, "SHD-30B-CT/PCI/FAX");
        break;
    case 0x2c:
        lstrcpy(pTempModel, "SHD-240A-CT/SS7/CPCI");
        break;
    case 0x2f:
        lstrcpy(pTempModel, "SHD-240S-CT/SS7/CPCI");
        break;
    case 0x50:
        lstrcpy(pTempModel, "SHD-480C-CT/CPCI");
        break;
    case 0x51:
        lstrcpy(pTempModel, "SHD-480C-CT/CPCI/EC");
        break;
    case 0x52:
        lstrcpy(pTempModel, "SHD-240C-CT/CPCI");
        break;
    case 0x53:
        lstrcpy(pTempModel, "SHD-240C-CT/CPCI/EC");
        break;
    case 0x2d:
        lstrcpy(pTempModel, "SHD-480A-CT/SS7/CPCI");
        break;
    case 0x36:
        lstrcpy(pTempModel, "SHD-60B-CT/CPCI/FAX");
        break;
    case 0x30:
        lstrcpy(pTempModel, "SHD-480S-CT/SS7/CPCI");
        break;
    case 0x3b:
        lstrcpy(pTempModel, "SHR-16DA-CT/PCI");
        break;

    case 0x42:
        lstrcpy(pTempModel, "SHT-120A-CT/PCI");
        break;
    case 0x31:
        lstrcpy(pTempModel, "SHT-16B-CT/CPCI/MP3");
        break;

    case 0x46:
        lstrcpy(pTempModel, "SHT-2A/USB");
        break;
    case 0x47:
        lstrcpy(pTempModel, "SHT-4A/USB");
        break;

    case 0x5F:
        lstrcpy(pTempModel, "SHT-2B/USB");
        break;
    case 0x60:
        lstrcpy(pTempModel, "SHT-4B/USB");
        break;
        //+++ end +++ added by cxq for USB,2006.03.22

        //+++start+++ added by LCL for support CAS(cpci), 2006.01.05
    case 0x4a:
        lstrcpy(pTempModel, "SHT-120A-CT/CPCI");
        break;
        //+++ end +++ added by LCL for support CAS(cpci), 2006.01.05

        //+++Start+++ added by xxh for support shv, 2006.8.30
    case 0x56:
        lstrcpy(pTempModel, "SHV-240A-CT/PCI");
        break;
    case 0x55:
        lstrcpy(pTempModel, "SHV-120A-CT/PCI");
        break;
    case 0x65:
        lstrcpy(pTempModel, "SHV-240A-CT/cPCI");
        break;
    case 0x64:
        lstrcpy(pTempModel, "SHV-120A-CT/cPCI");
        break;
        //+++end+++  added by xxh for support shv, 2006.8.30
        //+++start+++ added by lgj for 24DST Release, 2007.01.15
    case 0x63:
        lstrcpy(pTempModel, "SHR-24DA-CT/PCI");
        break;
        //+++ end +++ added by lgj for 24DST Release, 2007.01.15
        //+++START+++ modified by ys for 30c/60c/30b-fj, 2007.05.30
    case 0x4b:
        lstrcpy(pTempModel, "SHD-30C-CT/PCI");
        break;
    case 0x4d:
        lstrcpy(pTempModel, "SHD-60C-CT/PCI");
        break;
    case 0x4f:
        lstrcpy(pTempModel, "SHD-120C-CT/PCI");
        break;

    case 0x66:
        lstrcpy(pTempModel, "SHD-30B-CT/PCI/FJ");
        break;
        //+++START+++added by gaoliang for support 30C_60C_FAX ,2008.8.5
    case 0x4c:
        lstrcpy(pTempModel, "SHD-30C-CT/PCI/FAX");
        break;
    case 0x4e:
        lstrcpy(pTempModel, "SHD-60C-CT/PCI/FAX");
        break;
        //+++END+++added by gaoliang for support 30C_60C_FAX ,2008.8.5
    case 0x57: //SHD-240D-CT/PCI
        lstrcpy(pTempModel, "SHD-240D-CT/PCI");
        break;
    case 0x58: //SHD-240D-CT/PCI/EC
        lstrcpy(pTempModel, "SHD-240D-CT/PCI/EC");
        break;
    case 0x59: //SHD-120D-CT/PCI
        lstrcpy(pTempModel, "SHD-120D-CT/PCI");
        break;
    case 0x5a: //SHD-120D-CT/PCI/EC
        lstrcpy(pTempModel, "SHD-120D-CT/PCI/EC");
        break;

    case 0x67: //SHD-60B-CT/PCI/FJ
        lstrcpy(pTempModel, "SHD-60B-CT/PCI/FJ");
        break;

    case 0x5d:
        lstrcpy(pTempModel, "SHN-32A-CT/PCI");
        break;

    case 0x5c:
        lstrcpy(pTempModel, "SHT-16C-CT/PCI/FAX");
        break;

    case 0x5b:
        lstrcpy(pTempModel , "SHT-8C/PCI/FAX");
        break;

    case 0x6A:
        lstrcpy(pTempModel, "SHT-16C-CT/PCI/EC");
        break;

    case 0x6B:
        lstrcpy(pTempModel, "SHT-8C/PCI/EC");
        break;

    case 0x68:
        lstrcpy(pTempModel, "ATP-24A/PCI");
        break;
    case 0x6c:
        lstrcpy(pTempModel, "ATP-24A/PCI+");
        break;
	case 0x6d:
        lstrcpy(pTempModel, "SHN-120B-CT/PCI+");
        break;
	case 0x69:
		lstrcpy(pTempModel, "DST-24B/PCI");
        break;
	case 0x6e:
		lstrcpy(pTempModel, "DST-24B/PCI+");
        break;
	case 0x8b:
		lstrcpy(pTempModel, "DST-24B/PCIe");
        break;
	case 0x8c:
		lstrcpy(pTempModel, "DST-24B/PCIe+");
        break;
	case 0x83:
        lstrcpy(pTempModel, "SHN-60B-CT/PCI+");
        break;
        //+++START+++ Add by pgy for APE-1 Support ATP-24A/PCIe & ATP-24A/PCIe+,2008/08/20
    case 0x84:
        lstrcpy(pTempModel, "ATP-24A/PCIe");
        break;
    case 0x85:
        lstrcpy(pTempModel, "ATP-24A/PCIe+");
        break;
        //+++END+++ Add by pgy for APE-1 Support ATP-24A/PCIe & ATP-24A/PCIe+,2008/08/20
    case 0x86:
        lstrcpy(pTempModel, "SHD-120D-CT/PCI/CAS");
        break;
    case 0x87:
        lstrcpy(pTempModel, "SHD-240D-CT/PCI/CAS");
        break;
	case 0x88:
        lstrcpy(pTempModel, "SHN-32B-CT/PCI+");
        break;
	case 0x89:
        lstrcpy(pTempModel, "SHN-16B-CT/PCI+");
        break;
	case 0x8a:
        lstrcpy(pTempModel, "SHN-8B-CT/PCI+");
        break;
		////////////////////////////////////////////////////////////////////////////
/////////////////liyun   start//////////////////////////////////////////////
	case 0x9d:
        lstrcpy(pTempModel, "DTP-30C/PCI");
        break;
	case 0x9e:
		lstrcpy(pTempModel, "DTP-30C/PCI+");
        break;
	case 0x9f:
		lstrcpy(pTempModel, "DTP-60C/PCI");
        break;
	case 0xa0:
		lstrcpy(pTempModel, "DTP-60C/PCI+");
        break;
	case 0xa1:
		lstrcpy(pTempModel, "DTP-120C/PCI");
        break;
	case 0xa2:
        lstrcpy(pTempModel, "DTP-120C/PCI+");
        break;
    case 0x6f:
        lstrcpy(pTempModel, "DTP-30C/PCIe");
        break;
	case 0x70:
        lstrcpy(pTempModel, "DTP-30C/PCIe+");
        break;
	case 0x71:
        lstrcpy(pTempModel, "DTP-60C/PCIe");
        break;
	case 0x72:
        lstrcpy(pTempModel, "DTP-60C/PCIe+");
        break;
	case 0x73:
        lstrcpy(pTempModel, "DTP-120C/PCIe");
        break;
	case 0x74:
        lstrcpy(pTempModel, "DTP-120C/PCIe+");
        break;
	case 0x94:
        lstrcpy(pTempModel, "SHD-30E-CT/PCI");
        break;
	case 0x96:
		lstrcpy(pTempModel, "SHD-30E-CT/PCI/FAX");
        break;
	case 0x95:
		lstrcpy(pTempModel, "SHD-30E-CT/PCI/EC");
        break;
	case 0x97:
		lstrcpy(pTempModel, "SHD-60E-CT/PCI");
        break;
	case 0x99:
		lstrcpy(pTempModel, "SHD-60E-CT/PCI/FAX");
        break;
	case 0x98:
        lstrcpy(pTempModel, "SHD-60E-CT/PCI/EC");
        break;
	case 0x8e:
        lstrcpy(pTempModel, "SHD-120E-CT/PCI");
        break;
	case 0x90:
        lstrcpy(pTempModel, "SHD-120E-CT/PCI/FAX");
        break;
    case 0x8f:
        lstrcpy(pTempModel, "SHD-120E-CT/PCI/EC");
        break;
	case 0x91:
        lstrcpy(pTempModel, "SHD-240E-CT/PCI");
        break;
	case 0x93:
        lstrcpy(pTempModel, "SHD-240E-CT/PCI/FAX");
        break;
	case 0x92:
        lstrcpy(pTempModel, "SHD-240E-CT/PCI/EC");
        break;	
	case 0x75:
        lstrcpy(pTempModel, "SHD-30E-CT/PCIe");
        break;
	case 0x77:
		lstrcpy(pTempModel, "SHD-30E-CT/PCIe/FAX");
        break;
	case 0x76:
		lstrcpy(pTempModel, "SHD-30E-CT/PCIe/EC");
        break;
	case 0x78:
		lstrcpy(pTempModel, "SHD-60E-CT/PCIe");
        break;
	case 0x7a:
		lstrcpy(pTempModel, "SHD-60E-CT/PCIe/FAX");
        break;
	case 0x79:
        lstrcpy(pTempModel, "SHD-60E-CT/PCI/EC");
        break;
    case 0x7b:
        lstrcpy(pTempModel, "SHD-120E-CT/PCIe");
        break;
    case 0x7d:
        lstrcpy(pTempModel, "SHD-120E-CT/PCIe/FAX");
        break;
    case 0x7c:
        lstrcpy(pTempModel, "SHD-120E-CT/PCIe/EC");
        break;
    case 0x7e:
        lstrcpy(pTempModel, "SHD-240E-CT/PCIe");
        break;
	case 0x80:
        lstrcpy(pTempModel, "SHD-240E-CT/PCIe/FAX");
        break;
	case 0xA6:
        lstrcpy(pTempModel, "PCM1280E");
        break;
	case 0xA7:
        lstrcpy(pTempModel, "SHD-240E-CT/PCIe/VAR");
        break;
	case 0x7f:
        lstrcpy(pTempModel, "SHD-240E-CT/PCI/EC");
        break;
	case 0x9C:
		lstrcpy(pTempModel, "SHF-4D/PCI");
		break;
	case 0x9B:
		lstrcpy(pTempModel, "SHF-2D/PCI");
		break;
	case 0xA4:
        lstrcpy(pTempModel, "SHT-16D-CT/PCIe");
        break;
/////////////////liyun //////////////////////////////////////////////
///////////////////////////////////end/////////////////////////////////////////
    default:
#ifdef OS_UNIX
        lstrcpy(pTempModel, "Unknow PCI Card Model");
#endif
        return FALSE;
    }

    return TRUE;
}


int ReadSerialNoFromBoard(int nIndex, char * pTempModel, DWORD &dwSerialNumber,
                          DWORD &dwBoardModel, LPSTR lpErrMsg)
{
    char szDeviceName[100];
    HANDLE hDevice;
    BOOL bResult;
    DWORD dwBytes;
    UCHAR ucBoardModel;

#ifdef OS_MSWIN
    wsprintf(szDeviceName, "\\\\.\\pci9050-%d", nIndex);
    hDevice = CreateFile(szDeviceName,
                         0,
                         0,
                         NULL,
                         CREATE_NEW,
                         FILE_ATTRIBUTE_NORMAL,
                         NULL
                        );
#elif defined(OS_UNIX)
    wsprintf(szDeviceName, "/dev/shdctl");
    hDevice = open(szDeviceName, O_RDWR);
#endif

    if (hDevice == INVALID_HANDLE_VALUE)
    {
#ifdef OS_MSWIN
        wsprintf(szDeviceName, "\\\\.\\decusb-%d", nIndex);
        hDevice = CreateFile(szDeviceName,
                             0,
                             0,
                             NULL,
                             CREATE_NEW,
                             FILE_ATTRIBUTE_NORMAL,
                             NULL
                            );
#elif defined(OS_UNIX)
        wsprintf(szDeviceName, "/dev/shdusb");
        hDevice = open(szDeviceName, O_RDWR);
#endif
    }

    if (hDevice == INVALID_HANDLE_VALUE)
        return 0;
    else
    {
#ifdef OS_MSWIN
        bResult = DeviceIoControl(hDevice,
                                  IOCTL_HwGetBoardModel, NULL, 0,
                                  &ucBoardModel,
                                  sizeof(DWORD) , &dwBytes,
                                  0);
#elif defined(OS_UNIX)
        bResult = DeviceIoControl(hDevice,
                                  IOCTL_HwGetBoardModel, NULL, 0,
                                  &ucBoardModel,
                                  sizeof(UCHAR) , &dwBytes,
                                  nIndex);
#endif

        if (!bResult)
        {
#ifdef OS_MSWIN
            wsprintf(lpErrMsg, "错误！无法读取PCI卡型号。");
#elif defined(OS_UNIX)
            wsprintf(lpErrMsg, "BoardModel read error");
#endif
            return -1;
        }

        dwBoardModel = ucBoardModel;

        FillBoardModel(ucBoardModel, pTempModel);

#ifdef OS_MSWIN
        bResult = DeviceIoControl(hDevice,
                                  IOCTL_HwGetSerialNum, NULL, 0,
                                  &dwSerialNumber,
                                  sizeof(DWORD) , &dwBytes, 0);
#elif defined(OS_UNIX)
        bResult = DeviceIoControl(hDevice,
                                  IOCTL_HwGetSerialNum, NULL, 0,
                                  &dwSerialNumber,
                                  sizeof(DWORD) , &dwBytes, nIndex);

#endif

        CloseHandle(hDevice);
    }

    return 1;
}

//add by wangjiang for 4.0 2003.4.24----end

BOOL ReadReg()
{
    DWORD dwSerialNumber = 0;
    DWORD dwIndex = 0;
    int  nBId = 0;

    Cfg.nTotalBoards = 0;
    Cfg.nMaxAppCh = 0;
// for (int nSlot=0; nSlot<10; nSlot++)//modified by cxq for TotalBoard, 2007.03.01

    for (int nSlot = 0; nSlot < 20; nSlot++)
    {
        char pTempModel[200];
        DWORD dwBoardType;
        DWORD dwRet = ReadSerialNoFromBoard(nSlot, pTempModel, dwSerialNumber , dwBoardType, lpErrMsg);

        if (dwRet == 0)
            continue;
        else if (dwRet == -1)
            return FALSE;


        Cfg.nTotalBoards ++;

        lstrcpy(Cfg.pszModel[nBId] , pTempModel);

        Cfg.dwSerialNumber[nBId] = dwSerialNumber;

        nBId++;

    }

    if (nBId == 0)
    {
        //wsprintf(lpErrMsg, "错误！找不到PCI系列语音卡，请确定卡是否已正确安装。"); //masked by lgj for 24DST Release, 2007.01.15
        wsprintf(lpErrMsg, "Error!Can't find PCI Voice Card,Please Check whether the Card really be installed.");//added by lgj for 24DST Release, 2007.01.15
        return FALSE;
    }

    Cfg.nSysIntNo = 3; //default sys int no;

    Cfg.dwSysPcmNo = 1; //default PCM No;

    return TRUE;
}

int  WINAPI GetTotalPciBoard(int * pTotalBoards)
{
    if (pTotalBoards == NULL)
    {
        wsprintf(lpErrMsg, "Invalid parameter: pTotalBoads");
        return -1;
    }

    *pTotalBoards = Cfg.nTotalBoards;

    return 0;
}

int  WINAPI GetPciBoardModel(int nBId, LPSTR lpBoardModel)
{
    if (nBId < 0 || nBId >= Cfg.nTotalBoards)
    {
        wsprintf(lpErrMsg, "nBId : %d illegeal", nBId);
        return -1;
    }
    else if (lpBoardModel == NULL)
    {
        wsprintf(lpErrMsg, "Invalid parameter : lpBoardModel");
        return -1;
    }

    lstrcpy(lpBoardModel, Cfg.pszModel[nBId]);

    return 0;
}

// int  WINAPI GetPciBoardSerailNo(int nBId, DWORD *pSeraiNo)
// {
//     if (nBId < 0 || nBId > Cfg.nTotalBoards)
//     {
//         wsprintf(lpErrMsg, "nBId : %d illegeal", nBId);
//         return -1;
//     }
//     else if (pSeraiNo == NULL)
//     {
//         wsprintf(lpErrMsg, "Invalid parameter : lpBoardModel");
//         return -1;
//     }
//     
//     *pSeraiNo = Cfg.dwSerialNumber[nBId];
//     
//     return 0;
// }
 
//add by ayr for get the serial number of the board
int  WINAPI GetPciBoardSerialNo(int nBId, DWORD *pSeraiNo)
{
    if (nBId < 0 || nBId >= Cfg.nTotalBoards)
    {
        wsprintf(lpErrMsg, "nBId : %d illegeal", nBId);
        return -1;
    }
    else if (pSeraiNo == NULL)
    {
        wsprintf(lpErrMsg, "Invalid parameter : lpBoardModel");
        return -1;
    }

    *pSeraiNo = Cfg.dwSerialNumber[nBId];

    return 0;
}

int WINAPI ReloadPciBoardInfo()
{
    memset(&Cfg, 0, sizeof(SYS_CONFIG)); //added by lgj for 24DST Release, 2007.01.15
    if (ReadReg())
        return 0;
    else
        return -1;
}
# Microsoft Developer Studio Project File - Name="HwDll_PCI" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=HwDll_PCI - Win32 AMD64 CHK
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "HwDll.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "HwDll.mak" CFG="HwDll_PCI - Win32 AMD64 CHK"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "HwDll_PCI - Win32 AMD64 CHK" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "HwDll_PCI - Win32 AMD64 FRE" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "HwDll_PCI - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "HwDll_PCI - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/HWDLL", BAAAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "HwDll_PCI - Win32 AMD64 CHK"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "HwDll__AMD64_CHK"
# PROP BASE Intermediate_Dir "HwDll__AMD64_CHK"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "HwDll__AMD64_CHK"
# PROP Intermediate_Dir "HwDll__AMD64_CHK"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /GX /Zi /I "../../common" /I "../" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /D "_AMD64_" /D "AMD64" /FR /YX /FD /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib Nafxcwd.lib Libcmtd.lib bufferoverflowu.lib /nologo /base:"0x66100000" /dll /pdb:"../../../Output/Build/PDB/ShdPci_dll.pdb" /map /debug /machine:IX86 /out:"../../../Output/Build/Output/x64/ShdPci.dll" /implib:"../../Output/Build/Output/ShdPci.lib" /pdbtype:sept /machine:amd64 /mapinfo:lines
# SUBTRACT LINK32 /pdb:none

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 AMD64 FRE"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "HwDll__AMD64_FRE"
# PROP BASE Intermediate_Dir "HwDll__AMD64_FRE"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "HwDll__AMD64_FRE"
# PROP Intermediate_Dir "HwDll__AMD64_FRE"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W4 /Zi /I "../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /D "_AMD64_" /D "AMD64" /FR" Release/" /FD /EHsc /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib Nafxcw.lib Libcmt.lib bufferoverflowu.lib /nologo /base:"0x66100000" /dll /pdb:"../../../Output/Build/PDB/x64/ShdPci_dll.pdb" /map:"../../../Output/Build/MAP/x64/ShdPci.map" /debug /machine:IX86 /out:"../../../Output/Build/Output/x64/ShdPci.dll" /implib:"../../../Output/Build/Output/x64/ShdPci.lib" /machine:amd64 /mapinfo:lines /OPT:REF
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\x64\ShdPci_dll.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W4 /GX /Zi /I "../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /FR" Release/" /YX /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /base:"0x66100000" /dll /pdb:"../../../Output/Build/PDB/ShdPci_dll.pdb" /map:"../../../Output/Build/MAP/ShdPci.map" /debug /machine:I386 /out:"../../../Output/Build/Output/ShdPci.dll" /mapinfo:lines /OPT:REF
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\ShdPci_dll.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /GX /Zi /I "../../common" /I "../" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "HWDLL_EXPORTS" /FR /YX /FD /GZ /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /base:"0x66100000" /dll /incremental:no /pdb:"../../../Output/Build/PDB/ShdPci_dll.pdb" /map /debug /machine:I386 /def:".\HwDll.DEF" /out:"../../../Output/BUILD/Output/ShdPci.dll" /implib:"../../Output/Build/Output/ShdPci.lib" /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\ShdPci_dll.pdb
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "HwDll_PCI - Win32 AMD64 CHK"
# Name "HwDll_PCI - Win32 AMD64 FRE"
# Name "HwDll_PCI - Win32 Release"
# Name "HwDll_PCI - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\AuthManager.c
# End Source File
# Begin Source File

SOURCE=./HwDLL.c
# End Source File
# Begin Source File

SOURCE=.\HwDll.DEF

!IF  "$(CFG)" == "HwDll_PCI - Win32 AMD64 CHK"

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 AMD64 FRE"

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 Release"

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 Debug"

# PROP Exclude_From_Build 1

!ENDIF 

# End Source File
# Begin Source File

SOURCE=..\..\kernel\voip_537\common\common\md5.c
# End Source File
# Begin Source File

SOURCE=..\..\common\mcmmn\mDST.c
# End Source File
# Begin Source File

SOURCE=..\..\common\mcmmn\mFIFO.c
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\hasp_api.h
# End Source File
# Begin Source File

SOURCE=.\HwDLL.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\hwdll.rc
# End Source File
# Begin Source File

SOURCE=..\..\..\output\BUILD\Output\ModRc2.exe

!IF  "$(CFG)" == "HwDll_PCI - Win32 AMD64 CHK"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=ShdPci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe hwdll.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 AMD64 FRE"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=ShdPci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe hwdll.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 Release"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=ShdPci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe hwdll.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "HwDll_PCI - Win32 Debug"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=ShdPci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe hwdll.rc

# End Custom Build

!ENDIF 

# End Source File
# End Group
# End Target
# End Project

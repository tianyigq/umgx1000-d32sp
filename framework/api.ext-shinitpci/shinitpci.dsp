# Microsoft Developer Studio Project File - Name="shinitpci" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=shinitpci - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "shinitpci.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "shinitpci.mak" CFG="shinitpci - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "shinitpci - Win32 AMD64 FRE" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "shinitpci - Win32 AMD64 CHK" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "shinitpci - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "shinitpci - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/ShInitPci", IOEAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "shinitpci - Win32 AMD64 FRE"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "shinitpci__AMD64_FRE"
# PROP Intermediate_Dir "shinitpci__AMD64_FRE"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W4 /Zi /I "../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /D "_AMD64_" /D "AMD64" /FR /FD /EHsc /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib Nafxcw.lib Libcmt.lib bufferoverflowu.lib /nologo /dll /pdb:"../../../Output/Build/PDB/x64/shinitpci.pdb" /map:"../../../Output/Build/MAP/x64/shinitpci.map" /debug /machine:IX86 /def:".\shinitpci.def" /out:"../../../Output/Build/Output/x64/shinitpci.dll" /implib:"../../../Output/Build/Output/x64/shinitpci.lib" /machine:amd64
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\x64\shinitpci.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "shinitpci - Win32 AMD64 CHK"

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
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /Zi /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /D "_AMD64_" /D "AMD64" /FR /YX /FD /EHsc /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib Nafxcwd.lib Libcmtd.lib bufferoverflowu.lib /nologo /dll /pdb:"../../../Output/Build/PDB/shinitpci.pdb" /debug /machine:IX86 /out:"../../../Output/Build/Output/x64/shinitpci.dll" /pdbtype:sept /machine:amd64
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\shinitpci.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "shinitpci - Win32 Release"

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
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W4 /GX /Zi /I "../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /FR /YX /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /pdb:"../../../Output/Build/PDB/shinitpci.pdb" /map:"../../../Output/Build/MAP/shinitpci.map" /debug /machine:I386 /def:".\shinitpci.def" /out:"../../../Output/Build/Output/shinitpci.dll" /implib:"../../../Output/Build/Output/shinitpci.lib"
# SUBTRACT LINK32 /pdb:none
# Begin Custom Build
TargetPath=\trunk1\Output\Build\Output\shinitpci.dll
InputPath=\trunk1\Output\Build\Output\shinitpci.dll
SOURCE="$(InputPath)"

"$(TargetPath)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	notepad

# End Custom Build
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\shinitpci.pdb
PostBuild_Cmds=copy ShInitPci.h ..\..\..\interface
# End Special Build Tool

!ELSEIF  "$(CFG)" == "shinitpci - Win32 Debug"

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
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /GX /Zi /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHINITPCI_EXPORTS" /FR /YX /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /pdb:"../../../Output/Build/PDB/shinitpci.pdb" /debug /machine:I386 /pdbtype:sept
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\shinitpci.pdb
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "shinitpci - Win32 AMD64 FRE"
# Name "shinitpci - Win32 AMD64 CHK"
# Name "shinitpci - Win32 Release"
# Name "shinitpci - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\shinitpci.cpp
# End Source File
# Begin Source File

SOURCE=.\shinitpci.def

!IF  "$(CFG)" == "shinitpci - Win32 AMD64 FRE"

# PROP Exclude_From_Build 1

!ELSEIF  "$(CFG)" == "shinitpci - Win32 AMD64 CHK"

!ELSEIF  "$(CFG)" == "shinitpci - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF  "$(CFG)" == "shinitpci - Win32 Debug"

!ENDIF 

# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\Ioctlcmd.h
# End Source File
# Begin Source File

SOURCE=.\shinitpci.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=..\..\..\output\BUILD\Output\ModRc2.exe

!IF  "$(CFG)" == "shinitpci - Win32 AMD64 FRE"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=shinitpci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shinitpci.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "shinitpci - Win32 AMD64 CHK"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=shinitpci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shinitpci.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "shinitpci - Win32 Release"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=shinitpci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shinitpci.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "shinitpci - Win32 Debug"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=shinitpci
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shinitpci.rc

# End Custom Build

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\shinitpci.rc
# End Source File
# End Group
# End Target
# End Project

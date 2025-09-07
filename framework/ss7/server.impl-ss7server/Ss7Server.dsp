# Microsoft Developer Studio Project File - Name="Ss7Server" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=Ss7Server - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Ss7Server.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Ss7Server.mak" CFG="Ss7Server - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Ss7Server - Win32 AMD64 FRE" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Ss7Server - Win32 AMD64 CHK" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Ss7Server - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Ss7Server - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/SHP_A3", NPAAAAAA"
# PROP Scc_LocalPath "..\..\shp_a3"
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Ss7Server - Win32 AMD64 FRE"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Ss7S__AMD64_FRE"
# PROP Intermediate_Dir "Ss7S__AMD64_FRE"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W4 /Zi /I "../../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /D "_AMD64_" /D "AMD64" /FR /FD /EHsc /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:IX86 /machine:amd64
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib Nafxcw.lib Libcmt.lib bufferoverflowu.lib /nologo /base:"0x66a00000" /dll /incremental:yes /pdb:"../../../../Output/Build/PDB/x64/Ss7Server.pdb" /map:"../../../../Output/Build/MAP/x64/Ss7Server.map" /debug /machine:IX86 /def:".\Ss7Server.def" /out:"../../../../Output/Build/Output/x64/Ss7Server.dll" /implib:"../../../../Output/Build/Output/x64/Ss7Server.lib" /machine:amd64 /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\..\Output\Build\PDB\x64\Ss7Server.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 AMD64 CHK"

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
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /D "_AMD64_" /D "AMD64" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MTd /W4 /Gm /GX /Zi /I "../../../common" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "_AMD64_" /D "AMD64" /FR /FD /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /fo"SS7Server.res" /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:IX86 /pdbtype:sept /machine:amd64
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib Nafxcwd.lib Libcmtd.lib bufferoverflowu.lib /nologo /dll /pdb:"../../../Output/Build/PDB/Ss7Server.pdb" /debug /machine:IX86 /out:"../../../../Output/Build/Output/x64/Ss7Server.dll" /pdbtype:sept /machine:amd64
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\Ss7Server.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 Release"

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
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /D "_AMD64_" /D "AMD64" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W4 /GX /Zi /I "../../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /Fr /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:IX86 /machine:amd64
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib /nologo /base:"0x66a00000" /dll /incremental:yes /pdb:"../../../../Output/Build/PDB/Ss7Server.pdb" /map:"../../../../Output/Build/MAP/Ss7Server.map" /debug /machine:I386 /def:".\Ss7Server.def" /out:"../../../../Output/Build/Output/Ss7Server.dll" /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\..\Output\Build\PDB\Ss7Server.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 Debug"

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
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MT /W4 /GX /Zi /I "../../../common" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SS7SERVER_EXPORTS" /Fr"Release/" /Fo"Release/" /Fd"Release/" /FD /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /fo"SS7Server.res" /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib /nologo /dll /pdb:"../../../Output/Build/PDB/Ss7Server.pdb" /debug /machine:I386 /out:"../../../../Output/Build/Output/Ss7Server.dll" /pdbtype:sept
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\Ss7Server.pdb
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "Ss7Server - Win32 AMD64 FRE"
# Name "Ss7Server - Win32 AMD64 CHK"
# Name "Ss7Server - Win32 Release"
# Name "Ss7Server - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\MsuQueue.cpp
# End Source File
# Begin Source File

SOURCE=.\Ss7Server.cpp
# End Source File
# Begin Source File

SOURCE=.\Ss7Server.def

!IF  "$(CFG)" == "Ss7Server - Win32 AMD64 FRE"

# PROP Exclude_From_Build 1

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 AMD64 CHK"

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 Release"

# PROP Exclude_From_Build 1

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 Debug"

!ENDIF 

# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\MmfServer.h
# End Source File
# Begin Source File

SOURCE=.\MsuQueue.h
# End Source File
# Begin Source File

SOURCE=.\Mtp3.h
# End Source File
# Begin Source File

SOURCE=.\Ss7Msu.h
# End Source File
# Begin Source File

SOURCE=.\SS7Server.h
# End Source File
# Begin Source File

SOURCE=.\TcpIp.h
# End Source File
# Begin Source File

SOURCE=.\TcpServer.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=..\..\..\..\output\BUILD\Output\ModRc2.exe

!IF  "$(CFG)" == "Ss7Server - Win32 AMD64 FRE"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=Ss7Server
InputPath=..\..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\..\output\BUILD\Output\ModRc2.exe ss7server.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 AMD64 CHK"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=Ss7Server
InputPath=..\..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\..\output\BUILD\Output\ModRc2.exe ss7server.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 Release"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=Ss7Server
InputPath=..\..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\..\output\BUILD\Output\ModRc2.exe ss7server.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "Ss7Server - Win32 Debug"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=Ss7Server
InputPath=..\..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\..\output\BUILD\Output\ModRc2.exe ss7server.rc

# End Custom Build

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\SS7Server.rc
# End Source File
# End Group
# End Target
# End Project

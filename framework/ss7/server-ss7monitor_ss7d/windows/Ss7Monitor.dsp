# Microsoft Developer Studio Project File - Name="Ss7Monitor" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Application" 0x0101

CFG=Ss7Monitor - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Ss7Monitor.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Ss7Monitor.mak" CFG="Ss7Monitor - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Ss7Monitor - Win32 AMD64 FRE" (based on "Win32 (x86) Application")
!MESSAGE "Ss7Monitor - Win32 AMD64 CHK" (based on "Win32 (x86) Application")
!MESSAGE "Ss7Monitor - Win32 Release" (based on "Win32 (x86) Application")
!MESSAGE "Ss7Monitor - Win32 Debug" (based on "Win32 (x86) Application")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/SHP_A3", NPAAAAAA"
# PROP Scc_LocalPath "..\..\shp_a3"
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Ss7Monitor - Win32 AMD64 FRE"

# PROP BASE Use_MFC 5
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W4 /Zi /I "../../../../common" /I "../../../../framework\ss7\server.impl-ss7server" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_AMD64_" /D "AMD64" /FR /Yu"stdafx.h" /FD /EHsc /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /machine:I386
# ADD LINK32 Nafxcw.lib Libcmt.lib bufferoverflowu.lib Version.lib /nologo /subsystem:windows /incremental:yes /pdb:"../../../../../Output/Build/PDB/x64/Ss7Monitor.pdb" /map:"../../../../../Output/Build/MAP/x64/Ss7Monitor.map" /debug /machine:IX86 /out:"../../../../../Output/Build/Output/x64/Ss7Monitor.exe" /machine:AMD64 /machine:amd64 /machine:amd64
# SUBTRACT LINK32 /pdb:none

!ELSEIF  "$(CFG)" == "Ss7Monitor - Win32 AMD64 CHK"

# PROP BASE Use_MFC 5
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /Zi /I "../../../../common" /I "../../../../framework\ss7\server.impl-ss7server" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_AMD64_" /D "AMD64" /FR /Yu"stdafx.h" /FD /EHsc /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 Nafxcwd.lib Libcmtd.lib bufferoverflowu.lib /nologo /subsystem:windows /debug /machine:IX86 /out:"../../../Output/Build/Output/x64/Ss7Monitor.exe" /pdbtype:sept /machine:amd64
# SUBTRACT LINK32 /pdb:none

!ELSEIF  "$(CFG)" == "Ss7Monitor - Win32 Release"

# PROP BASE Use_MFC 5
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /Yu"stdafx.h" /FD /c
# ADD CPP /nologo /MT /W4 /GX /Zi /I "../../../../common" /I "../../../../framework\ss7\server.impl-ss7server" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /FR /Yu"stdafx.h" /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /machine:I386
# ADD LINK32 Version.lib /nologo /subsystem:windows /incremental:yes /pdb:"../../../../../Output/Build/PDB/Ss7Monitor.pdb" /map:"../../../../../Output/Build/MAP/Ss7Monitor.map" /debug /machine:I386 /out:"../../../../../Output/Build/Output/Ss7Monitor.exe"
# SUBTRACT LINK32 /pdb:none

!ELSEIF  "$(CFG)" == "Ss7Monitor - Win32 Debug"

# PROP BASE Use_MFC 5
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 5
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /Yu"stdafx.h" /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /GX /ZI /I "../../../../common" /I "../../../../framework\ss7\server.impl-ss7server" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /FR /Yu"stdafx.h" /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 /nologo /subsystem:windows /debug /machine:I386 /pdbtype:sept
# ADD LINK32 /nologo /subsystem:windows /debug /machine:I386 /out:"C:\ShCti\Ss7Monitor.exe" /pdbtype:sept

!ENDIF 

# Begin Target

# Name "Ss7Monitor - Win32 AMD64 FRE"
# Name "Ss7Monitor - Win32 AMD64 CHK"
# Name "Ss7Monitor - Win32 Release"
# Name "Ss7Monitor - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\EnglishEditionLab.cpp
# End Source File
# Begin Source File

SOURCE=.\Ss7Monitor.cpp
# End Source File
# Begin Source File

SOURCE=.\Ss7Monitor.rc
# End Source File
# Begin Source File

SOURCE=.\Ss7MonitorDlg.cpp
# End Source File
# Begin Source File

SOURCE=.\StdAfx.cpp
# ADD CPP /Yc"stdafx.h"
# End Source File
# Begin Source File

SOURCE=.\Watchdog.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\EnglishEditionLab.h
# End Source File
# Begin Source File

SOURCE=.\ioctl.h
# End Source File
# Begin Source File

SOURCE=..\..\..\..\..\Common\SS7\ISUP.H
# End Source File
# Begin Source File

SOURCE=.\Ss7Monitor.h
# End Source File
# Begin Source File

SOURCE=.\Ss7MonitorDlg.h
# End Source File
# Begin Source File

SOURCE=.\Ss7ServerApi.h
# End Source File
# Begin Source File

SOURCE=.\StdAfx.h
# End Source File
# Begin Source File

SOURCE=.\Watchdog.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\res\MTP3Ok.ico
# End Source File
# Begin Source File

SOURCE=.\res\Mtp3S0.ico
# End Source File
# Begin Source File

SOURCE=.\res\Mtp3S1.ico
# End Source File
# Begin Source File

SOURCE=.\res\Ss7Monitor.ico
# End Source File
# Begin Source File

SOURCE=.\res\Ss7Monitor.rc2
# End Source File
# End Group
# Begin Source File

SOURCE=.\res\Ss7Monitor.exe.manifest
# End Source File
# End Target
# End Project

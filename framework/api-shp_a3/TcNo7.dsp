# Microsoft Developer Studio Project File - Name="TcNo7" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=TcNo7 - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "TcNo7.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "TcNo7.mak" CFG="TcNo7 - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "TcNo7 - Win32 AMD64 FRE" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "TcNo7 - Win32 AMD64 CHK" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "TcNo7 - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "TcNo7 - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/SHP_A3", NPAAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "TcNo7 - Win32 AMD64 FRE"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "TcNo7__AMD64_FRE"
# PROP Intermediate_Dir "TcNo7__AMD64_FRE"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W4 /Zi /I "../../" /I "$(2003SDK)/include" /I "../../common" /D "NDEBUG" /D "WIN32" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /D "SHP_A3_TRACE" /D "_AMD64_" /D "AMD64" /FAcs /FR /FD /EHsc /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo /o"debug/TcNo7.bsc"
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib Libcmt.lib bufferoverflowu.lib /nologo /base:"0x66300000" /dll /incremental:yes /pdb:"../../../Output/Build/PDB/x64/UserNo7.pdb" /map:"../../../Output/BUILD/MAP/x64/UserNo7.map" /debug /machine:IX86 /def:".\TcNo7.def" /out:"../../../Output/BUILD/Output/x64/UserNo7.dll" /implib:"../../../Output/BUILD/Output/x64/UserNo7.lib" /machine:amd64 /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\x64\UserNo7.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "TcNo7 - Win32 AMD64 CHK"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /Zi /I "../../" /I "$(2003SDK)/include" /I "../../common" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /D "SHP_A3_TRACE" /D "_AMD64_" /D "AMD64" /FR /FD /EHsc /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib Nafxcwd.lib Libcmtd.lib bufferoverflowu.lib /nologo /base:"0x66300000" /dll /pdb:"../../../Output/Build/PDB/UserNo7.pdb" /map /debug /machine:IX86 /def:".\TcNo7.def" /out:"../../../Output/BUILD/Output/x64/UserNo7.dll" /pdbtype:sept /machine:amd64 /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\UserNo7.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "TcNo7 - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "no7release"
# PROP Intermediate_Dir "no7release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W4 /GX /Zi /I "../../" /I "$(2003SDK)/include" /I "../../common" /D "NDEBUG" /D "WIN32" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /D "SHP_A3_TRACE" /FAcs /FR /YX /FD /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo /o"debug/TcNo7.bsc"
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib /nologo /base:"0x66300000" /dll /incremental:yes /pdb:"../../../Output/Build/PDB/UserNo7.pdb" /map:"../../../Output/BUILD/MAP/UserNo7.map" /debug /machine:I386 /def:".\TcNo7.def" /out:"../../../Output/BUILD/Output/UserNo7.dll" /implib:"../../../Output/BUILD/Output/UserNo7.lib" /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\UserNo7.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "TcNo7 - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "debug"
# PROP Intermediate_Dir "Debug"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W4 /Gm /GX /Zi /D "_DEBUG" /D "WIN32" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "TcNo7_EXPORTS" /D "SHP_A3_TRACE" /FR /YX /FD /GZ /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib /nologo /base:"0x66300000" /dll /pdb:"../../../Output/Build/PDB/UserNo7.pdb" /map /debug /machine:I386 /def:".\TcNo7.def" /out:"Debug/UserNo7.dll" /pdbtype:sept /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\UserNo7.pdb
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "TcNo7 - Win32 AMD64 FRE"
# Name "TcNo7 - Win32 AMD64 CHK"
# Name "TcNo7 - Win32 Release"
# Name "TcNo7 - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\Isup.cpp
# End Source File
# Begin Source File

SOURCE=.\Isup_pack.cpp
# End Source File
# Begin Source File

SOURCE=.\Isup_pcm.cpp
# End Source File
# Begin Source File

SOURCE=.\Isup_Unpack.cpp
# End Source File
# Begin Source File

SOURCE=..\..\common\mcmmn\mFIFO.c
# End Source File
# Begin Source File

SOURCE="..\ss7\server.impl-ss7server\MsuQueue.cpp"
# End Source File
# Begin Source File

SOURCE=.\Ss7Client.cpp
# End Source File
# Begin Source File

SOURCE=.\TcNo7.def
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\TcNo7_pcm.cpp
# End Source File
# Begin Source File

SOURCE=.\Tcno7_shssm.cpp
# End Source File
# Begin Source File

SOURCE=.\TcNo7_ssmapi.cpp
# End Source File
# Begin Source File

SOURCE=.\Tup.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\AutoBuild.h
# End Source File
# Begin Source File

SOURCE=.\ISUP.H
# End Source File
# Begin Source File

SOURCE=.\Isup_pack.h
# End Source File
# Begin Source File

SOURCE=.\Isup_pcm.h
# End Source File
# Begin Source File

SOURCE=.\Isup_Unpack.h
# End Source File
# Begin Source File

SOURCE=..\MCMMN\mCONST.h
# End Source File
# Begin Source File

SOURCE=..\MCMMN\mFIFO.h
# End Source File
# Begin Source File

SOURCE=.\PCM.h
# End Source File
# Begin Source File

SOURCE=.\shpa3api.h
# End Source File
# Begin Source File

SOURCE=.\ShSsm.h
# End Source File
# Begin Source File

SOURCE=.\Ss7Clnt.h
# End Source File
# Begin Source File

SOURCE=..\MCMMN\Ss7Msu.h
# End Source File
# Begin Source File

SOURCE=.\tcpclient.h
# End Source File
# Begin Source File

SOURCE=.\TUP.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\TcNo7.rc
# End Source File
# End Group
# End Target
# End Project

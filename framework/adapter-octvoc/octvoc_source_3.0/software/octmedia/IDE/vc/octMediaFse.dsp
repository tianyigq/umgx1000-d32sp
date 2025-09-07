# Microsoft Developer Studio Project File - Name="octMediaFse" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Static Library" 0x0104

CFG=octMediaFse - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "octMediaFse.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "octMediaFse.mak" CFG="octMediaFse - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "octMediaFse - Win32 Release" (based on "Win32 (x86) Static Library")
!MESSAGE "octMediaFse - Win32 Debug" (based on "Win32 (x86) Static Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""
# PROP Scc_LocalPath ""
CPP=cl.exe
RSC=rc.exe

!IF  "$(CFG)" == "octMediaFse - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Release"
# PROP Intermediate_Dir "Release"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX /FD /c
# ADD CPP /nologo /MD /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_MBCS" /D "_LIB" /YX /FD /c
# ADD BASE RSC /l 0x409 /d "NDEBUG"
# ADD RSC /l 0x409 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo
# Begin Special Build Tool
SOURCE="$(InputPath)"
PostBuild_Cmds=copy Release\octmediafse.lib ..\..\..\lib
# End Special Build Tool

!ELSEIF  "$(CFG)" == "octMediaFse - Win32 Debug"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Debug"
# PROP BASE Intermediate_Dir "Debug"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Debug"
# PROP Intermediate_Dir "Debug"
# PROP Target_Dir ""
# ADD BASE CPP /nologo /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_MBCS" /D "_LIB" /YX /FD /GZ /c
# ADD CPP /nologo /MD /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_MBCS" /D "_LIB" /D "_CRT_SECURE_NO_WARNINGS" /D "_CRT_NONSTDC_NO_DEPRECATE" /YX /FD /GZ /c
# ADD BASE RSC /l 0x409 /d "_DEBUG"
# ADD RSC /l 0x409 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LIB32=link.exe -lib
# ADD BASE LIB32 /nologo
# ADD LIB32 /nologo /out:"Debug\octMediaFsed.lib"
# Begin Special Build Tool
SOURCE="$(InputPath)"
PostBuild_Cmds=copy Debug\octmediafsed.lib ..\..\..\lib
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "octMediaFse - Win32 Release"
# Name "octMediaFse - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=..\..\source\CircBuffer.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\FileIoBuffer.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\LogService.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStream.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamEngine.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamFileParser.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamFileParserRgb.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamFileParserRiff.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamFileParserYuv.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamPacket.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamPacketAudio.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamPacketRgb.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamPacketVideo.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamPacketYuv.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamPlayer.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\MediaStreamRecorder.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\OctMediaFseFunctionAPI.cpp
# End Source File
# Begin Source File

SOURCE=..\..\source\TrackBuffer.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=..\..\include\octmedia_base.h
# End Source File
# Begin Source File

SOURCE=..\..\include\fse\octmedia_fse_api.h
# End Source File
# Begin Source File

SOURCE=..\..\include\fse\octmedia_fse_default.h
# End Source File
# Begin Source File

SOURCE=..\..\include\octmedia_fse_function.h
# End Source File
# Begin Source File

SOURCE=..\..\include\fse\octmedia_fse_id.h
# End Source File
# Begin Source File

SOURCE=..\..\include\fse\octmedia_fse_rc.h
# End Source File
# Begin Source File

SOURCE=..\..\include\fse\octmedia_fse_version.h
# End Source File
# Begin Source File

SOURCE=..\..\include\octmedia_rc2string.h
# End Source File
# End Group
# Begin Group "_include"

# PROP Default_Filter "*.h"
# Begin Source File

SOURCE=..\..\_include\_CircBuffer.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_FileIoBuffer.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_LogService.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStream.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamEngine.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamFileParser.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamFileParserRgb.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamFileParserRiff.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamFileParserYuv.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamPacket.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamPacketAudio.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamPacketRgb.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamPacketVideo.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamPacketYuv.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamPlayer.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamRecorder.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_MediaStreamRemote.h
# End Source File
# Begin Source File

SOURCE=..\..\_include\_TrackBuffer.h
# End Source File
# End Group
# Begin Group "porting"

# PROP Default_Filter ""
# Begin Group "_inc"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\porting\MediaOs.h
# End Source File
# End Group
# Begin Group "src"

# PROP Default_Filter ""
# Begin Source File

SOURCE=..\..\porting\win32\source\MediaOs.cpp
# End Source File
# End Group
# End Group
# End Target
# End Project

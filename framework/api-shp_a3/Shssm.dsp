# Microsoft Developer Studio Project File - Name="Shssm" - Package Owner=<4>
# Microsoft Developer Studio Generated Build File, Format Version 6.00
# ** DO NOT EDIT **

# TARGTYPE "Win32 (x86) Dynamic-Link Library" 0x0102

CFG=Shssm - Win32 Debug
!MESSAGE This is not a valid makefile. To build this project using NMAKE,
!MESSAGE use the Export Makefile command and run
!MESSAGE 
!MESSAGE NMAKE /f "Shssm.mak".
!MESSAGE 
!MESSAGE You can specify a configuration when running NMAKE
!MESSAGE by defining the macro CFG on the command line. For example:
!MESSAGE 
!MESSAGE NMAKE /f "Shssm.mak" CFG="Shssm - Win32 Debug"
!MESSAGE 
!MESSAGE Possible choices for configuration are:
!MESSAGE 
!MESSAGE "Shssm - Win32 AMD64 FRE" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Shssm - Win32 AMD64 CHK" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Shssm - Win32 Release" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE "Shssm - Win32 Debug" (based on "Win32 (x86) Dynamic-Link Library")
!MESSAGE 

# Begin Project
# PROP AllowPerConfigDependencies 0
# PROP Scc_ProjName ""$/SHP_A3", NPAAAAAA"
# PROP Scc_LocalPath "."
CPP=cl.exe
MTL=midl.exe
RSC=rc.exe

!IF  "$(CFG)" == "Shssm - Win32 AMD64 FRE"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Shssm__AMD64_FRE"
# PROP BASE Intermediate_Dir "Shssm__AMD64_FRE"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "Shssm__AMD64_FRE"
# PROP Intermediate_Dir "Shssm__AMD64_FRE"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /Zi /I "../../" /I "../../common" /D "OS_MSWIN" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /D "SHP_A3_TRACE" /D "_WSPIAPI_COUNTOF" /D "_AMD64_" /D "AMD64" /FAcs /FR /FD /EHsc /c
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo /o"debug/Shssm.bsc"
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 winmm.lib version.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib version.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib version.lib ws2_32.lib Libcmt.lib bufferoverflowu.lib dbghelp.lib /nologo /base:"0x66300000" /version:4.3 /dll /pdb:"../../../Output/Build/PDB/x64/SHP_A3.pdb" /map:"../../../Output/Build/MAP/x64/SHP_A3.map" /debug /machine:IX86 /def:".\ShSsm.def" /out:"../../../Output/Build/Output/x64/SHP_A3.dll" /implib:"../../../Output/Build/Output/x64/SHP_A3.lib" /machine:amd64 /mapinfo:lines /OPT:REF /mapinfo:lines /OPT:REF /mapinfo:lines /OPT:REF
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\x64\SHP_A3.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Shssm - Win32 AMD64 CHK"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 1
# PROP BASE Output_Dir "Shssm__AMD64_CHK"
# PROP BASE Intermediate_Dir "Shssm__AMD64_CHK"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 1
# PROP Output_Dir "Shssm__AMD64_CHK"
# PROP Intermediate_Dir "Shssm__AMD64_CHK"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /Zi /I "../../" /I "$(2003SDK)/include" /I "../../common" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /D "SHP_A3_TRACE" /D "_WSPIAPI_COUNTOF" /D "ENABLE_TRACE" /D "_AMD64_" /D "AMD64" /FR /FD /c
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 winmm.lib version.lib ws2_32.lib msacm32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib Nafxcwd.lib Libcmtd.lib bufferoverflowu.lib dbghelp.lib /nologo /base:"0x66300000" /dll /pdb:"../../../Output/Build/PDB/SHP_A3.pdb" /map /debug /machine:IX86 /def:".\ShSsm.def" /out:"../../../Output/Build/Output/x64/SHP_A3.dll" /implib:"../../../Output/Build/Output/x64/SHP_A3.lib" /libpath:"$(2003SDK)/lib" /machine:amd64 /mapinfo:lines /mapinfo:lines /mapinfo:lines
# SUBTRACT LINK32 /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\SHP_A3.pdb
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Shssm - Win32 Release"

# PROP BASE Use_MFC 0
# PROP BASE Use_Debug_Libraries 0
# PROP BASE Output_Dir "Release"
# PROP BASE Intermediate_Dir "Release"
# PROP BASE Target_Dir ""
# PROP Use_MFC 0
# PROP Use_Debug_Libraries 0
# PROP Output_Dir "a3release"
# PROP Intermediate_Dir "a3release"
# PROP Ignore_Export_Lib 0
# PROP Target_Dir ""
LIB32=link.exe -lib
# ADD BASE CPP /nologo /MT /W3 /GX /O2 /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /YX /FD /c
# ADD CPP /nologo /MT /W3 /GX /Zi /I "../../" /I "$(2003SDK)/include" /I "../../common" /D "OS_MSWIN" /D "WIN32" /D "NDEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /D "SHP_A3_TRACE" /D "_WSPIAPI_COUNTOF" /FAcs /FR /FD /c
# SUBTRACT CPP /YX
# ADD BASE MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "NDEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "NDEBUG"
# ADD RSC /l 0x804 /d "NDEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo /o"debug/Shssm.bsc"
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /machine:I386
# ADD LINK32 winmm.lib version.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib version.lib ws2_32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winmm.lib version.lib ws2_32.lib dbghelp.lib /nologo /base:"0x66300000" /version:4.3 /dll /pdb:"../../../Output/Build/PDB/SHP_A3.pdb" /map:"../../../Output/Build/MAP/SHP_A3.map" /debug /machine:I386 /def:".\ShSsm.def" /out:"../../../Output/BUILD/Output/SHP_A3.dll" /implib:"../../../Output/Build/Output/SHP_A3.lib" /libpath:"$(2003SDK)/lib" /mapinfo:lines /OPT:REF /mapinfo:lines /OPT:REF /mapinfo:lines /OPT:REF
# SUBTRACT LINK32 /profile /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\SHP_A3.pdb
PostBuild_Cmds=copy shpa3api.h ..\..\..\interface
# End Special Build Tool

!ELSEIF  "$(CFG)" == "Shssm - Win32 Debug"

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
# ADD BASE CPP /nologo /MTd /W3 /Gm /GX /ZI /Od /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /YX /FD /GZ /c
# ADD CPP /nologo /MTd /W3 /Gm /GX /Zi /I "../../" /I "$(2003SDK)/include" /I "../../common" /D "OS_MSWIN" /D "WIN32" /D "_DEBUG" /D "_WINDOWS" /D "_MBCS" /D "_USRDLL" /D "SHSSM_EXPORTS" /D "SHP_A3_TRACE" /D "_WSPIAPI_COUNTOF" /D "ENABLE_TRACE" /FR /FD /GZ /c
# SUBTRACT CPP /YX
# ADD BASE MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD MTL /nologo /D "_DEBUG" /mktyplib203 /win32
# ADD BASE RSC /l 0x804 /d "_DEBUG"
# ADD RSC /l 0x804 /d "_DEBUG"
BSC32=bscmake.exe
# ADD BASE BSC32 /nologo
# ADD BSC32 /nologo
LINK32=link.exe
# ADD BASE LINK32 kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib /nologo /dll /debug /machine:I386 /pdbtype:sept
# ADD LINK32 winmm.lib version.lib ws2_32.lib msacm32.lib kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib dbghelp.lib /nologo /base:"0x66300000" /dll /pdb:"../../../Output/Build/PDB/SHP_A3.pdb" /map /debug /machine:I386 /def:".\ShSsm.def" /out:"../../../Output/BUILD/Output/SHP_A3.dll" /implib:"../../../Output/Build/Output/SHP_A3.lib" /libpath:"$(2003SDK)/lib" /mapinfo:lines /mapinfo:lines /mapinfo:lines
# SUBTRACT LINK32 /profile /pdb:none
# Begin Special Build Tool
SOURCE="$(InputPath)"
PreLink_Cmds=del ..\..\..\Output\Build\PDB\SHP_A3.pdb
# End Special Build Tool

!ENDIF 

# Begin Target

# Name "Shssm - Win32 AMD64 FRE"
# Name "Shssm - Win32 AMD64 CHK"
# Name "Shssm - Win32 Release"
# Name "Shssm - Win32 Debug"
# Begin Group "Source Files"

# PROP Default_Filter "cpp;c;cxx;rc;def;r;odl;idl;hpj;bat"
# Begin Source File

SOURCE=.\Comfax.cpp
# End Source File
# Begin Source File

SOURCE=.\Conf.cpp
# End Source File
# Begin Source File

SOURCE=.\DigitalTelRec.cpp
# End Source File
# Begin Source File

SOURCE=.\DSTAnalyse.cpp
# End Source File
# Begin Source File

SOURCE=.\DSTRouter.cpp
# End Source File
# Begin Source File

SOURCE=.\em.cpp
# End Source File
# Begin Source File

SOURCE=.\emc.cpp
# End Source File
# Begin Source File

SOURCE=.\event.cpp
# End Source File
# Begin Source File

SOURCE=.\event.h
# End Source File
# Begin Source File

SOURCE=.\FSK.cpp
# End Source File
# Begin Source File

SOURCE=.\Gsm.cpp
# End Source File
# Begin Source File

SOURCE=.\h323.cpp
# End Source File
# Begin Source File

SOURCE=.\HwDll.cpp
# End Source File
# Begin Source File

SOURCE=.\IbmRecognize.cpp
# End Source File
# Begin Source File

SOURCE=.\Index.cpp
# End Source File
# Begin Source File

SOURCE=.\IP.cpp
# End Source File
# Begin Source File

SOURCE=.\IPAnalyzerInterface.cpp
# End Source File
# Begin Source File

SOURCE=.\IPRecorder.cpp
# End Source File
# Begin Source File

SOURCE=.\Isdn.cpp
# End Source File
# Begin Source File

SOURCE=.\IsdnCall.cpp
# End Source File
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

SOURCE=..\..\kernel\voip_537\common\common\md5.c
# End Source File
# Begin Source File

SOURCE=.\MediaCh.cpp
# End Source File
# Begin Source File

SOURCE=..\..\common\mcmmn\mFIFO.c
# End Source File
# Begin Source File

SOURCE="..\ss7\server.impl-ss7server\MsuQueue.cpp"
# End Source File
# Begin Source File

SOURCE=.\PCM.cpp
# End Source File
# Begin Source File

SOURCE=.\RcvFSK.cpp
# End Source File
# Begin Source File

SOURCE=.\RecCh.cpp
# End Source File
# Begin Source File

SOURCE=.\RtpFwd.cpp
# End Source File
# Begin Source File

SOURCE=.\SCMServer.cpp
# End Source File
# Begin Source File

SOURCE=.\SHN240.cpp
# End Source File
# Begin Source File

SOURCE=.\ShSsm.cpp
# End Source File
# Begin Source File

SOURCE=.\ShSsm.def
# PROP Exclude_From_Build 1
# End Source File
# Begin Source File

SOURCE=.\SipExport.cpp
# End Source File
# Begin Source File

SOURCE=.\SipInterface.cpp
# End Source File
# Begin Source File

SOURCE=.\SipLogical.cpp
# End Source File
# Begin Source File

SOURCE=.\SipMedia.cpp
# End Source File
# Begin Source File

SOURCE=.\SipObjects.cpp
# End Source File
# Begin Source File

SOURCE=.\Spy.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyDASS2_DL.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyDASS2_Msg.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyDL_Analyse.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyISDNAnalyseMsg.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyIsup.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyMtp2.cpp
# End Source File
# Begin Source File

SOURCE=.\SpyTup.cpp
# End Source File
# Begin Source File

SOURCE=.\SS1.cpp
# End Source File
# Begin Source File

SOURCE=.\SS1Spy.cpp
# End Source File
# Begin Source File

SOURCE=.\Ss7Client.cpp
# End Source File
# Begin Source File

SOURCE=.\SsmApi.cpp
# End Source File
# Begin Source File

SOURCE=.\STBus.cpp
# End Source File
# Begin Source File

SOURCE=.\TcapSccp.cpp
# End Source File
# Begin Source File

SOURCE=.\tiff.cpp
# End Source File
# Begin Source File

SOURCE=.\Tup.cpp
# End Source File
# Begin Source File

SOURCE=.\UserCh.cpp
# End Source File
# End Group
# Begin Group "Header Files"

# PROP Default_Filter "h;hpp;hxx;hm;inl"
# Begin Source File

SOURCE=.\AutoBuild.h
# End Source File
# Begin Source File

SOURCE=.\Comfax.h
# End Source File
# Begin Source File

SOURCE=.\Conf.h
# End Source File
# Begin Source File

SOURCE=.\DigitalTelRec.h
# End Source File
# Begin Source File

SOURCE=.\DigitalTelRecFunc.h
# End Source File
# Begin Source File

SOURCE=.\DSTAnalyse.h
# End Source File
# Begin Source File

SOURCE=.\DSTAnalyseFunc.h
# End Source File
# Begin Source File

SOURCE=.\DSTRouter.h
# End Source File
# Begin Source File

SOURCE=.\em.h
# End Source File
# Begin Source File

SOURCE=.\emc.h
# End Source File
# Begin Source File

SOURCE=.\FSK.h
# End Source File
# Begin Source File

SOURCE=.\FskFunc.h
# End Source File
# Begin Source File

SOURCE=.\Gsm.h
# End Source File
# Begin Source File

SOURCE=.\h323.h
# End Source File
# Begin Source File

SOURCE=.\HwDll.h
# End Source File
# Begin Source File

SOURCE=.\IbmRecognize.h
# End Source File
# Begin Source File

SOURCE=.\index.h
# End Source File
# Begin Source File

SOURCE=.\IPAnalyzerInterface.h
# End Source File
# Begin Source File

SOURCE=.\IPRecorder.h
# End Source File
# Begin Source File

SOURCE=.\IsdnCall.h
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

SOURCE=..\..\Common\MCMMN\mCONST.h
# End Source File
# Begin Source File

SOURCE=..\..\kernel\voip_537\common\common\md5.h
# End Source File
# Begin Source File

SOURCE=.\mediach.h
# End Source File
# Begin Source File

SOURCE=.\PCM.h
# End Source File
# Begin Source File

SOURCE=.\RecCh.h
# End Source File
# Begin Source File

SOURCE=.\RecChFunc.h
# End Source File
# Begin Source File

SOURCE=.\RtpFwd.h
# End Source File
# Begin Source File

SOURCE=.\Scma3.h
# End Source File
# Begin Source File

SOURCE=.\SHN240.h
# End Source File
# Begin Source File

SOURCE=.\shpa3api.h
# End Source File
# Begin Source File

SOURCE=.\ShSsm.h
# End Source File
# Begin Source File

SOURCE=.\SipExport.h
# End Source File
# Begin Source File

SOURCE=.\SipInterface.h
# End Source File
# Begin Source File

SOURCE=.\SipLogical.h
# End Source File
# Begin Source File

SOURCE=.\SipMedia.h
# End Source File
# Begin Source File

SOURCE=.\SipObjects.h
# End Source File
# Begin Source File

SOURCE=.\Spy.h
# End Source File
# Begin Source File

SOURCE=.\spyCtrlConstDef.h
# End Source File
# Begin Source File

SOURCE=.\SpyDL_CtrlConstDef.h
# End Source File
# Begin Source File

SOURCE=.\SpyDL_ISDN.H
# End Source File
# Begin Source File

SOURCE=.\SpyDL_ISDNConstDef.h
# End Source File
# Begin Source File

SOURCE=.\SpyISDN.h
# End Source File
# Begin Source File

SOURCE=.\SpyISDNConstDef.h
# End Source File
# Begin Source File

SOURCE=.\SS1.h
# End Source File
# Begin Source File

SOURCE=.\SS1Func.h
# End Source File
# Begin Source File

SOURCE=.\SS1Spy.h
# End Source File
# Begin Source File

SOURCE=.\SS1SpyFunc.h
# End Source File
# Begin Source File

SOURCE=.\Ss7Clnt.h
# End Source File
# Begin Source File

SOURCE=..\MCMMN\Ss7Msu.h
# End Source File
# Begin Source File

SOURCE=.\STBus.h
# End Source File
# Begin Source File

SOURCE=.\STBusFunc.h
# End Source File
# Begin Source File

SOURCE=.\TcapSccp.h
# End Source File
# Begin Source File

SOURCE=.\tcpclient.h
# End Source File
# Begin Source File

SOURCE=.\tiff.h
# End Source File
# Begin Source File

SOURCE=.\TUP.h
# End Source File
# Begin Source File

SOURCE=.\UserCh.h
# End Source File
# Begin Source File

SOURCE=.\UserChFunc.h
# End Source File
# End Group
# Begin Group "Resource Files"

# PROP Default_Filter "ico;cur;bmp;dlg;rc2;rct;bin;rgs;gif;jpg;jpeg;jpe"
# Begin Source File

SOURCE=.\cursor1.cur
# End Source File
# Begin Source File

SOURCE=.\icon1.ico
# End Source File
# Begin Source File

SOURCE=.\icon2.ico
# End Source File
# Begin Source File

SOURCE=..\..\..\output\BUILD\Output\ModRc2.exe

!IF  "$(CFG)" == "Shssm - Win32 AMD64 FRE"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=SHP_A3
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shssm.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "Shssm - Win32 AMD64 CHK"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=SHP_A3
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shssm.rc

# End Custom Build

!ELSEIF  "$(CFG)" == "Shssm - Win32 Release"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=SHP_A3
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe Shssm.rc2

# End Custom Build

!ELSEIF  "$(CFG)" == "Shssm - Win32 Debug"

# PROP Ignore_Default_Tool 1
# Begin Custom Build
TargetName=SHP_A3
InputPath=..\..\..\output\BUILD\Output\ModRc2.exe

"$(TargetName)" : $(SOURCE) "$(INTDIR)" "$(OUTDIR)"
	..\..\..\output\BUILD\Output\ModRc2.exe shssm.rc

# End Custom Build

!ENDIF 

# End Source File
# Begin Source File

SOURCE=.\ShSsm.rc
# End Source File
# End Group
# End Target
# End Project

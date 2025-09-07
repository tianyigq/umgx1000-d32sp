#------------------------------- Relative utility path ---------------------------------#
#
# Specify the relative path ... where Makefile utilities are located
#
#---------------------------------------------------------------------------------------#
BUILD = ../../../../software/build

#---------------------------------- Application type -----------------------------------#
#
# Specify the application type: Exe, archive (.a) or dynamic lib (.so)
#
# APP_TYPE= exe, lib or dll
# APP_EXT=	# Allow to specify application extension (not use for librarie)
#
#---------------------------------------------------------------------------------------#
#APP_EXT=
APP_TYPE = exe


#------------------------------ Application or lib name --------------------------------#
#
# Specify the target file base name
#
#---------------------------------------------------------------------------------------#
APP_NAME = oct2200dump

#----------------------------------- Makefile name -------------------------------------#
#
# Predefined in Makefile.pre 
# Default is $(APP_NAME).mak
# May be overridden
#
#---------------------------------------------------------------------------------------#
#MAKEFILENAME =


#------------------------------------ Config name --------------------------------------#
#
# To use when same application may have various configurations
# Affect object path directory name: (see OBJPath )
# 	
#---------------------------------------------------------------------------------------#
#CONFIGNAME = 

#------------------------------- Object path definition --------------------------------#
#
# Predefined in Makefile.pre
# May be overridden
# Default is OBJPATH = $(CONFIGNAME_)$(BUILD_DIR)$(OBJ_PATH_SUFFIX)
#
#---------------------------------------------------------------------------------------#
#OBJPATH = 

#---------------------------- Application or lib full name -----------------------------#
#
# Predefined in Makefile.pre
# May be overridden
#
# where $(APP_FULL_NAME) = $(FILE_PREFIX)$(APP_NAME)$(CONFIGNAME)$(TGT_SUFFIX)$(FILE_EXT)
#---------------------------------------------------------------------------------------#
#APP_FULL_NAME = 

#-------------------------- App compiler specific directive ----------------------------#
#
# Added to CCFLAGS
#
#---------------------------------------------------------------------------------------#
APP_CC_FLAGS = -DcOCTPODAPI_CONTROL_HOST

#-----------------------------------  Make utility -------------------------------------#
#
# Utility for target system and cross platform related utilities
#
#---------------------------------------------------------------------------------------#
include $(BUILD)/Makefile.pre

#----------------------------  Source file sub directory -------------------------------#
# 
# Directory where source file are located. (Related to this make file path )
#
#---------------------------------------------------------------------------------------#
SRC_DIR = .

#-----------------------------------  Source files -------------------------------------#
# 
# List of source files.
#
#---------------------------------------------------------------------------------------#
SRC_FILES = \
    oct2200dump.c \
    dumpchip.c \
    podif.c

#-------------------------------- Library Dependencies ---------------------------------#
# 
# List of depended libraries ... automatically rebuild by make 'all' rules
#		(related $(BUILD) path )
#
#---------------------------------------------------------------------------------------#
OCTLIB_DEP = \
    ../octpod/host/octpodhostapi.mak \
    ../common/octosal/octosal.mak

#------------------------------------- Other libs --------------------------------------#
# 
# Other libs to link with
#
#---------------------------------------------------------------------------------------#
OCTLIBS += $(BUILD)/../lib/liboctpodhostapid.a \
	$(BUILD)/../lib/libocttransapi_tcpd.a \
	$(BUILD)/../lib/libocttransapi_udpd.a \
	$(BUILD)/../lib/liboctosald.a

#--------------------------------  Post build command ----------------------------------#
# 
# Normally use to copy and remove libs to default path $(BUILD)../lib
#
#---------------------------------------------------------------------------------------#
POSTBUILD = $(COPY) $@ $(BUILD)/../../bin
POSTBUILD_CLEAN = $(RM) $(BUILD)/../../bin/$(APP_FULL_NAME)


#----------------------  List of application specific includes -------------------------#
# 
#---------------------------------------------------------------------------------------#
INC += -I$(BUILD)/../octpod/include -I$(BUILD)/../common/octosal/include


#------------------------- List of application specific flags --------------------------#
# 
#---------------------------------------------------------------------------------------#
#CCFLAGS +=
     

#-------------------------------- Defaults make rules ----------------------------------#
# 
#---------------------------------------------------------------------------------------#
include $(BUILD)/Makefile.rules

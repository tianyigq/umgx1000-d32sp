TOPDIR := $(shell cd ../..; pwd)
include $(TOPDIR)/rules.make

$(shell rm -rf *.o)
DEBUGFLAG=-O2 -DOCT_LINUX
CFLAGS +=  -DOCT_LINUX 
ifeq ($(usb),y)
	DLLNAME := libshdusb.so
	CFLAGS +=  -DOCT_LINUX
else
	DLLNAME += libshdpci.so
endif
OBJS += $(COMPATOBJ)
OBJS += $(FIFOUSEROBJ)
OBJS += $(DSTUSEROBJ)
OBJS += $(MD5OBJ)
OBJS += HwDLL.o
OBJS += AuthManager.o

LIB +=-Wl,--version-script=api.map

include $(TOPDIR)/common.make

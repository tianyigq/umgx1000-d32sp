TOPDIR = $(shell cd ../../..; pwd)
include $(TOPDIR)/rules.make
CFLAGS += -fno-for-scope -DCONVERTHIGHLOW
DLLNAME := libSs7Server.so
SRCS=$(wildcard *.cpp)
OBJS=$(patsubst %.cpp,%.o,$(SRCS))
OBJS += $(COMPATOBJ)
LIB +=-Wl,--version-script=api.map
include $(TOPDIR)/common.make

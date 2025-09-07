TOPDIR = $(shell cd ../..; pwd)
include $(TOPDIR)/rules.make
DLLNAME := libShInitPci.so

SRCS=$(wildcard *.cpp)
OBJS=$(patsubst %.cpp,%.o,$(SRCS))

OBJS += $(COMPATOBJ)

include $(TOPDIR)/common.make

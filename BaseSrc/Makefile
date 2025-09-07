DOPTION=-DPPC_LINUX  -DDIGITAL_GW -DCONVERTHIGHLOW
CXXFLAG= -g -Wall -fmessage-length=0 -lrt
CXX=powerpc-linux-gnu-g++
CC=powerpc-linux-gnu-gcc
AR=powerpc-linux-gnu-ar
#CXX=g++
#CC=gcc
#AR=ar
WORKDIR=./Inc
objects=CmmInterface.o compat.o CtiOp.o d3des.o DbgLog.o fifo.o md5.o PackFile.o Inirwcfg.o analy.o LinuxService.o olist.o DiskBase.o

all:libbase.a
16:
	$(MAKE) -f Makefile-3016
libbase.a:$(objects)
	cp -rf ../Driver/codes/Setup/k26/out/libshpa3.so.5.3.21 libshpa3.so
	$(AR) -crv libbase.a $(objects)

CmmInterface.o:CmmInterface.cpp CmmHeader.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c CmmInterface.cpp

compat.o:compat.cpp compat.unix.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c compat.cpp

CtiOp.o:CtiOp.cpp CtiOp.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c CtiOp.cpp

d3des.o:d3des.c d3des.h
	$(CC) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c d3des.c

DbgLog.o:DbgLog.cpp DbgLog.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c DbgLog.cpp

DiskBase.o:DiskBase.cpp DiskBase.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c DiskBase.cpp

fifo.o:fifo.cpp fifo.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c fifo.cpp

md5.o:md5.c md5.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c md5.c

PackFile.o:PackFile.cpp PackFile.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c PackFile.cpp

#Sql.o:Sql.cpp Sql.h
#	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c Sql.cpp

Inirwcfg.o:Inirwcfg.c Inirwcfg.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c Inirwcfg.c

analy.o:analy.c analy.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c analy.c

LinuxService.o:LinuxService.cpp LinuxService.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c LinuxService.cpp

olist.o:olist.cpp olist.h
	$(CXX) $(CXXFLAG) $(DOPTION) -fPIC -I$(WORKDIR) -c olist.cpp

clean:
	-rm -rf $(objects) libbase.a


TOPDIR := $(shell cd ../../../..; pwd)
include $(TOPDIR)/rules.make

LNPATH =$(shell if [ ${KEBIT} -eq 32 ]; then echo "kylib_x32_lib" ; \
    else echo "kylib_x64_lib"; fi)

KYLIB_PATH ="./kylib"
KYLIN_PATH ="./kylin"
$(shell if [ -d $(KYLIB_PATH) ] ;then  rm -rf $(KYLIB_PATH) ;cp -rf $(LNPATH)/kylib . ; \
else cp -rf $(LNPATH)/kylib . ; fi ) 
$(shell if [ -d $(KYLIN_PATH) ] ;then  rm -rf $(KYLIN_PATH) ; cp -rf $(LNPATH)/kylin . ; \
else cp -rf $(LNPATH)/kylin . ; fi )  

#echo $(LNPATH)
CPPDEPS = -MT$@ -MF`echo $@ | sed -e 's,\.o$$,.d,'` -MD -MP
#Ss7Monitor_CXXFLAGS = -D_THREAD_SAFE -pthread -DOS_UNIX -I$(LNPATH)/kylib/include \
	-I$(LNPATH)/kylin/include -Isrc -g  -O0 $(CPPFLAGS) $(CXXFLAGS)
Ss7Monitor_CXXFLAGS = -D_THREAD_SAFE -pthread -DOS_UNIX -DCONVERTHIGHLOW \
	 -Isrc -g  -O0 $(CPPFLAGS) $(CXXFLAGS)

LIB :=-lm 
LIB +=-lpthread
LIB +=-ldl

ifeq ($(OS) , SunOS)
	LIB += -lsocket 
	LIB += -lnsl 
endif


#OBJS := main.o\
	ss7monitor.o\
	UdpServer.o\
	eccontrols.o \
	Graphic_Ss7monitor.o  \
	Public_Interface.o \
	$(COMPATOBJ)

OBJS := main.o\
        ss7monitor.o\
        UdpServer.o\
        Public_Interface.o \
        $(COMPATOBJ)


all:ss7d
	cp ss7d ../../../../../../../web/2120/
16:
	$(MAKE) -f Makefile-3016
ss7d: $(OBJS)

	$(shell mkdir -p $(SS7PATH))
	#powerpc-e300c3-linux-gnu-g++ $(ARCH)  $(OBJS) $(LIB) -Wl,-rpath=./ -fvisibility=hidden -L$(LNPATH)/kylin -L$(LNPATH)/kylib -g $(LDFLAGS)  -lrt  -lmenu -lform -lpanel -lncurses  -lKYLib -lkylin -o $@
	#powerpc-e300c3-linux-gnu-g++ $(ARCH)  $(OBJS) $(LIB) -Wl,-rpath=./ -fvisibility=hidden  -g $(LDFLAGS)  -lrt -o $@
	powerpc-linux-gnu-g++ $(ARCH)  $(OBJS) $(LIB) -Wl,-rpath=./ -fvisibility=hidden  -g $(LDFLAGS)  -lrt -o $@
	install -c Ss7Server.ini ss7d $(SS7PATH)

main.o:main.cpp main.h
	#powerpc-e300c3-linux-gnu-g++ $(ARCH) -g -c main.cpp -I $(WORKDIR) -I $(WORKDIR)/common -I/usr/include/ncurses
	#powerpc-e300c3-linux-gnu-g++ $(ARCH) -g -c main.cpp -I $(WORKDIR) -I $(WORKDIR)/common -DMPC8309_LINUX
	powerpc-linux-gnu-g++ $(ARCH) -g -c main.cpp -I $(WORKDIR) -I $(WORKDIR)/common -DMPC8309_LINUX -DCONVERTHIGHLOW

ss7monitor.o:ss7monitor.cpp ss7monitor.h
	#powerpc-e300c3-linux-gnu-g++  $(ARCH) -c -g  ss7monitor.cpp  -I $(WORKDIR)  -I $(WORKDIR)/common -I/usr/include/ncurses
	#powerpc-e300c3-linux-gnu-g++  $(ARCH) -c -g  ss7monitor.cpp  -I $(WORKDIR) -I $(WORKDIR)/common -DMPC8309_LINUX
	powerpc-linux-gnu-g++  $(ARCH) -c -g  ss7monitor.cpp  -I $(WORKDIR) -I $(WORKDIR)/common -DMPC8309_LINUX -DCONVERTHIGHLOW

$(COMPATOBJ) : $(COMPATREL)
	(cd $(WORKDIR)/common/platform; $(MAKE)) 

UdpServer.o:UdpServer.cpp
	#powerpc-e300c3-linux-gnu-g++ $(ARCH) -c -g  UdpServer.cpp -I $(WORKDIR) -I $(WORKDIR)/common -I/usr/include/ncurses
	#powerpc-e300c3-linux-gnu-g++ $(ARCH) -c -g  UdpServer.cpp -I $(WORKDIR) -I $(WORKDIR)/common -DMPC8309_LINUX
	powerpc-linux-gnu-g++ $(ARCH) -c -g  UdpServer.cpp -I $(WORKDIR) -I $(WORKDIR)/common -DMPC8309_LINUX -DCONVERTHIGHLOW

#eccontrols.o:eccontrols.cpp 
#	powerpc-e300c3-linux-gnu-g++ $(ARCH) -c -g eccontrols.cpp -I $(WORKDIR) -I $(WORKDIR)/common  $(CPPDEPS) $(Ss7Monitor_CXXFLAGS) -I/usr/include/ncurses

#Graphic_Ss7monitor.o:Graphic_Ss7monitor.cpp
#	powerpc-e300c3-linux-gnu-g++ $(ARCH) -c  -g Graphic_Ss7monitor.cpp -I $(WORKDIR) -I $(WORKDIR)/common  $(CPPDEPS) $(Ss7Monitor_CXXFLAGS) -I/usr/include/ncurses

Public_Interface.o:Public_Interface.cpp	
	#powerpc-e300c3-linux-gnu-g++ $(ARCH) -c  -g Public_Interface.cpp -I $(WORKDIR) -I $(WORKDIR)/common  $(CPPDEPS) $(Ss7Monitor_CXXFLAGS) -I/usr/include/ncurses
	#powerpc-e300c3-linux-gnu-g++ $(ARCH) -c  -g Public_Interface.cpp -I $(WORKDIR) -I $(WORKDIR)/common  $(CPPDEPS) $(Ss7Monitor_CXXFLAGS) -DMPC8309_LINUX
	powerpc-linux-gnu-g++ $(ARCH) -c  -g Public_Interface.cpp -I $(WORKDIR) -I $(WORKDIR)/common  $(CPPDEPS) $(Ss7Monitor_CXXFLAGS) -DMPC8309_LINUX

clean:
	rm -f *.o ss7d
	rm -f *.d 

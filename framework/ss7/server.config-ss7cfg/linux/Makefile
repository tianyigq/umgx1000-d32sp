TOPDIR := $(shell cd ../../../..; pwd)
include $(TOPDIR)/rules.make

LIB :=-lcdk -g -lrt -ldl -lmenu -lform -lpanel -lncurses -lm -lncurses
#LIB +=-lshpa3

OBJS := Ss7Cfg.o

all:Ss7Cfg

Ss7Cfg: $(OBJS)
	$(shell mkdir -p $(SS7PATH))
	@if [ -e "/usr/include/curses.h" ]; then echo "make ss7cfg"; \
	   else tar -xzvf ncurses-5.7.tar.gz ncurses-5.7; cd ncurses-5.7 ;./configure;make;make install; fi
	@if [ -e "/usr/local/include/cdk/cdk.h" -a -e "/usr/local/lib/libcdk.a" ]; then echo "make ss7cfg"; \
	   else tar -xzvf cdk.tar.gz cdk; cd cdk ;./configure;make;make install; fi
	powerpc-linux-gnu-gcc-4.5.1 $(ARCH)  $(OBJS) $(LIB) -o $(SS7PATH)/$@

Ss7Cfg.o:Ss7Cfg.c
	@if [ -e "/usr/include/curses.h" ]; then echo "make ss7cfg"; \
	   else tar -xzvf ncurses-5.7.tar.gz ncurses-5.7; cd ncurses-5.7 ;./configure;make;make install; fi
	@if [ -e "/usr/local/include/cdk/cdk.h" -a -e "/usr/local/lib/libcdk.a" ]; then echo "make ss7cfg"; \
	   else tar -xzvf cdk.tar.gz cdk; cd cdk ;./configure;make;make install; fi
	powerpc-linux-gnu-gcc-4.5.1 $(ARCH) -g -c Ss7Cfg.c -I/usr/include/ncurses

clean:
	rm -f *.o Ss7Cfg

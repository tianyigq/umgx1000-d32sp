CROSS_COMPILE =aarch64-linux-gnu
GCC = $(CROSS_COMPILE)-gcc 

ALL:d32sp
d32sp:	d32sp.o
	$(GCC) -o d32sp -lpthread d32sp.o
	@cp d32sp /home/sshare/tip

d32sp.o:d32sp.c 
	$(GCC)  -c  d32sp.c
clean:
	@-rm -rf d32sp *.o
	@-rm /home/sshare/tip/d32sp -rf


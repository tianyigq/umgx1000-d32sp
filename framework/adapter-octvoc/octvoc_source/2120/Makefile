all:
	cp -rf ../software/build/Makefile.pre-2120 ../software/build/Makefile.pre
	cp -rf ../software/build/Makefile.rules-2120 ../software/build/Makefile.rules
	cp -rf ../software/build/Makefile.tgt-2120 ../software/build/Makefile.tgt
	cp -rf ../Makefile-2120 ../Makefile
	(cd ..; $(MAKE) clean+)
	(cd ..; $(MAKE))
all:
	cp -rf ../software/build/Makefile.pre-sr120 ../software/build/Makefile.pre
	cp -rf ../software/build/Makefile.rules-sr120 ../software/build/Makefile.rules
	cp -rf ../software/build/Makefile.tgt-sr120 ../software/build/Makefile.tgt
	cp -rf ../Makefile-sr120 ../Makefile
	(cd ..; $(MAKE) clean+)
	(cd ..; $(MAKE))
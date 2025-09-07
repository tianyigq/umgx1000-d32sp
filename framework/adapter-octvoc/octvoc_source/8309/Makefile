all:
	cp -rf ../software/build/Makefile.pre-8309 ../software/build/Makefile.pre
	cp -rf ../software/build/Makefile.rules-8309 ../software/build/Makefile.rules
	cp -rf ../software/build/Makefile.tgt-8309 ../software/build/Makefile.tgt
	cp -rf ../Makefile-8309 ../Makefile
	(cd ..; $(MAKE) clean+)
	(cd ..; $(MAKE))
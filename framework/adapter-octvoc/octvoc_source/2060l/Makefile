all:
	cp -rf ../software/build/Makefile.pre-2060l ../software/build/Makefile.pre
	cp -rf ../software/build/Makefile.rules-2060l ../software/build/Makefile.rules
	cp -rf ../software/build/Makefile.tgt-2060l ../software/build/Makefile.tgt
	cp -rf ../Makefile-2060l ../Makefile
	(cd ..; $(MAKE) clean+)
	(cd ..; $(MAKE))
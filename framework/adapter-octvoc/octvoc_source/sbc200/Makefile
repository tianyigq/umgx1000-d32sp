all:
	cp -rf ../software/build/Makefile.pre-3016 ../software/build/Makefile.pre
	cp -rf ../software/build/Makefile.rules-3016 ../software/build/Makefile.rules
	cp -rf ../software/build/Makefile.tgt-3016 ../software/build/Makefile.tgt
	cp -rf ../Makefile-sbc200 ../Makefile
	(cd ..; $(MAKE) clean+)
	(cd ..; $(MAKE))
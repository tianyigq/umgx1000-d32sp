all:
	cp -rf ../software/build/Makefile.pre-sbc60 ../software/build/Makefile.pre
	cp -rf ../software/build/Makefile.rules-sbc60 ../software/build/Makefile.rules
	cp -rf ../software/build/Makefile.tgt-sbc60 ../software/build/Makefile.tgt
	cp -rf ../Makefile-sbc60 ../Makefile
	(cd ..; $(MAKE) clean+)
	(cd ..; $(MAKE))
all:
	(cd ../../../../../software/octvc1pktapi; $(MAKE) -f octvc1pktapi.mak-sbc60 clean)
	(cd ../../../../../software/octvc1pktapi; $(MAKE) -f octvc1pktapi.mak-sbc60)
	(cd ../../../../../software/common/octtransapi/octtransapi_eth; $(MAKE) -f octtransapi_eth.mak-sbc60 clean)
	(cd ../../../../../software/common/octtransapi/octtransapi_eth; $(MAKE) -f octtransapi_eth.mak-sbc60)
	(cd ../../../../../software/common/octosal; $(MAKE) -f octosal.mak-sbc60 clean)
	(cd ../../../../../software/common/octosal; $(MAKE) -f octosal.mak-sbc60)
	(cd ..; $(MAKE) -f Makefile-sbc60)
clean:
	(cd ../../../../../software/common/octtransapi/octtransapi_eth; $(MAKE) -f octtransapi_eth.mak-sbc60 clean)
	(cd ../../../../../software/common/octosal; $(MAKE) -f octosal.mak-sbc60 clean)
	(cd ../../../../../software/octvc1pktapi; $(MAKE) -f octvc1pktapi.mak-sbc60 clean)
	(cd ..; $(MAKE) clean -f Makefile-sbc60)
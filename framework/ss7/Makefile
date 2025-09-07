#all: ss7cfg_entry ss7d_entry  ss7server_entry 
all:ss7d_entry  ss7server_entry 
16:
	$(MAKE) -f Makefile-3016
clean: ss7d_clean ss7server_clean ss7cfg_clean

ss7d_entry:
	(cd server-ss7monitor_ss7d/linux; $(MAKE))

ss7server_entry:
	(cd server.impl-ss7server; $(MAKE))

ss7cfg_entry:
	(cd server.config-ss7cfg/linux; $(MAKE))

ss7d_clean:
	(cd server-ss7monitor_ss7d/linux; $(MAKE) clean)

ss7server_clean:
	(cd server.impl-ss7server; $(MAKE) clean)

ss7cfg_clean:
	(cd server.config-ss7cfg/linux; $(MAKE) clean)


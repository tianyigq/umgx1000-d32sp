#all: shdpci-shdusb_entry  shinitpci_entry   ss7_entry shp_a3_entry
all:shinitpci_entry  ss7_entry shp_a3_entry
16:
	$(MAKE) -f Makefile-3016
clean: shdpci-shdusb_clean  shinitpci_clean shp_a3_clean ss7_clean

shdpci-shdusb_entry:
	(cd adapter.pci_usb-shdpci_shdusb; $(MAKE) )
	(cd adapter.pci_usb-shdpci_shdusb; $(MAKE) usb=y )

shdpci-shdusb_clean:
	(cd adapter.pci_usb-shdpci_shdusb; $(MAKE) clean)
	(cd adapter.pci_usb-shdpci_shdusb; $(MAKE) clean usb=y)


shinitpci_entry:
	(cd api.ext-shinitpci; $(MAKE))

shinitpci_clean:
	(cd api.ext-shinitpci; $(MAKE) clean)

shp_a3_entry:
	(cd api-shp_a3; $(MAKE))

shp_a3_clean:
	(cd api-shp_a3; $(MAKE) clean)

ss7_entry:
	(cd ss7; $(MAKE))

ss7_clean:
	(cd ss7; $(MAKE) clean)

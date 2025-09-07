EXTRA_CFLAGS += -I$(INCDIR)/my_drv 
EXTRA_CFLAGS += -I$(INCDIR)/switch/ -I$(INCDIR)/switch/dal/ -I$(INCDIR)/switch/dal/rtl8367c/ -I$(INCDIR)/switch/dal/rtl8367d/

EXTRA_CFLAGS += -DCONFIG_DAL_RTL8367C

//EXTRA_CFLAGS += -DFORCE_PROBE_RTL8367SC_VB

obj-m :=d32sp.o
d32sp-y += my_drv/main.o\
		my_drv/aml_audio_hw_pcm2bt.o\
		my_drv/gpio.o\
		my_drv/audio_pcm.o\
		my_drv/fxs_ring.o\
#		switch/chip.o\
		switch/cpu.o\
		switch/gpio.o\
		switch/i2c.o\
		switch/led.o\
		switch/port.o\
		switch/rtk_switch.o\
		switch/stat.o\
		switch/svlan.o\
		switch/vlan.o\
		switch/dal_mgmt.o\
		switch/rtl8367c_asicdrv.o\
		switch/rtl8367c_asicdrv_acl.o\
		switch/rtl8367c_asicdrv_cputag.o\
		switch/rtl8367c_asicdrv_dot1x.o\
		switch/rtl8367c_asicdrv_eav.o\
		switch/rtl8367c_asicdrv_eee.o\
		switch/rtl8367c_asicdrv_fc.o\
		switch/rtl8367c_asicdrv_green.o\
		switch/rtl8367c_asicdrv_hsb.o\
		switch/rtl8367c_asicdrv_i2c.o\
		switch/rtl8367c_asicdrv_igmp.o\
		switch/rtl8367c_asicdrv_inbwctrl.o\
		switch/rtl8367c_asicdrv_interrupt.o\
		switch/rtl8367c_asicdrv_led.o\
		switch/rtl8367c_asicdrv_lut.o\
		switch/rtl8367c_asicdrv_meter.o\
		switch/rtl8367c_asicdrv_mib.o\
		switch/rtl8367c_asicdrv_mirror.o\
		switch/rtl8367c_asicdrv_misc.o\
		switch/rtl8367c_asicdrv_oam.o\
		switch/rtl8367c_asicdrv_phy.o\
		switch/rtl8367c_asicdrv_port.o\
		switch/rtl8367c_asicdrv_portIsolation.o\
		switch/rtl8367c_asicdrv_qos.o\
		switch/rtl8367c_asicdrv_rldp.o\
		switch/rtl8367c_asicdrv_rma.o\
		switch/rtl8367c_asicdrv_scheduling.o\
		switch/rtl8367c_asicdrv_storm.o\
		switch/rtl8367c_asicdrv_svlan.o\
		switch/rtl8367c_asicdrv_trunking.o\
		switch/rtl8367c_asicdrv_unknownMulticast.o\
		switch/rtl8367c_asicdrv_vlan.o\
		switch/rtl8367c_smi.o\
		switch/dal_rtl8367c_mapper.o\
		switch/dal_rtl8367c_acl.o\
		switch/dal_rtl8367c_cpu.o\
		switch/dal_rtl8367c_dot1x.o\
		switch/dal_rtl8367c_eee.o\
		switch/dal_rtl8367c_gpio.o\
		switch/dal_rtl8367c_i2c.o\
		switch/dal_rtl8367c_igmp.o\
		switch/dal_rtl8367c_interrupt.o\
		switch/dal_rtl8367c_l2.o\
		switch/dal_rtl8367c_leaky.o\
		switch/dal_rtl8367c_led.o\
		switch/dal_rtl8367c_mirror.o\
		switch/dal_rtl8367c_oam.o\
		switch/dal_rtl8367c_port.o\
		switch/dal_rtl8367c_ptp.o\
		switch/dal_rtl8367c_qos.o\
		switch/dal_rtl8367c_rate.o\
		switch/dal_rtl8367c_rldp.o\
		switch/dal_rtl8367c_stat.o\
		switch/dal_rtl8367c_storm.o\
		switch/dal_rtl8367c_svlan.o\
		switch/dal_rtl8367c_switch.o\
		switch/dal_rtl8367c_trap.o\
		switch/dal_rtl8367c_trunk.o\
		switch/dal_rtl8367c_vlan.o

#KDIR :=/home/code_disk/chifangle/s905x/linux
# KDIR :=/home/work/evb_s905x/linux
KDIR := /opt/linux
PWD := $(shell pwd)

default:
	$(MAKE) -C $(KDIR) M=$(PWD) INCDIR=$(PWD) modules 
	@-cp d32sp.ko /home/sshare/tip/

clean:	
	@-rm -rf  .tmp_versions .*.cmd *.mod.* *.o  *.ko *.o tag* module* Module*
	@-rm -rf ./my_drv/*.o ./switch/*.o
	@-rm -rf ./switch/dal/*.o ./switch/dal/rtl8367c/*.o ./switch/dal/rtl8367d/*.o
	@-rm -rf  /home/sshare/tip/d32sp.ko 

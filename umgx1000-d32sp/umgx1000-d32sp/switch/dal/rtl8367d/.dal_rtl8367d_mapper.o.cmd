cmd_/home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o := aarch64-linux-gnu-gcc -Wp,-MD,/home/work/application/d32sp/switch/dal/rtl8367d/.dal_rtl8367d_mapper.o.d  -nostdinc -isystem /home/work/evb_s905x/gcc-linaro-6.3.1-2017.02-x86_64_aarch64-linux-gnu/bin/../lib/gcc/aarch64-linux-gnu/6.3.1/include -I/home/work/evb_s905x/linux/arch/arm64/include -Iarch/arm64/include/generated  -Iinclude -I/home/work/evb_s905x/linux/arch/arm64/include/uapi -Iarch/arm64/include/generated/uapi -I/home/work/evb_s905x/linux/include/uapi -Iinclude/generated/uapi -include /home/work/evb_s905x/linux/include/linux/kconfig.h -D__KERNEL__ -mlittle-endian -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -Werror-implicit-function-declaration -Wno-format-security -fno-delete-null-pointer-checks -Wno-error=cpp -O2 -mgeneral-regs-only -fno-pic -Wframe-larger-than=2048 -fno-stack-protector -Wno-unused-but-set-variable -fno-omit-frame-pointer -fno-optimize-sibling-calls -fno-var-tracking-assignments -pg -Wdeclaration-after-statement -Wno-pointer-sign -fno-strict-overflow -fconserve-stack -Werror=implicit-int -Werror=strict-prototypes -Werror=date-time -DCC_HAVE_ASM_GOTO -I/home/work/application/d32sp/my_drv -I/home/work/application/d32sp/switch -I/home/work/application/d32sp/switch/dal/ -I/home/work/application/d32sp/switch/dal/rtl8367c/ -I/home/work/application/d32sp/switch/dal/rtl8367d/ -DCONFIG_DAL_RTL8367D -DMDC_MDIO_OPERATION  -DMODULE -mfix-cortex-a53-843419 -mfix-cortex-a53-835769  -D"KBUILD_STR(s)=\#s" -D"KBUILD_BASENAME=KBUILD_STR(dal_rtl8367d_mapper)"  -D"KBUILD_MODNAME=KBUILD_STR(d32sp)" -c -o /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.c

source_/home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o := /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.c

deps_/home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o := \
  /home/work/application/d32sp/switch/dal/dal_mapper.h \
  /home/work/application/d32sp/switch/rtk_types.h \
  /home/work/application/d32sp/switch/rtk_error.h \
  /home/work/application/d32sp/switch/rtk_switch.h \
  /home/work/application/d32sp/switch/chip.h \
  /home/work/application/d32sp/switch/led.h \
    $(wildcard include/config/ledoff.h) \
    $(wildcard include/config/dupcol.h) \
    $(wildcard include/config/link/act.h) \
    $(wildcard include/config/spd1000.h) \
    $(wildcard include/config/spd100.h) \
    $(wildcard include/config/spd10.h) \
    $(wildcard include/config/spd1000act.h) \
    $(wildcard include/config/spd100act.h) \
    $(wildcard include/config/spd10act.h) \
    $(wildcard include/config/spd10010act.h) \
    $(wildcard include/config/loopdetect.h) \
    $(wildcard include/config/eee.h) \
    $(wildcard include/config/linkrx.h) \
    $(wildcard include/config/linktx.h) \
    $(wildcard include/config/master.h) \
    $(wildcard include/config/act.h) \
    $(wildcard include/config/end.h) \
  /home/work/application/d32sp/switch/oam.h \
  /home/work/application/d32sp/switch/cpu.h \
  /home/work/application/d32sp/switch/stat.h \
  /home/work/application/d32sp/switch/l2.h \
  /home/work/application/d32sp/switch/interrupt.h \
  /home/work/application/d32sp/switch/acl.h \
  /home/work/application/d32sp/switch/mirror.h \
  /home/work/application/d32sp/switch/port.h \
  /home/work/application/d32sp/switch/trap.h \
  /home/work/application/d32sp/switch/igmp.h \
  /home/work/application/d32sp/switch/storm.h \
  /home/work/application/d32sp/switch/rate.h \
  /home/work/application/d32sp/switch/i2c.h \
  /home/work/application/d32sp/switch/ptp.h \
  /home/work/application/d32sp/switch/qos.h \
  /home/work/application/d32sp/switch/vlan.h \
  /home/work/application/d32sp/switch/rtk_types.h \
  /home/work/application/d32sp/switch/dot1x.h \
  /home/work/application/d32sp/switch/svlan.h \
  /home/work/application/d32sp/switch/rldp.h \
  /home/work/application/d32sp/switch/trunk.h \
  /home/work/application/d32sp/switch/leaky.h \
  /home/work/application/d32sp/my_drv/gpio.h \
  /home/work/application/d32sp/switch/dal/../gpio.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_switch.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_eee.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_igmp.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mirror.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_rate.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_storm.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_trap.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_port.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_dot1x.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_trunk.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_leaky.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_rldp.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_vlan.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_svlan.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_led.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_cpu.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_stat.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_l2.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_interrupt.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_acl.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_qos.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_gpio.h \

/home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o: $(deps_/home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o)

$(deps_/home/work/application/d32sp/switch/dal/rtl8367d/dal_rtl8367d_mapper.o):

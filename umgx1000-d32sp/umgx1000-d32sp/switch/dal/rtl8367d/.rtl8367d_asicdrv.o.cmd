cmd_/home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o := aarch64-linux-gnu-gcc -Wp,-MD,/home/work/application/d32sp/switch/dal/rtl8367d/.rtl8367d_asicdrv.o.d  -nostdinc -isystem /home/work/evb_s905x/gcc-linaro-6.3.1-2017.02-x86_64_aarch64-linux-gnu/bin/../lib/gcc/aarch64-linux-gnu/6.3.1/include -I/home/work/evb_s905x/linux/arch/arm64/include -Iarch/arm64/include/generated  -Iinclude -I/home/work/evb_s905x/linux/arch/arm64/include/uapi -Iarch/arm64/include/generated/uapi -I/home/work/evb_s905x/linux/include/uapi -Iinclude/generated/uapi -include /home/work/evb_s905x/linux/include/linux/kconfig.h -D__KERNEL__ -mlittle-endian -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -Werror-implicit-function-declaration -Wno-format-security -fno-delete-null-pointer-checks -Wno-error=cpp -O2 -mgeneral-regs-only -fno-pic -Wframe-larger-than=2048 -fno-stack-protector -Wno-unused-but-set-variable -fno-omit-frame-pointer -fno-optimize-sibling-calls -fno-var-tracking-assignments -pg -Wdeclaration-after-statement -Wno-pointer-sign -fno-strict-overflow -fconserve-stack -Werror=implicit-int -Werror=strict-prototypes -Werror=date-time -DCC_HAVE_ASM_GOTO -I/home/work/application/d32sp/my_drv -I/home/work/application/d32sp/switch -I/home/work/application/d32sp/switch/dal/ -I/home/work/application/d32sp/switch/dal/rtl8367c/ -I/home/work/application/d32sp/switch/dal/rtl8367d/ -DCONFIG_DAL_RTL8367D -DMDC_MDIO_OPERATION  -DMODULE -mfix-cortex-a53-843419 -mfix-cortex-a53-835769  -D"KBUILD_STR(s)=\#s" -D"KBUILD_BASENAME=KBUILD_STR(rtl8367d_asicdrv)"  -D"KBUILD_MODNAME=KBUILD_STR(d32sp)" -c -o /home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o /home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.c

source_/home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o := /home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.c

deps_/home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o := \
    $(wildcard include/config/rtl8367d/asicdrv/test.h) \
    $(wildcard include/config/rtl865x/cle.h) \
  /home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.h \
  /home/work/application/d32sp/switch/rtk_types.h \
  /home/work/application/d32sp/switch/rtk_error.h \
  /home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_reg.h \
    $(wildcard include/config/rst/offset.h) \
    $(wildcard include/config/rst/mask.h) \
    $(wildcard include/config/dummy/15/offset.h) \
    $(wildcard include/config/dummy/15/mask.h) \
    $(wildcard include/config/sel/offset.h) \
    $(wildcard include/config/sel/mask.h) \
  /home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_smi.h \

/home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o: $(deps_/home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o)

$(deps_/home/work/application/d32sp/switch/dal/rtl8367d/rtl8367d_asicdrv.o):

cmd_/home/work/application/d32sp/switch/dal_rtl8367c_mapper.o := aarch64-linux-gnu-gcc -Wp,-MD,/home/work/application/d32sp/switch/.dal_rtl8367c_mapper.o.d  -nostdinc -isystem /home/work/evb_s905x/gcc-linaro-aarch64-linux-gnu-4.9-2014.09_linux/bin/../lib/gcc/aarch64-linux-gnu/4.9.2/include -I/home/work/evb_s905x/linux/arch/arm64/include -Iarch/arm64/include/generated  -Iinclude -I/home/work/evb_s905x/linux/arch/arm64/include/uapi -Iarch/arm64/include/generated/uapi -I/home/work/evb_s905x/linux/include/uapi -Iinclude/generated/uapi -include /home/work/evb_s905x/linux/include/linux/kconfig.h -D__KERNEL__ -mlittle-endian -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -Werror-implicit-function-declaration -Wno-format-security -fno-delete-null-pointer-checks -Wno-error=cpp -O2 -mgeneral-regs-only -fno-pic -Wframe-larger-than=2048 -fno-stack-protector -Wno-unused-but-set-variable -fno-omit-frame-pointer -fno-optimize-sibling-calls -fno-var-tracking-assignments -pg -Wdeclaration-after-statement -Wno-pointer-sign -fno-strict-overflow -fconserve-stack -Werror=implicit-int -Werror=strict-prototypes -Werror=date-time -DCC_HAVE_ASM_GOTO -I/home/work/application/d32sp/my_drv -I/home/work/application/d32sp/switch/ -I/home/work/application/d32sp/switch/dal/ -I/home/work/application/d32sp/switch/dal/rtl8367c/ -I/home/work/application/d32sp/switch/dal/rtl8367d/ -DCONFIG_DAL_RTL8367C  -DMODULE    -D"KBUILD_STR(s)=\#s" -D"KBUILD_BASENAME=KBUILD_STR(dal_rtl8367c_mapper)"  -D"KBUILD_MODNAME=KBUILD_STR(d32sp)" -c -o /home/work/application/d32sp/switch/dal_rtl8367c_mapper.o /home/work/application/d32sp/switch/dal_rtl8367c_mapper.c

source_/home/work/application/d32sp/switch/dal_rtl8367c_mapper.o := /home/work/application/d32sp/switch/dal_rtl8367c_mapper.c

deps_/home/work/application/d32sp/switch/dal_rtl8367c_mapper.o := \
  /home/work/application/d32sp/switch/dal/dal_mapper.h \
  /home/work/application/d32sp/switch/rtk_types.h \
  include/linux/kernel.h \
    $(wildcard include/config/lbdaf.h) \
    $(wildcard include/config/preempt/voluntary.h) \
    $(wildcard include/config/debug/atomic/sleep.h) \
    $(wildcard include/config/mmu.h) \
    $(wildcard include/config/prove/locking.h) \
    $(wildcard include/config/panic/timeout.h) \
    $(wildcard include/config/ring/buffer.h) \
    $(wildcard include/config/tracing.h) \
    $(wildcard include/config/ftrace/mcount/record.h) \
  /home/work/evb_s905x/gcc-linaro-aarch64-linux-gnu-4.9-2014.09_linux/lib/gcc/aarch64-linux-gnu/4.9.2/include/stdarg.h \
  include/linux/linkage.h \
  include/linux/compiler.h \
    $(wildcard include/config/sparse/rcu/pointer.h) \
    $(wildcard include/config/trace/branch/profiling.h) \
    $(wildcard include/config/profile/all/branches.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/enable/warn/deprecated.h) \
    $(wildcard include/config/kprobes.h) \
  include/linux/compiler-gcc.h \
    $(wildcard include/config/arch/supports/optimized/inlining.h) \
    $(wildcard include/config/optimize/inlining.h) \
  include/linux/compiler-gcc4.h \
    $(wildcard include/config/arch/use/builtin/bswap.h) \
  include/linux/stringify.h \
  include/linux/export.h \
    $(wildcard include/config/have/underscore/symbol/prefix.h) \
    $(wildcard include/config/modules.h) \
    $(wildcard include/config/modversions.h) \
    $(wildcard include/config/unused/symbols.h) \
  /home/work/evb_s905x/linux/arch/arm64/include/asm/linkage.h \
  include/linux/stddef.h \
  include/uapi/linux/stddef.h \
  include/linux/types.h \
    $(wildcard include/config/uid16.h) \
    $(wildcard include/config/arch/dma/addr/t/64bit.h) \
    $(wildcard include/config/phys/addr/t/64bit.h) \
    $(wildcard include/config/64bit.h) \
  include/uapi/linux/types.h \
  arch/arm64/include/generated/asm/types.h \
  /home/work/evb_s905x/linux/include/uapi/asm-generic/types.h \
  include/asm-generic/int-ll64.h \
  include/uapi/asm-generic/int-ll64.h \
  /home/work/evb_s905x/linux/arch/arm64/include/uapi/asm/bitsperlong.h \
  include/asm-generic/bitsperlong.h \
  include/uapi/asm-generic/bitsperlong.h \
  /home/work/evb_s905x/linux/include/uapi/linux/posix_types.h \
  arch/arm64/include/generated/asm/posix_types.h \
  /home/work/evb_s905x/linux/include/uapi/asm-generic/posix_types.h \
  include/linux/bitops.h \
  /home/work/evb_s905x/linux/arch/arm64/include/asm/bitops.h \
  /home/work/evb_s905x/linux/arch/arm64/include/asm/barrier.h \
    $(wildcard include/config/smp.h) \
  include/asm-generic/bitops/builtin-__ffs.h \
  include/asm-generic/bitops/builtin-ffs.h \
  include/asm-generic/bitops/builtin-__fls.h \
  include/asm-generic/bitops/builtin-fls.h \
  include/asm-generic/bitops/ffz.h \
  include/asm-generic/bitops/fls64.h \
  include/asm-generic/bitops/find.h \
    $(wildcard include/config/generic/find/first/bit.h) \
  include/asm-generic/bitops/sched.h \
  include/asm-generic/bitops/hweight.h \
  include/asm-generic/bitops/arch_hweight.h \
  include/asm-generic/bitops/const_hweight.h \
  include/asm-generic/bitops/lock.h \
  include/asm-generic/bitops/non-atomic.h \
  include/asm-generic/bitops/le.h \
  /home/work/evb_s905x/linux/arch/arm64/include/uapi/asm/byteorder.h \
  include/linux/byteorder/little_endian.h \
  include/uapi/linux/byteorder/little_endian.h \
  include/linux/swab.h \
  include/uapi/linux/swab.h \
  arch/arm64/include/generated/asm/swab.h \
  /home/work/evb_s905x/linux/include/uapi/asm-generic/swab.h \
  include/linux/byteorder/generic.h \
  include/linux/log2.h \
    $(wildcard include/config/arch/has/ilog2/u32.h) \
    $(wildcard include/config/arch/has/ilog2/u64.h) \
  include/linux/typecheck.h \
  include/linux/printk.h \
    $(wildcard include/config/early/printk.h) \
    $(wildcard include/config/printk.h) \
    $(wildcard include/config/dynamic/debug.h) \
  include/linux/init.h \
    $(wildcard include/config/broken/rodata.h) \
  include/linux/kern_levels.h \
  include/linux/cache.h \
    $(wildcard include/config/arch/has/cache/line/size.h) \
  include/uapi/linux/kernel.h \
  /home/work/evb_s905x/linux/include/uapi/linux/sysinfo.h \
  /home/work/evb_s905x/linux/arch/arm64/include/asm/cache.h \
  include/linux/dynamic_debug.h \
  include/linux/string.h \
    $(wildcard include/config/binary/printf.h) \
  include/uapi/linux/string.h \
  /home/work/evb_s905x/linux/arch/arm64/include/asm/string.h \
  include/linux/errno.h \
  include/uapi/linux/errno.h \
  arch/arm64/include/generated/asm/errno.h \
  /home/work/evb_s905x/linux/include/uapi/asm-generic/errno.h \
  /home/work/evb_s905x/linux/include/uapi/asm-generic/errno-base.h \
  /home/work/application/d32sp/switch/rtk_error.h \
  /home/work/application/d32sp/switch/rtk_switch.h \
  /home/work/application/d32sp/switch/vlan.h \
  /home/work/application/d32sp/switch/rtk_types.h \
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
  /home/work/application/d32sp/switch/led.h \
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
  /home/work/application/d32sp/switch/dot1x.h \
  /home/work/application/d32sp/switch/svlan.h \
  /home/work/application/d32sp/switch/rldp.h \
  /home/work/application/d32sp/switch/trunk.h \
  /home/work/application/d32sp/switch/leaky.h \
  /home/work/application/d32sp/my_drv/gpio.h \
  /home/work/application/d32sp/switch/dal/../gpio.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_mapper.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../rtk_types.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../rtk_error.h \
  /home/work/application/d32sp/switch/dal/dal_mapper.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_switch.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../rtk_switch.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_eee.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_led.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../led.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_oam.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../oam.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_cpu.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../cpu.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_stat.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../stat.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_l2.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../l2.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_interrupt.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../interrupt.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_acl.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../acl.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_mirror.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../mirror.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_port.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../port.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_trap.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../trap.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_igmp.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../igmp.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_storm.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../storm.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_rate.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../rate.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_i2c.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../i2c.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_ptp.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../ptp.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_qos.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../qos.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_vlan.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../vlan.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_dot1x.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../dot1x.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_svlan.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../svlan.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_rldp.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../rldp.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_trunk.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../trunk.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_leaky.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../leaky.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/dal_rtl8367c_gpio.h \
  /home/work/application/d32sp/switch/dal/rtl8367c/../../gpio.h \

/home/work/application/d32sp/switch/dal_rtl8367c_mapper.o: $(deps_/home/work/application/d32sp/switch/dal_rtl8367c_mapper.o)

$(deps_/home/work/application/d32sp/switch/dal_rtl8367c_mapper.o):

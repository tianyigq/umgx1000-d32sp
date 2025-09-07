#ifndef __INCLUDE_H__
#define __INCLUDE_H__

#include <linux/version.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/wait.h>
#include <linux/timer.h>  /*timer*/
#include <linux/jiffies.h>
#include <linux/slab.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <asm/uaccess.h>
#include <linux/cdev.h>
#include <linux/io.h>
#include <linux/proc_fs.h>
#include <linux/mm.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <asm/irq.h>
#include <linux/of.h>
#include <linux/workqueue.h>
#include <linux/kthread.h> //kthread_create()
#include <linux/moduleparam.h>
#include <linux/delay.h>
#include <linux/dmaengine.h>
#include <linux/random.h>
#include <linux/platform_device.h>
#include <linux/gfp.h>

#include "aml_audio_hw_pcm2bt.h"
#include <asm-generic/dma-coherent.h>
#include "gpio.h"
#include <linux/string.h>
#include <linux/clk.h>
#include <linux/delay.h>
#include <linux/amlogic/iomap.h>
#include <linux/amlogic/sound/audin_regs.h>


#define TEST_IOC_MAGIC    'I'

#define	IOC_CODEC_IN			_IOW(TEST_IOC_MAGIC, 1, struct data_struct*)
#define IOC_CPLD_READ               	_IOR(TEST_IOC_MAGIC, 2, struct data_struct*)
#define IOC_CPLD_WRITE              	_IOW(TEST_IOC_MAGIC, 3, struct data_struct*)
#define IOC_SCANKEY                     _IOR(TEST_IOC_MAGIC, 4, struct data_struct*)
#define IOC_MDIO_WRITE			_IOW(TEST_IOC_MAGIC, 5, struct data_struct*)
#define IOC_MDIO_READ			_IOR(TEST_IOC_MAGIC, 6, struct data_struct*)
#define IOC_FXS_RING                    _IOW(TEST_IOC_MAGIC, 7, struct data_struct*)
#define IOC_GET_FXS_STATE               _IOR(TEST_IOC_MAGIC, 8, struct data_struct*)
#define IOC_FXS_GROUP_RING              _IOW(TEST_IOC_MAGIC, 9, struct data_struct*)
#define IOC_GET_FXS_GROUP_STATE         _IOR(TEST_IOC_MAGIC,10, struct data_struct*)


/**************  channels    ****************/
#define	MAX_CHANNELS	32
#define	MODULE_NUM	0x4
#define	MOD_CHANNELS	8

#define START_DEV	0

static bool finished_fxs_config_flag;

/******************************cpld control*****************************/
#define	SPI_NUM0_BASE	0x02
#define	SPI_NUM1_BASE	0x03
#define	SPI_NUM2_BASE	0x04
#define	SPI_NUM3_BASE	0x05
#define	RUN_ALRM_REG	0x12
#define	CPLD_VER_REG	0x13
#define	SW_RST_REG	0x16
#define	LED_CTRL_REG	0x18
#define	LED_SBL_REG	0x19
#define	LED_HBL_REG	0x1A


/******************************data *****************************/

struct data_struct
{
 unsigned int addr;
 unsigned short *data;
 unsigned int size;
};

struct my_dev
{
 u32 *LocReg_ptr;
 u16 *LocCs1Data_ptr;
 u16 *LocCs2Data_ptr;
 struct cdev cdev;
};


#endif

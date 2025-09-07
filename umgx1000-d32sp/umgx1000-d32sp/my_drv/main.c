#include "include.h"
#include <asm-generic/dma-coherent.h>
#include "../switch/rtk_switch.h"
#include "../switch/vlan.h"
#include "audio_pcm.h"
#include "fxs_ring.h"
/*switch define*/

/**************************************/

/* timerc */
#define ISA_TIMER_MUX                   0x2650
    /* 0xc1109940 */
#define ISA_TIMERC                      0x2653
   /* 0xc110994c */
#define ISA_TIMERE                      0x2655
   /* 0xc1109954 */

/***************FOR LOCAL**************/


struct timespec int_start,int_end;



/*********************************module parms**************************************/

extern unsigned short channel_state[MAX_CHANNELS];
unsigned char ring_enable[MAX_CHANNELS];

unsigned short ring_timeout_cnt[MAX_CHANNELS];

unsigned char codec_active_ch;
bool codec_send_en;
bool codec_recv_en;


#if 0
unsigned int pcm_out_data_count=0;
unsigned int pcm_in_data_count=0;

unsigned int pcm_out_old_offset =0;
unsigned int pcm_out_new_offset;
unsigned int pcm_in_old_offset =0;
unsigned int pcm_in_new_offset;
#endif


static irqreturn_t timer_irq(int irq, void *time_data)
{
	unsigned short ch;
	aml_write_cbus(ISA_TIMERC, 8000); //定时1000*1us*8

	if (finished_fxs_config_flag) {
		for (ch = 0; ch < MAX_CHANNELS; ch++) {
			if (ring_enable[ch]) {
				start_ring_fxs(ch);
				ring_enable[ch] = 0;
				channel_state[ch] = 0x1;
			}
			if (get_fxs_ring(ch)) {				 
				if (ring_timeout_cnt[ch] == 0x2710) {		//ring timeout 
						stop_ring_fxs(ch);
						ring_timeout_cnt[ch]  = 0;
						channel_state[ch] = 0;
					}
				else
					ring_timeout_cnt[ch]++;
				}
			else {					
				ring_timeout_cnt[ch] = 0;
				channel_state[ch] = 0;
			}			     			
		   }
	    }

	update_pcmout_buf_data(codec_active_ch, codec_send_en);
	download_pcmin_buf_data(codec_active_ch, codec_recv_en);

	return IRQ_HANDLED;
}

static int timer_init(void)
{
   int ret;

   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<14, 0<<14);
   aml_cbus_update_bits(ISA_TIMER_MUX, 3<<4, 0<<4);
   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<18, 0<<18);

   aml_write_cbus(ISA_TIMERC, 8000); 		//定时1000*1us*8
   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<14, 1<<14);
   aml_cbus_update_bits(ISA_TIMER_MUX, 3<<4, 0<<4);   //1US一个周期
   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<18, 1<<18); //使能定时器

   ret=request_irq(38, &timer_irq,IRQF_SHARED, "timerC",(void *)"timerC");

   return ret;
}



struct my_dev smg03_dev = 
{
   .LocReg_ptr = NULL,
   .LocCs1Data_ptr = NULL,
   .LocCs2Data_ptr = NULL,
};

struct class *test_class;
int test_major;

static int test_open(struct inode *inode, struct file *filp)
{
  struct my_dev *dev;

  //printk("get in test_open\n");
  dev = container_of(inode->i_cdev,struct my_dev,cdev);
  filp->private_data = dev;			
  return 0;
}

static int test_release(struct inode *inode,struct file *filp)
{
  return 0;
}
static ssize_t test_read(struct file *filp, char __user *buf, size_t count,
               loff_t *f_pos)
{
  return 0;
}
static ssize_t test_write(struct file *filp,const char __user *buf, size_t count,loff_t *f_pos)
{
   return 0;
}

static long test_ioctl(struct file *filp,unsigned int cmd, unsigned long arg)
{
  int ret = 0,i;
  struct data_struct* data;
  unsigned int size;
  unsigned int *ptr;
  unsigned int addr;
  unsigned short *KeyValue;
  unsigned short *ch_state;
  unsigned short ch_num;

  switch(cmd) 
  {
    case IOC_CPLD_READ:				//add by cfl at 2014-07-30
    {
	data = (struct data_struct*)arg;
      	if (data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
      	size = data->size;
      	ptr = (unsigned int*)(data->data);
      	addr = data->addr;
	for (i=0; i<size; i++){
		*(ptr+i) = read_local_data(addr);	
	}
	//printk("read cpld addr:0x%x, data:0x%x\n", addr, *ptr);
      	break;
    }

    case IOC_CPLD_WRITE:				//add by cfl at 2014-07-30
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
      	size = data->size;
      	ptr = (unsigned int*)(data->data);
      	addr = data->addr;
	for (i=0; i<size; i++){
		write_local_data(addr,*(ptr+i));
		}
      	break;
    }

    case IOC_MDIO_WRITE:				//add by cfl at 2014-07-30
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
      	size = data->size;
      	ptr = (unsigned int*)(data->data);
	//phyaddr = ((data->addr) >> 5)&0x1f;
	//regaddr = (data->addr)&0x1f;

	smi_write(((data->addr)>>5)&0x1f, (data->addr)&0x1f, *ptr);
      	break;
    }

    case IOC_MDIO_READ:				//add by cfl at 2014-07-30
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
      	size = data->size;
      	ptr = (unsigned int*)(data->data);
	//phyaddr = ((data->addr) >> 5)&0x1f;
	//regaddr = (data->addr)&0x1f;
	for (i = 0; i < size; i++)
		*(ptr+i) = smi_read(((data->addr)>>5)&0x1f, ((data->addr)&0x1f)+i);
      	break;
    }
	
    case IOC_SCANKEY:				//add by cfl at 2014-07-30
    {
	KeyValue=(unsigned short*)arg;	
      	*KeyValue=get_key_value();
      	break;
    }

    case IOC_FXS_RING:				
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
      	size = data->size;
	ch_num = data->addr;
	ch_state = (unsigned short *)data->data;
    	ring_enable[ch_num] = *ch_state; 	
	printk("fxs ch:%x RING:%x \n",ch_num, ring_enable[ch_num]);
      	break;
    }
    case IOC_FXS_GROUP_RING:				
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
      	size = data->size;
	ch_state = (unsigned short *)data->data;
    	for (i=0; i<MAX_CHANNELS; i+=4) {
		ring_enable[i+(data->addr*2)] = *ch_state; 	
		ring_enable[i+1+(data->addr*2)] = *ch_state; 	
	}
//	printk("Set Group %d RING\n",data->addr);
      	break;
    }

    case IOC_GET_FXS_STATE:
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
	size = data->size;
	ch_num = data->addr;
	ch_state = (unsigned short *)data->data;
	*ch_state = channel_state[ch_num];
//	printk("get channel %d state = %x\n",ch_num,*ch_state);
   	break;
    }
    case IOC_GET_FXS_GROUP_STATE:
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
	size = data->size;
	*ch_state = 0xff00;
	for( i=0; i<4; i++){
		*ch_state |= ( channel_state[i*8+(data->addr*2)]<<(i*2) );
		*ch_state |= ( channel_state[i*8+1+(data->addr*2)]<<(i*2+1) );
	}
	ch_state = (unsigned short *)data->data;
//	printk("Get Group %d state = %x\n",data->addr,*ch_state);
    	break;
    }

    case IOC_CODEC_IN:
    {
	data = (struct data_struct*)arg;
      	if(data == NULL || data->data == NULL){
	    	pr_err("%s:ERROR,pointer is not exist!\n",__func__);  
	    	return -1;
      	}
	size = data->size;
	codec_active_ch = data->addr;
	ch_state = (unsigned short *)data->data;
	if (*ch_state == 0) {
		codec_send_en = 0;
		codec_recv_en = 0;
		record_buf_to_file(codec_active_ch);
		record_buf_clear(codec_active_ch);
		}
	else if (*ch_state == 1) {			//codec, rx disable, tx enable
		codec_send_en = 1;
		codec_recv_en = 0;
		}
	else if (*ch_state == 2) {			//codec, rx enable, tx disable
		codec_send_en = 0;
		codec_recv_en = 1;
			
	}
	else if (*ch_state == 3) {			//codec, rx enable, tx enable
		codec_send_en = 1;
		codec_recv_en = 1;
	}
	printk("tdm ch: %x, send_en: %x, recv_en: %x\n", codec_active_ch, codec_send_en, codec_recv_en);
   	break;
    }
	
       default:
       return -ENOTTY;
  }
  return ret;
}

struct file_operations test_fops = {
  .owner = THIS_MODULE,
  .llseek = no_llseek,
  .read = test_read,
  .write = test_write,
  .unlocked_ioctl = test_ioctl,
  .open = test_open,
  .release = test_release,
};


static void test_setup_cdev(struct my_dev *dev)
{
  int err, devno = MKDEV(test_major,0);
  
  cdev_init(&dev->cdev,&test_fops);
  dev->cdev.owner = THIS_MODULE;
  dev->cdev.ops = &test_fops;
  err = cdev_add(&dev->cdev,devno,1);

  if(err)
      pr_err("Error: %d adding test device\n",err);
}

static void __exit test_cleanup(void)
{
  pr_debug(KERN_INFO "test_cleanup start!\n"); 

  cdev_del(&smg03_dev.cdev);	
  device_destroy(test_class, MKDEV(test_major,0));
  class_destroy(test_class);
  unregister_chrdev_region(MKDEV(test_major,0),1);

  aml_cbus_update_bits(ISA_TIMER_MUX, 1<<18, 0<<18);
  free_irq(38,(void *)"timerC");
  printk("8ms timer stoped!\n");   

  //send_record_pcm_exit();
  pcm_exit();

}


static int __init test_init(void)
{
  int result;
  dev_t dev;
  result = alloc_chrdev_region(&dev,0,1,"test"); 
  test_major = MAJOR(dev);

  printk("driver start!!\n\n" );
  if(result < 0)
  {
 	pr_err(KERN_INFO "char devs NO alloc failed!\n"); 
 	return result;
  }

  test_setup_cdev(&smg03_dev);
  test_class = class_create(THIS_MODULE,"test");
  device_create(test_class, NULL, MKDEV(test_major, 0), "TEST","test");
 
  /*config pinmux*/
  gpio_init();
  
  //printk("channel num = %x \n",channel_num);  
  send_record_pcm_init();
  pcm_init();

  memset(&ring_enable,0x0,MAX_CHANNELS);

  fxs_init();
  mdelay(1000);
  write_local_data(0x1c, 0xff);
  mdelay(1000);
  //rtk_switch_vlan_test(); 	//switch vlan
  printk("slot num = %x\n",read_local_data(0x1d));
  printk("cpld ver = %x\n",read_local_data(0x13));
  printk("device id = %x\n",read_local_data(0x14));
  printk("user id  = %x\n",read_local_data(0x15));
  printk("VER 0.00.24\n");   

  /*timer init*/
  timer_init();
  printk("Timer init done!\n" );

  return  0; 
}


module_init(test_init);
module_exit(test_cleanup);
MODULE_AUTHOR("San Huid ,Inc");
MODULE_LICENSE("GPL v2");

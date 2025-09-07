#include "include.h"

/* timerc */
#define ISA_TIMER_MUX                   0x2650
    /* 0xc1109940 */
#define ISA_TIMERC                      0x2653
   /* 0xc110994c */
#define ISA_TIMERE                      0x2655
   /* 0xc1109954 */


extern void aml_cbus_update_bits(unsigned int reg,unsigned int mask, unsigned int val);

unsigned int count=0;

static irqreturn_t timer_irq(int irq, void *data)
{
	/* unsigned int data32; */
   aml_write_cbus(ISA_TIMERC, 1000); //定时1000*1us

    count++;
	return IRQ_HANDLED;
}


static void __exit test_cleanup(void)
{
  aml_cbus_update_bits(ISA_TIMER_MUX, 1<<18, 0<<18);
  free_irq(38,(void *)"timerC");
  pr_debug(KERN_INFO "test_cleanup start!\n"); 
}



static int __init test_init(void)
{
   int ret=0;
   unsigned int i;
   unsigned int tmp[10];

   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<14, 0<<14);
   aml_cbus_update_bits(ISA_TIMER_MUX, 3<<4, 0<<4);
   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<18, 0<<18);

   aml_write_cbus(ISA_TIMERC, 1000); //定时1000*1us
   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<14, 1<<14);  
   aml_cbus_update_bits(ISA_TIMER_MUX, 3<<4, 0<<4);   //1US一个周期
   aml_cbus_update_bits(ISA_TIMER_MUX, 1<<18, 1<<18); //使能定时器
    
   ret=request_irq(38, &timer_irq,
                      IRQF_SHARED, "timerC",
                      (void *)"timerC");

   for(i=0;i<10;i++)
   {
	tmp[i]=count;
	mdelay(100);
   }
   for(i=0;i<10;i++)
   {
    printk("count=%d\n",tmp[i]);	   
   }

   return  ret; 
}


module_init(test_init);
module_exit(test_cleanup);
MODULE_AUTHOR("San Huid ,Inc");
MODULE_LICENSE("GPL");

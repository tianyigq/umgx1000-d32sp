#include "include.h"

#if 1
unsigned int delaytime_ns(unsigned int delaytime)
{	
	unsigned int i,count=0;
	for(i=0;i<=10*delaytime;i++)
		count++;
	return count;
}
#endif

struct timespec tstart,tend;
unsigned long ttime;
unsigned int *gpio_pin_mux_ptr;
unsigned int *ao_gpio_pin_mux_ptr;
unsigned int *gpio_ctl_reg_ptr;
unsigned int *ao_gpio_ctl_reg_ptr;
unsigned int *pcm_mclk_ptr;


unsigned int local_timeout_count;


void gpio_init(void)
{	
	printk("gpio_init!\n");
	/*config as gpio*/
	pcm_mclk_ptr = (unsigned int *)ioremap(0xc883c000+0x96*4,0x100);
	printk("%08x\n",pcm_mclk_ptr[0]);

	gpio_pin_mux_ptr = (unsigned int *)ioremap(GPIO_PIN_MUX_REG_BASE,GPIO_PIN_MUX_REG_MAP_SIZE);
	ao_gpio_pin_mux_ptr = (unsigned int *)ioremap(AO_GPIO_PIN_MUX_BASE,AO_GPIO_PIN_MUX_REG_MAP_SIZE);
	gpio_pin_mux_ptr[GPIO_PIN_MUX_REG5] = 0xf00000; //all pins in group X config as gpio except for PCM interface 
	gpio_pin_mux_ptr[GPIO_PIN_MUX_REG6] &= 0x1fffff; //all pins in group H config as gpio
	
	gpio_pin_mux_ptr[GPIO_PIN_MUX_REG4] &= 0xfcffffff; //GPIOZ_14 and GPIOZ_15 config as gpio
	gpio_pin_mux_ptr[GPIO_PIN_MUX_REG3] &= 0xffcfffff; //GPIOZ_14 and GPIOZ_15 config as gpio
	
	ao_gpio_pin_mux_ptr[AO_GPIO_PIN_MUX_REG0] &= 0x7e183800;//config ao_gpio_2-9 as gpio
	ao_gpio_pin_mux_ptr[AO_GPIO_PIN_MUX_REG2] &= 0xfffffffc;
	printk("configed all used gpio mux pins as gpio!\n");

	gpio_ctl_reg_ptr = (unsigned int *)ioremap(GPIO_CTL_REG_BASE,GPIO_CTL_REG_MAP_SIZE);
	ao_gpio_ctl_reg_ptr = (unsigned int *)ioremap(AO_GPIO_CTL_REG_BASE,AO_GPIO_CTL_REG_MAP_SIZE);
		
	/*config all pull enable*/
	gpio_ctl_reg_ptr[GPIOX_PULL_EN] |= 0x7ffff;
	gpio_ctl_reg_ptr[GPIOH_PULL_EN] |= 0x3fff0000;
//	gpio_ctl_reg_ptr[GPIOZ_PULL_EN] |= 0xc000;
	ao_gpio_ctl_reg_ptr[AO_GPIO_PULL_EN] |= 0x3fc;

	/*config all pull up*/
	gpio_ctl_reg_ptr[GPIOX_PULL] |= 0x7ffff;
	gpio_ctl_reg_ptr[GPIOH_PULL] |= 0x3fff0000;
//	gpio_ctl_reg_ptr[GPIOZ_PULL_EN] |= 0xc000;
	ao_gpio_ctl_reg_ptr[AO_GPIO_PULL] |=0x37c0000;

	/*direction init*/	
	local_init();
	//update_cpld_init();
	key_init();
	smibus_init();
//	test_gpio();
	
}

void test_gpio(void)
{	
	int i;
	for(i=0;i<20;i++){
		set_ao_gpio(LADDR0,0);
//		delaytime_ns(10);
		set_ao_gpio(LADDR1,0);
		msleep(1);
		set_ao_gpio(LADDR0,1);
//		delaytime_ns(10);
		set_ao_gpio(LADDR1,1);
		msleep(1);
	}
}

void gpio_tmp_test(void)
{
	int i;
	i=0;
	set_local_cs(1);
	set_local_wr(1);
	set_local_addr(0xff);
	set_local_data(0xff);
	set_gpioz(MDC_CPU,1);
	set_gpioz(MDIO_CPU,1);
	set_gpioh(nCPLD_EN,1);
	set_gpiox(CPLD_TCK,1);
	set_gpiox(CPLD_TDI,1);
	set_gpiox(CPLD_TMS,1);

}



void config_gpiox_out(unsigned int gpio)
{
	gpio_ctl_reg_ptr[GPIOX_OE] &= (~(1 << gpio));
}

void config_gpiox_in(unsigned int gpio)
{
	gpio_ctl_reg_ptr[GPIOX_OE] |= (1 << gpio);
}

void set_gpiox(unsigned int gpio,unsigned int bit_value)
{	
	gpio_ctl_reg_ptr[GPIOX_OUT] &= (~(1 << gpio));	//clear bit;
	gpio_ctl_reg_ptr[GPIOX_OUT] |= (bit_value << gpio);//set bit;
}

unsigned int get_gpiox(unsigned int gpio)
{	
	return (0x1 & (gpio_ctl_reg_ptr[GPIOX_IN] >> gpio)); 
}

void config_gpioh_out(unsigned int gpio)
{
	gpio_ctl_reg_ptr[GPIOH_OE] &=  ~(0x1 <<(20 + gpio));
}

void config_gpioh_in(unsigned int gpio)
{
	gpio_ctl_reg_ptr[GPIOH_OE] |=  0x1 << (20 + gpio );
}


void set_gpioh(unsigned int gpio,unsigned int bit_value)
{	
	gpio_ctl_reg_ptr[GPIOH_OUT] &= ~(0x1 << (20 + gpio));	//clear bit;
	gpio_ctl_reg_ptr[GPIOH_OUT] |= (bit_value << (20 + gpio ));//set bit;
}

unsigned int get_gpioh(unsigned int gpio)
{	
	if(gpio_ctl_reg_ptr[GPIOH_IN] & (0x1 << (20 + gpio)) )
		return 1;
	else
		return 0;
}

void config_ao_gpio_out(unsigned int gpio)
{
	ao_gpio_ctl_reg_ptr[AO_GPIO_OE] &= ~(0x1 << gpio);
}

void config_ao_gpio_in(unsigned int gpio)
{
	ao_gpio_ctl_reg_ptr[AO_GPIO_OE] |= (0x1 << gpio);
}

void set_ao_gpio(unsigned int gpio,unsigned int bit_value)
{	
	ao_gpio_ctl_reg_ptr[AO_GPIO_OUT] &= ~(0x1 << (16 + gpio));	//clear bit;
	ao_gpio_ctl_reg_ptr[AO_GPIO_OUT] |= (bit_value << (16 + gpio));//set bit;
}

unsigned int get_ao_gpio(unsigned int gpio)
{	
	if(ao_gpio_ctl_reg_ptr[AO_GPIO_IN] & ( 0x1 << gpio) )
		return 1;
	else
		return 0;
}


void config_gpioz_out(unsigned int gpio)
{
	gpio_ctl_reg_ptr[GPIOZ_OE] &= ~( 0x1 << gpio);
}

void config_gpioz_in(unsigned int gpio)
{
	gpio_ctl_reg_ptr[GPIOZ_OE] |= ( 0x1 << gpio );
}


void set_gpioz(unsigned int gpio,unsigned int bit_value)
{	
	gpio_ctl_reg_ptr[GPIOZ_OUT] &= ~( 0x1 << gpio);	//clear bit;
	gpio_ctl_reg_ptr[GPIOZ_OUT] |= ( bit_value << gpio );//set bit;
}

unsigned int get_gpioz(unsigned int gpio)
{	
	if(gpio_ctl_reg_ptr[GPIOZ_IN] & ( 0x1 << gpio) )
		return 1;
	else
		return 0;
}


/*local func define*/

void local_init(void)
{
	/*direction init*/
	set_localdata_as_output();
	set_localaddr_as_output();	
	config_gpiox_out(LCS);
	config_gpioh_out(LWR);
	config_gpioh_in(LREADY);
	/*defult value*/
	set_local_addr(0xff);
	set_local_data(0xff);
	set_local_wr(1);
	set_local_cs(1);
}

int write_local_data(unsigned int addr, unsigned int data)
{	
	//unsigned int ready_flag=1;

	//local_timeout_count = 0;
	set_local_data(data);				//set ldata
	set_local_addr(addr);				//set laddr
//	set_local_data(data);				//set ldata
	gpio_ctl_reg_ptr[GPIOX_OE] &= 0xffffef40;	//set ldata output
	gpio_ctl_reg_ptr[GPIOX_OUT] &= 0xdfff;		//set lcs low
/*	
	ready_flag = get_local_ready();
	while(ready_flag){
		ndelay(1);
		ready_flag = get_local_ready();		//get ready status
		local_timeout_count++;
		if(local_timeout_count==0xfff)
			break;
	}
*/
	udelay(3);
	gpio_ctl_reg_ptr[GPIOX_OUT] |= 0x2000;		//set lcs high
/*	if ((ready_flag = get_local_ready()))
		return 0;
	udelay(10);
*/
	return 0;

//	getnstimeofday(&tend);
//	ttime=(tend.tv_nsec-tstart.tv_nsec);
//	if(ttime>2500)
//		printk("time taken %ld ns\n",ttime);
//	printk("local_timeout_count = %x\n",local_timeout_count);
	//printk("w---%x\n",data);
}

unsigned int read_local_data(unsigned int addr)
{
	unsigned int tmp;
	//unsigned int ready_flag=1;
	local_timeout_count = 0;

	gpio_ctl_reg_ptr[GPIOH_OUT] &= 0xfbffffff;	//set lwr low	
	gpio_ctl_reg_ptr[GPIOX_OE] |= 0x10bf;		//set ldata input
	set_local_addr(addr);				//set local addr
	gpio_ctl_reg_ptr[GPIOX_OUT] &= 0xdfff;		//set lcs low
/*	
	ready_flag = get_local_ready();			//get ready status

	while(ready_flag){
		ndelay(1);
		ready_flag = get_local_ready();		//get ready status
		local_timeout_count++;
		if(local_timeout_count==0xff)
			break;
	}
*/
	udelay(8);
	tmp = get_local_data();
	gpio_ctl_reg_ptr[GPIOX_OUT] |= 0x2000;		//set lcs high
	gpio_ctl_reg_ptr[GPIOH_OUT] |= 0x4000000;	//set lwr high
//	getnstimeofday(&tend);
//	ttime=(tend.tv_nsec-tstart.tv_nsec);
//	if(ttime>2500)
//		printk("time taken %ld ns\n",ttime);
//	printk("local_timeout_count = %x\n",local_timeout_count);
	//printk("r---%x\n",tmp);
	return tmp;
}


void set_localdata_as_output(void)
{
	gpio_ctl_reg_ptr[GPIOX_OE] &= 0xffffef40;	
}

void set_localdata_as_input(void)
{
	gpio_ctl_reg_ptr[GPIOX_OE] |= 0x10bf;	
}

void set_local_data(unsigned int ldata)
{	
	unsigned int tmp,tmp1;
	tmp1 = ao_gpio_ctl_reg_ptr[AO_GPIO_OUT] & 0xffffef40;
	tmp = (ldata & 0x3f) | ((ldata & 0x40) << 1) | ((ldata & 0x80) << 5);
	tmp |= tmp1;
	gpio_ctl_reg_ptr[GPIOX_OUT] = tmp;
}

unsigned int get_local_data(void)
{
	unsigned int tmp;
	//printk("gpiox_data =%x\n",gpio_ctl_reg_ptr[GPIOX_IN]);
	tmp = gpio_ctl_reg_ptr[GPIOX_IN];
	return (tmp&0x3f) | ((tmp&0x80) >> 1) | ((tmp&0x1000) >> 5);
}

void set_localaddr_as_output(void)
{
	ao_gpio_ctl_reg_ptr[AO_GPIO_OE] &= 0xfffffc8f;	
}

void set_local_addr(unsigned int laddr)
{
	unsigned int tmp,tmp1;
	tmp1 = ao_gpio_ctl_reg_ptr[AO_GPIO_OUT];
	tmp1 &= 0xfc8fffff;
	tmp = ((laddr & 0x18) << 21) | ((laddr & 0x7) << 20);
	tmp |= tmp1; 
//	ao_gpio_ctl_reg_ptr[AO_GPIO_OUT] &= 0xfc8fffff;
	ao_gpio_ctl_reg_ptr[AO_GPIO_OUT] = tmp;
}

void set_local_cs(unsigned int lcs)
{	
	if(lcs)
		gpio_ctl_reg_ptr[GPIOX_OUT] |= 0x2000;
	else
		gpio_ctl_reg_ptr[GPIOX_OUT] &= 0xdfff;
}

void set_local_wr(unsigned int wr)
{
	if(wr){
		gpio_ctl_reg_ptr[GPIOH_OUT] |= 0x4000000;
//		set_localdata_as_output();
		}
	else{
                gpio_ctl_reg_ptr[GPIOH_OUT] &= 0xfbffffff;
//                set_localdata_as_input();
		}
}

bool get_local_ready(void)
{
	unsigned int tmp;
	tmp = gpio_ctl_reg_ptr[GPIOH_IN] & 0x8000000;
//	if(gpio_ctl_reg_ptr[GPIOH_IN] & 0x8000000)
	if(tmp)
		return 1;
	else 
		return 0;
}


/*fac key detect */
void key_init(void)
{
	config_gpiox_in(KEY);		
}
unsigned int get_key_value(void)
{
	if(gpio_ctl_reg_ptr[GPIOX_IN] & 0x10000){
		printk("Key down!\n");
		return 0;
	}
	else
		return 1;
}

/*SMI bus for PHY and SWITCH*/
void smibus_init(void)
{	int i;
	config_gpioz_out(MDC_CPU);
	config_gpioz_out(MDIO_CPU);
	set_gpioz(MDC_CPU,0);
	set_gpioz(MDIO_CPU,1);
	//printk("switch id = %x\n",smi_read(0x18, 0x3));
/*	for(i=0x18;i<0x1c;i++){
		smi_write(i,0x160,0x53);
		smi_write(i,0x16,0x8053);
		mdelay(1);
	}
*/
}

void smi_write(unsigned int smi_addr, unsigned int reg_addr, unsigned int reg_data)
{
	int i;
	unsigned int tmp;
	unsigned int send_val;
	/*start =01,write opp = 01*/	
	send_val = 0x50020000 | (smi_addr << 23) | (reg_addr << 18) | (reg_data);

	set_gpioz(MDIO_CPU,1);
	for(i=0;i<32;i++){
		udelay(1);
		set_gpioz(MDC_CPU,1);
		udelay(1);
		set_gpioz(MDC_CPU,0);
	}

	/*start send*/
	for(i=0;i<32;i++){
		tmp = (send_val >> (31-i)) & 0x1;	//msb first
		set_gpioz(MDIO_CPU,tmp);
		udelay(1);
		set_gpioz(MDC_CPU,1);
		udelay(1);
		set_gpioz(MDC_CPU,0);
	}
	
	/*end*/
	udelay(1);
	set_gpioz(MDIO_CPU,1);
//	printk("smi_write: smi_addr = %x, reg_addr = %x, reg_data = %x\n",smi_addr,reg_addr,reg_data);
}

unsigned int smi_read(unsigned smi_addr, unsigned int reg_addr)
{
	int i;
	unsigned int tmp;
	unsigned int send_val;
	unsigned int recv_val = 0;
	/*start =01, read opp = 10*/
	send_val = 0x1800 | (smi_addr << 5) | (reg_addr);
	
	set_gpioz(MDIO_CPU,1);
	for(i=0;i<32;i++){
		udelay(1);
		set_gpioz(MDC_CPU,1);
		udelay(1);
		set_gpioz(MDC_CPU,0);
	}

	/*start send*/
	for(i=0;i<14;i++){
		tmp = (send_val >> (13-i)) & 0x1;	
		set_gpioz(MDIO_CPU,tmp);
		udelay(1);
		set_gpioz(MDC_CPU,1);
		udelay(1);
		set_gpioz(MDC_CPU,0);	
	}	
	/*change MDIO as input ,wait recv*/
	config_gpioz_in(MDIO_CPU);
	udelay(1);
	set_gpioz(MDC_CPU,1);
	udelay(1);
        set_gpioz(MDC_CPU,0);
	udelay(1);
        set_gpioz(MDC_CPU,1);
	udelay(1);
        set_gpioz(MDC_CPU,0);
	/*start recv*/
	for(i=0;i<16;i++){
		udelay(1);
		tmp = get_gpioz(MDIO_CPU);
		recv_val |= tmp << (15-i);
		set_gpioz(MDC_CPU,1);
		udelay(1);
		set_gpioz(MDC_CPU,0);		
	}
	/*change MDIO as output*/
	udelay(1);
	set_gpioz(MDIO_CPU,1);
	config_gpioz_out(MDIO_CPU);
//	printk("smi_read: smi_addr = %x, reg_addr = %x, reg_data = %x\n",smi_addr,reg_addr,recv_val);
	return recv_val;
}

/*update cpld*/
void update_cpld_init(void)
{
	config_gpioh_out(nCPLD_EN);
	config_gpiox_out(CPLD_TCK);
	config_gpiox_in(CPLD_TDO);
	config_gpiox_out(CPLD_TDI);
	config_gpiox_out(CPLD_TMS);
	
	set_gpioh(nCPLD_EN,1);
	set_gpiox(CPLD_TCK,1);
	set_gpiox(CPLD_TDI,1);
	set_gpiox(CPLD_TMS,1);

}



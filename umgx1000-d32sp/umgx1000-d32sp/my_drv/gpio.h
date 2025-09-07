#ifndef __GPIO_H__
#define __GPIO_H__

/*normal gpio pin mux control*/
#define GPIO_PIN_MUX_REG_BASE	0xc88344b0
#define GPIO_PIN_MUX_REG_MAP_SIZE 0x100
#define GPIO_PIN_MUX_REG0	0x0
#define GPIO_PIN_MUX_REG1	0x1
#define GPIO_PIN_MUX_REG2	0x2
#define GPIO_PIN_MUX_REG3	0x3
#define GPIO_PIN_MUX_REG4	0x4
#define GPIO_PIN_MUX_REG5	0x5
#define GPIO_PIN_MUX_REG6	0x6
#define GPIO_PIN_MUX_REG7	0x7
#define GPIO_PIN_MUX_REG8	0x8
#define GPIO_PIN_MUX_REG9	0x9

/*always on gpio pin mux control*/
#define AO_GPIO_PIN_MUX_BASE 	0xc8100014
#define AO_GPIO_PIN_MUX_REG_MAP_SIZE 0x10
#define AO_GPIO_PIN_MUX_REG0	0x0
#define AO_GPIO_PIN_MUX_REG2	0x1

/*normal gpio control reg*/
#define GPIO_CTL_REG_BASE	0xc8834400
#define GPIO_CTL_REG_MAP_SIZE	0x200

#define GPIOX_OE 	(0x18)
#define GPIOX_OUT 	(0x19)
#define GPIOX_IN 	(0x1a)
#define GPIOX_PULL	(0x3e)
#define GPIOX_PULL_EN	(0x4c)

#define GPIOH_OE	(0xf)
#define GPIOH_OUT	(0x10)
#define GPIOH_IN	(0x11)
#define GPIOH_PULL	(0x3b)
#define GPIOH_PULL_EN	(0x49)

#define GPIOZ_OE	(0x15)
#define GPIOZ_OUT	(0x16)
#define GPIOZ_IN	(0x17)
#define GPIOZ_PULL	(0x3d)
#define GPIOZ_PULL_EN	(0x4b)
/*always on gpio reg*/
#define AO_GPIO_CTL_REG_BASE	0xc8100024
#define AO_GPIO_CTL_REG_MAP_SIZE 0x10

#define AO_GPIO_OE	0x0
#define AO_GPIO_OUT	0x0
#define AO_GPIO_IN	0x1
#define AO_GPIO_PULL	0x2
#define AO_GPIO_PULL_EN	0x2

enum GPIOX {
		GPIOX_0 = 0,
		GPIOX_1,
		GPIOX_2,
		GPIOX_3,
		GPIOX_4,
		GPIOX_5,
		GPIOX_7 = 7,
		GPIOX_12 = 12,
		GPIOX_13,
		GPIOX_14,
		GPIOX_15,
		GPIOX_16,
		GPIOX_17,
		GPIOX_18
	};

enum GPIOH {
		GPIOH_6 = 6,
		GPIOH_7,
		GPIOH_8
	};

enum GPIOZ {
		GPIOZ_14 = 14,
		GPIOZ_15
	};

enum AO_GPIO {
		AO_GPIO_4 = 4,
		AO_GPIO_5,
		AO_GPIO_6,
		AO_GPIO_8 = 8,
		AO_GPIO_9
	};

/*cpu key detect*/
#define KEY GPIOX_16

/*config switch*/
#define MDC_CPU		GPIOZ_15
#define MDIO_CPU 	GPIOZ_14

/*cpld update*/
#define nCPLD_EN 	GPIOH_8
#define CPLD_TCK 	GPIOX_14
#define CPLD_TDO 	GPIOX_15
#define CPLD_TDI 	GPIOX_17
#define CPLD_TMS 	GPIOX_18

/*local*/
#define LADDR0		AO_GPIO_4
#define LADDR1		AO_GPIO_5
#define LADDR2		AO_GPIO_6
#define LADDR3		AO_GPIO_8
#define LADDR4		AO_GPIO_9

#define LDATA0 	GPIOX_0
#define LDATA1 	GPIOX_1
#define LDATA2 	GPIOX_2
#define LDATA3 	GPIOX_3
#define LDATA4 	GPIOX_4
#define LDATA5 	GPIOX_5
#define LDATA6 	GPIOX_7
#define LDATA7 	GPIOX_12

#define LCS 	GPIOX_13
#define LWR 	GPIOH_6
#define LREADY 	GPIOH_7


/**************  function  *****************/
void gpio_init(void);
unsigned int delay_ns(unsigned int ns);
void test_gpio(void);
void gpio_tmp_test(void);

void config_gpiox_out(unsigned int gpio);
void config_gpiox_in(unsigned int gpio);
void set_gpiox(unsigned int gpio,unsigned int bit_value);
unsigned int get_gpiox(unsigned int gpio);

void config_gpioh_out(unsigned int gpio);
void config_gpioh_in(unsigned int gpio);
void set_gpioh(unsigned int gpio,unsigned int bit_value);
unsigned int get_gpioh(unsigned int gpio);

void config_ao_gpio_out(unsigned int gpio);
void config_ao_gpio_in(unsigned int gpio);
void set_ao_gpio(unsigned int gpio,unsigned int bit_value);
unsigned int get_ao_gpio(unsigned int gpio);

void config_gpioz_out(unsigned int gpio);
void config_gpioz_in(unsigned int gpio);
void set_gpioz(unsigned int gpio,unsigned int bit_value);
unsigned int get_gpioz(unsigned int gpio);

void local_init(void);
int write_local_data(unsigned int addr, unsigned int data);
unsigned int read_local_data(unsigned int addr);
void set_localdata_as_output(void);
void set_localdata_as_input(void);
void set_local_data(unsigned int ldata);
unsigned int get_local_data(void);
void set_localaddr_as_output(void);
void set_local_addr(unsigned int laddr);
void set_local_cs(unsigned int lcs);
void set_local_wr(unsigned int wr);
bool get_local_ready(void);

void key_init(void);
unsigned int get_key_value(void);

void smibus_init(void);
void smi_write(unsigned int smi_addr, unsigned int reg_addr, unsigned int reg_data);
unsigned int smi_read(unsigned smi_addr, unsigned int reg_addr);

void update_cpld_init(void);




#endif




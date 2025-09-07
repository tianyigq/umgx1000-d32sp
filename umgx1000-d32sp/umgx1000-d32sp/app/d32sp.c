#include <stdio.h>
#include <sys/ioctl.h>
#include <netdb.h>
#include <net/if.h>
#include <arpa/inet.h>

#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/types.h>

#include <pthread.h>

#define MY_DEV  "/dev/test"


#define BUF_MAX_SIZE (0x1000)

#define	MAX_CHANNELS	32

struct data_struct
{
 unsigned int addr;
 unsigned short *data;
 unsigned int size;
};

struct data_struct data;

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

uint8_t buf[BUF_MAX_SIZE];
pthread_mutex_t my_lock;                                                  

/************************************CPLD Ctrl Reg************************************/
#define	SPI_MODE_READ	0x30
#define	SPI_MODE_WRITE	0x20

#define SPI_BUS_REGADDR	0x02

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

#define led_off 	0x0
#define led_on 		0x1
#define led_slow_blink 	0x2
#define led_fast_blink 	0x3

int fd;

uint16_t CpldVersion,CpldDeviceMode;



void scanf_in_hex(uint32_t *value)
{
  char scan_buf[50];

 memset(scan_buf, 0, sizeof(scan_buf));
  /* get string */
  fgets(scan_buf, 10, stdin);
  	//printf("%s\n",scan_buf);
  if(scan_buf != NULL)
  {
    	sscanf(scan_buf,"%x",value);
	//printf("=== %s\npls input cmd\n", *value);
  }
}

void WriteCpldData(uint32_t addr , uint16_t usWdata)
{
  	int ret;
	uint16_t *p16;
		
  	data.addr = addr;
  	data.size = 1;
  	data.data = &usWdata;
	pthread_mutex_lock(&my_lock);
	ret = ioctl(fd,IOC_CPLD_WRITE,&data);
	pthread_mutex_unlock(&my_lock);
	if(ret!=0)
  	{
    		printf("write error at %x ,data=%x",addr ,usWdata);
  	}
}

uint16_t ReadCpldData(uint32_t addr , uint16_t *usRdata)
{
  
	int ret;

	*usRdata = 0xffff;
    	data.addr = addr;
    	data.size = 1;
    	data.data = usRdata;
	pthread_mutex_lock(&my_lock);
	ret = ioctl(fd,IOC_CPLD_READ,&data);
	pthread_mutex_unlock(&my_lock);
	if(ret!=0)
  	{
    		printf("read error at %x ,data=%x",addr);
  	}
	return *usRdata;
}


uint16_t Read_spi(uint8_t channel, uint8_t regaddr, uint16_t *rdata)
{
	uint8_t	 modnum;

	modnum = channel / 0x8 + SPI_BUS_REGADDR;
	if (channel <= MAX_CHANNELS && channel >= 0) {
		WriteCpldData(modnum, SPI_MODE_READ);
		usleep(100000);
		if (regaddr >=0 && regaddr < 0x1f)
			WriteCpldData(modnum, regaddr);
		usleep(100000);
		ReadCpldData(modnum, rdata);
	}
//	printf("read data = %x \n",*rdata);
	return *rdata;
	
}

void Write_spi(uint8_t channel, uint8_t regaddr, uint16_t wdata)
{
	uint8_t	 modnum;

	modnum = channel / 0x8 + SPI_BUS_REGADDR;
	if (channel <= MAX_CHANNELS && channel >= 0) {
		WriteCpldData(modnum, SPI_MODE_WRITE);
		usleep(100000);
		if (regaddr >= 0 && regaddr < 0x1f)
			WriteCpldData(modnum, regaddr);
		usleep(100000);
		WriteCpldData(modnum, wdata);
	}
	
	return;
}

void read_cpld_test(void)
{	
	uint16_t addr;
	uint32_t temp_addr;
	uint16_t reg_data;

	printf("\r\ninput addr:0x");
	scanf_in_hex(&temp_addr);
	addr=(uint16_t)temp_addr;
	ReadCpldData(temp_addr,&reg_data);
	printf("reg(%x) = %x\n",addr,reg_data);
}

void write_cpld_test(void)
{	
	uint16_t addr;
	uint16_t reg_data;
	uint32_t temp_addr;
	uint32_t tmp_data;

	printf("\r\ninput addr:0x");
	scanf_in_hex(&temp_addr);
	
	printf("\r\ninput data:0x");
	scanf_in_hex(&tmp_data);
	addr=(uint16_t)temp_addr;
	reg_data=(uint16_t)tmp_data;
//	WriteCpldData(addr,reg_data);
	WriteCpldData(temp_addr,reg_data);
}


void Channel_Led_ModeSet(uint16_t channel, uint8_t mode)
{
	uint16_t led_set = 0;
	
	if (channel < 0 || channel > MAX_CHANNELS)
		return;
	if(mode >= 0 && mode <= 3) {		/*mode=0->off;1->on;2->fast shrink;3->low shrink. */
		led_set = (uint16_t)(channel<<2 | mode);//start from 0 to 31
		WriteCpldData(LED_HBL_REG, led_set);
	}
}

void Channel_Led_Run(uint16_t channel, uint16_t mode)
{
	uint16_t led_set;
	
	if (channel < 0 || channel > MAX_CHANNELS)
		return;
	if(mode >= 0 && mode <= 3) {		/*mode=0->off;1->on;2->fast shrink;3->low shrink. */
		led_set = (uint16_t)(channel<<2 | mode);//start from 0 to 31
		WriteCpldData(LED_CTRL_REG, led_set);
	}
}

void *Key_ScanThread(void *arg)
{
  uint16_t KeyValue;

  while(1)
  {
	ioctl(fd,IOC_SCANKEY,&KeyValue);
	if(!KeyValue)
	{
	   	printf("Key Down\n");
	   	usleep(150000);
	}
	usleep(50000);	
  }
  return((void *)0);
}

int Ring_Fxs(uint16_t channel_num, uint16_t ring_enable)
{
	int ret = -1;
	
	if (channel_num > MAX_CHANNELS || channel_num < 0)
		return ret;
	if (ring_enable > 0x2 || ring_enable < 0)
		return ret;
	data.addr = channel_num;
	data.size = 1;
	data.data = (uint16_t *)&ring_enable;
	ret = ioctl(fd, IOC_FXS_RING, &data);
	if (ret != 0)
		return ret;
	return 0;
}

int Codec_Fxs(uint16_t channel, uint16_t state)
{
	int ret = -1;
	
	if (channel > MAX_CHANNELS || channel < 0)
		return ret;
	if (state > 0x2 || state < 0)
		return ret;
	data.addr = channel;
	data.size = 1;
	data.data = (uint16_t *)&state;
	if ((ret = ioctl(fd, IOC_CODEC_IN, &data)) != 0)
		return ret;
	return 0;
}

uint16_t Get_Fxs_state(uint16_t channel_num)
{
	uint16_t channel_state = 0xffff;
	
	data.addr = channel_num;
	data.size = 1;
	data.data = &channel_state;
	ioctl(fd,IOC_GET_FXS_STATE,&data);

	return (channel_state);
}

void Ring_Fxs_Group(uint16_t fxs_group, uint16_t ring_enable)
{
	data.addr = fxs_group;
	data.size = 1;
	data.data = &ring_enable;
	ioctl(fd,IOC_FXS_GROUP_RING,&data);	
}

uint8_t Get_Fxs_Group_state(uint16_t fxs_group,uint16_t *fxs_group_state)
{

	data.addr = fxs_group;
	data.size = 1;
	data.data = fxs_group_state;
	ioctl(fd,IOC_GET_FXS_GROUP_STATE,&data);
//	printf("get group %d state = %x\n",fxs_group,*fxs_group_state & 0xff);
	return (*fxs_group_state & 0xff);

}


void get_cpld_mesg(void)
{	
	uint16_t cpld_ver,usr_id,deviceid_l, deviceid_h;
	printf("start read all cpld message!\n");
	ReadCpldData(0x13,&cpld_ver);
	ReadCpldData(0x14,&deviceid_l);
	ReadCpldData(0x1b,&deviceid_h);
	ReadCpldData(0x15,&usr_id);
	printf("cpld_ver is 0x%02x!\n",cpld_ver);
	printf("device_id is 0x%04x!\n",(deviceid_h<<8)|deviceid_l);
	printf("usr_id is 0x%02x!\n",usr_id);
	
}


void debug_menu_print(void)
{
  printf("rdx----- ( read cpld(addr, data) ) \n");
  printf("wrx----- ( write cpld(addr, *data) ) \n");
  printf("rds----- ( read spi(ch, reg, *data) ) \n");
  printf("wrs----- ( write spi(ch, reg, data) ) \n");
  printf("ring---- ( fxs ring(channel, state)) \n");
  printf("gets---- ( get fxs state(channel)) \n");
  printf("codec--- ( ch codec sets(ch, en)) \n");
  printf("key----- ( key thread( )) \n");
  printf("ver----- ( print cpld version()) \n");
}


int 
main(int argc, char *argv[])
{
  	int ret;
  	//int socket_fd;
	uint16_t addr;
	uint16_t data;
	uint8_t ch_state;
	//err=system("insmod smg3test.ko");
	//sleep(3);
	system("mdev -s");
	usleep(100000);

   	fd = open(MY_DEV,O_RDWR);
      	if(fd ==-1)
      	{
	    	printf("error,open %s\n",MY_DEV);   
    	 	exit(1);
      	}
	pthread_mutex_init(&my_lock,NULL);	

		if(argc < 2) {
			debug_menu_print();
			return -1;
		}
		else {
				if(strcmp(argv[1], "wrx") == 0) { 
					addr = strtoul(argv[2], NULL, 16); 
					data = strtoul(argv[3], NULL, 16); 
					WriteCpldData(addr, data);
					printf("write cpld addr: 0x%x to data: 0x%x\n", addr, data);
				}
				else if(strcmp(argv[1], "rdx") == 0) {
					addr = strtoul(argv[2], NULL, 16); 
					ReadCpldData(addr, &data);
					printf("read cpld addr= 0x%x and data = 0x%x\n", addr, data);
				}
				else if(strcmp(argv[1], "wrs") == 0) {
					ch_state = strtoul(argv[2], NULL, 16); 
					addr = strtoul(argv[3], NULL, 16); 
					data = strtoul(argv[4], NULL, 16);
				        Write_spi(ch_state, addr, data);	
				}
				else if(strcmp(argv[1], "rds") == 0) {
					ch_state = strtoul(argv[2], NULL, 16); 
					addr = strtoul(argv[3], NULL, 16); 
					Read_spi(ch_state, addr, &data);
					printf("read spi ch=0x%x, reg=0x%x, data=0x%x\n", ch_state, addr, data);
				}
				else if(strcmp(argv[1], "ring") == 0) {
					addr = strtoul(argv[2], NULL, 16); 
					data = strtoul(argv[3], NULL, 16); 				/* sscanf(argv[3], "%x", &data); */
					printf("channel : 0x%x;  state: 0x%x\n", addr, ch_state);
					Ring_Fxs(addr, data);
				}
				else if(strcmp(argv[1], "codec") == 0) {
					addr = strtoul(argv[2], NULL, 16); 
					data = strtoul(argv[3], NULL, 16); 
					printf("codec channel : 0x%x;  state: 0x%x\n", addr, data);
					Codec_Fxs(addr, data);
				}
				else if(strcmp(argv[1], "gets") == 0) {
					addr = strtoul(argv[2], NULL, 16); 
					ch_state = (uint8_t)Get_Fxs_state(addr);
					printf("channel : 0x%x;  state: 0x%x\n", addr, ch_state);
				}
				else if(strcmp(argv[1], "ver") == 0) {
					get_cpld_mesg();
				}
				else if(strcmp(argv[1], "key") == 0) {
					pthread_t	key_tid;
					if(ret = pthread_create(&key_tid, NULL, Key_ScanThread, NULL) != 0)
						printf("create key thread fail: %x\n", ret);
					sleep(1);
				}
				else
					debug_menu_print();
			}
		

		close(fd);
  		return 0;
}



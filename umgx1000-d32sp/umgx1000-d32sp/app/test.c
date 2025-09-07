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
#define MY_DEV  "/dev/test"
#include <pthread.h>


#define BUF_MAX_SIZE (0x1000)

#if 1
typedef unsigned char  u8;
typedef unsigned short u16;
typedef unsigned long  u32;
#endif

struct data_struct
{
 unsigned int addr;
 unsigned short *data;
 unsigned int size;
};

struct data_struct data;

#define TEST_IOC_MAGIC    'I'
#define IOC_CPLD_READ               	_IOR(TEST_IOC_MAGIC,2,struct data_struct*)
#define IOC_CPLD_WRITE              	_IOW(TEST_IOC_MAGIC,3,struct data_struct*)
#define IOC_SCANKEY                     _IOR(TEST_IOC_MAGIC,4,struct data_struct*)
#define IOC_MDIO_WRITE			_IOW(TEST_IOC_MAGIC,5,struct data_struct*)
#define IOC_MDIO_READ			_IOR(TEST_IOC_MAGIC,6,struct data_struct*)
#define IOC_FXS_RING                    _IOW(TEST_IOC_MAGIC,7,struct data_struct*)
#define IOC_GET_FXS_STATE               _IOR(TEST_IOC_MAGIC,8,struct data_struct*)
#define IOC_FXS_GROUP_RING              _IOW(TEST_IOC_MAGIC,9,struct data_struct*)
#define IOC_GET_FXS_GROUP_STATE         _IOR(TEST_IOC_MAGIC,10,struct data_struct*)

unsigned char buf[BUF_MAX_SIZE];
pthread_mutex_t my_lock;                                                  

#define led_off 	0x0
#define led_on 		0x1
#define led_slow_blink 	0x2
#define led_fast_blink 	0x3

int fd;
u16 CpldVersion,CpldDeviceMode;

void PMC_SCANF_HEX(u32 *value)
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

void WriteCpldData(u32 addr , u16 usWdata)
{
  	int ret;
	u16 *p16;
		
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

u16 ReadCpldData(u32 addr , u16 *usRdata)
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




u16 Read_spi(u16 channel_num)
{
	u16 read_data;
	ReadCpldData((channel_num/2)+1,&read_data);
//	printf("read data = %x \n",read_data);
	return read_data;
	
}

void Write_spi(u16 channel_num, u16 write_data)
{
	WriteCpldData((channel_num/2)+1,write_data);
}


void read_cpld_test(void)
{	
	u16 addr;
	u32 temp_addr;
	u16 reg_data;
	printf("\r\ninput addr:0x");
	PMC_SCANF_HEX(&temp_addr);
	addr=(u16)temp_addr;
	ReadCpldData(temp_addr,&reg_data);
	printf("reg(%x) = %x\n",addr,reg_data);
}

void write_cpld_test(void)
{	
	u16 addr;
	u16 reg_data;
	u32 temp_addr;
	u32 tmp_data;
	printf("\r\ninput addr:0x");
	PMC_SCANF_HEX(&temp_addr);
	
	printf("\r\ninput data:0x");
	PMC_SCANF_HEX(&tmp_data);
	addr=(u16)temp_addr;
	reg_data=(u16)tmp_data;
//	WriteCpldData(addr,reg_data);
	WriteCpldData(temp_addr,reg_data);
}


void CHANNEL_LED_MODE_SET(u32 CHANNEL_NUM, u32 MODE)
{
	u16 led_set;
	led_set = (u16)(CHANNEL_NUM<<2 | MODE);//start from 0 to 31

	WriteCpldData(0x18,led_set);
}

void Rst_Init()
{
	u16 led;
	WriteCpldData(0x0,0x0);// 拉低前8个模块的复位信号
	WriteCpldData(0x1,0x0);// 拉低后8个模块的复位信号
	usleep(100000);
	WriteCpldData(0x0,0xff);// 释放所有模块的复位
	WriteCpldData(0x1,0xff);// 释放所有模块的复位	
	usleep(100000);
}

void Led_Run()
{

   	WriteCpldData(0x12,0x00);
	usleep(500000);
   	WriteCpldData(0x12,0x03);
	usleep(500000);
}

u16 *Key_ScanThread(void *arg)
{
  u16 KeyValue;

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
  return 0;
}

void Ring_Fxs(u8 channel_num, u16 ring_enable)
{
	data.addr = channel_num;
	data.size = 1;
	data.data = &ring_enable;
	ioctl(fd,IOC_FXS_RING,&data);
}

u16 Get_Fxs_state(u16 channel_num)
{
	u16 *channel_state;
	data.addr = channel_num;
	data.size = 1;
	data.data = channel_state;
	ioctl(fd,IOC_GET_FXS_STATE,&data);
	return *channel_state;
}

void Ring_Fxs_Group(u16 fxs_group, u16 ring_enable)
{
	data.addr = fxs_group;
	data.size = 1;
	data.data = &ring_enable;
	ioctl(fd,IOC_FXS_GROUP_RING,&data);	
}

u8 Get_Fxs_Group_state(u16 fxs_group,u16 *fxs_group_state)
{

	data.addr = fxs_group;
	data.size = 1;
	data.data = fxs_group_state;
	ioctl(fd,IOC_GET_FXS_GROUP_STATE,&data);
//	printf("get group %d state = %x\n",fxs_group,*fxs_group_state & 0xff);
	return (*fxs_group_state & 0xff);

}



void all_fxs_send_test(void)
{	
	unsigned int i;
	unsigned char max_ring_num;
	u16 fxs_group_state0,fxs_group_state1,fxs_group_state2,fxs_group_state3;

	Ring_Fxs(7,1);

#if 0
	while(1){
		while(Get_Fxs_Group_state(0,&fxs_group_state0)){sleep(1);}
//		sleep(1);
		printf("Group 0 start ring!\n");
		Ring_Fxs_Group(0,1);
		while(Get_Fxs_Group_state(0,&fxs_group_state0)==0x0){sleep(2);}
		printf("Group 0 already picked up!\n");

		while(Get_Fxs_Group_state(1,&fxs_group_state1)){sleep(1);}
//		sleep(1);
		printf("Group 1 start ring!\n");
		Ring_Fxs_Group(1,1);
		while(Get_Fxs_Group_state(1,&fxs_group_state1)==0x0){sleep(2);}
		printf("Group 1 already picked up!\n");

		while(Get_Fxs_Group_state(2,&fxs_group_state2)){sleep(1);}
//		sleep(1);
		printf("Group 2 start ring!\n");
		Ring_Fxs_Group(2,1);
		while(Get_Fxs_Group_state(2,&fxs_group_state2)==0x0){sleep(2);}
		printf("Group 2 already picked up!\n");

		while(Get_Fxs_Group_state(3,&fxs_group_state3)){sleep(1);}
//		sleep(1);
		printf("Group 3 start ring!\n");
		Ring_Fxs_Group(3,1);
		while(Get_Fxs_Group_state(3,&fxs_group_state3)==0x0){sleep(2);}
		printf("Group 3 already picked up!\n");

	}
#endif


}





void get_cpld_mesg(void)
{	
	u16 cpld_ver,usr_id,device_id;
	printf("start read all cpld message!\n");
	ReadCpldData(0x13,&cpld_ver);
	ReadCpldData(0x14,&device_id);
	ReadCpldData(0x15,&usr_id);
	printf("cpld_ver is 0x%02x!\n",cpld_ver);
	printf("device_id is 0x%02x!\n",device_id);
	printf("usr_id is 0x%02x!\n",usr_id);
	
}


void pmc_debug_menu_print(void)
{
  printf("0 ---- (  read cpld ) \n");
  printf("1----  (  write cpld) \n");
  printf("2----  (  start test) \n");
  printf("a----  (  ) \n");
  printf("b----  (  ) \n");
}


int main(void)
{
  	int ret;
  	int socket_fd;
	u32 result = 0;
	u32 cmd;
	u32 ch;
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
  	while(1)
  	{

		MENU:    
		pmc_debug_menu_print();
		printf("\r\ninput cmd:0x");	
    		PMC_SCANF_HEX(&cmd);
		
			
    		switch (cmd)
    		{		
			case 0:
					read_cpld_test();	
					break;

			case 1:
					write_cpld_test();
					break;			

			case 2:
					all_fxs_send_test();		
					break;

			case 3:
					PMC_SCANF_HEX(&ch);
					Ring_Fxs(ch,1);
					getchar();
					Ring_Fxs(ch,0);	
					break;

			case 4:
				
					break;			

			case 5:
				
					break;	

			default:                  
				goto MENU;
			break;       
        
       }
  }


	END:
		close(fd);
  		printf("\r\n");
  		return 0;
}



#include "include.h"
#include "aml_audio_hw_pcm2bt.h"
#include <asm-generic/dma-coherent.h>
#include <linux/dma-mapping.h>

#define pcm_out_buf_size 0x1000
unsigned char *pcm_out_buf=NULL;
dma_addr_t pcm_out_phys_addr;

#define pcm_in_buf_size 0x1000
unsigned char *pcm_in_buf=NULL;
dma_addr_t pcm_in_phys_addr;

extern struct device s905x_pcm_dev;	//do not modify ,link to kernel

static unsigned int current_pcmin_buf_offset;
static unsigned int current_pcmout_buf_offset;
static unsigned int last_pcmin_buf_offset=0;
static unsigned int last_pcmout_buf_offset=0;


static unsigned int tx_ptr;
#define MAX_T_LEN 0x100000
static unsigned char tx_data[MAX_T_LEN];


static unsigned int rx_ptr;
#define MAX_R_LEN 0x10000
static unsigned char rx_data[MAX_CHANNELS][MAX_R_LEN];


unsigned int get_current_pcmout_offset(void)
{
	return pcm_out_rd_ptr()-pcm_out_phys_addr;
}

unsigned int get_current_pcmin_offset(void)
{
	return pcm_in_wr_ptr()-pcm_in_phys_addr;
}


void update_pcmout_buf_data(unsigned int channel,unsigned int tx_en)
{
	unsigned int wrptr = 0;
	
	current_pcmout_buf_offset = get_current_pcmout_offset();
	wrptr = current_pcmout_buf_offset;

	while(last_pcmout_buf_offset != current_pcmout_buf_offset ){
			if(tx_en){
				*(pcm_out_buf+last_pcmout_buf_offset+channel) = tx_data[tx_ptr];
				if(tx_ptr==MAX_T_LEN-1)
					tx_ptr = 0;
				else
					tx_ptr++;
			}
			else{
				tx_ptr = 0;
				*(pcm_out_buf+last_pcmout_buf_offset+channel) = 0x00;	
				//*(pcm_out_buf+last_pcmout_buf_offset+channel) = 0xd5;	
			}
		last_pcmout_buf_offset = (last_pcmout_buf_offset+MAX_CHANNELS)%pcm_out_buf_size;
	}
	pcm_out_set_wr_ptr(pcm_out_phys_addr + wrptr);	
}

#if 0
void update_pcmout_buf_data(void)
{
	unsigned char i;
	unsigned int wrptr = 0;
	
	current_pcmout_buf_offset = get_current_pcmout_offset();
	wrptr = current_pcmout_buf_offset;
	
	while(last_pcmout_buf_offset != current_pcmout_buf_offset ){
			for (i = 0; i < MAX_CHANNEL; i++){
				*(pcm_out_buf+last_pcmout_buf_offset+i) = tx_data[tx_ptr];
				if(tx_ptr==MAX_T_LEN-1)
					tx_ptr = 0;
				else
					tx_ptr++;
			}
		last_pcmout_buf_offset = (last_pcmout_buf_offset+MAX_CHANNEL)%pcm_out_buf_size;
	}
	pcm_out_set_wr_ptr(pcm_out_phys_addr + wrptr);	
	
}
#endif

void download_pcmin_buf_data(unsigned int channel, unsigned int rx_en)
{
	unsigned int rdptr;

	current_pcmin_buf_offset = get_current_pcmin_offset();
	rdptr = current_pcmin_buf_offset;

	while(last_pcmin_buf_offset != current_pcmin_buf_offset ){
		if(rx_en){
			if(rx_ptr<=MAX_R_LEN){
				rx_data[channel][rx_ptr] = *(pcm_in_buf+last_pcmin_buf_offset+channel);	
				rx_ptr++;
			}
		}
		else{
			rx_ptr = 0;
		}
		last_pcmin_buf_offset = (last_pcmin_buf_offset+MAX_CHANNELS)%pcm_in_buf_size;
	}

	pcm_in_set_rd_ptr(pcm_in_phys_addr + rdptr);

}

void send_record_pcm_init(void)
{
	struct file *pFile;
	unsigned int	act_rd_length;
	unsigned char i;

	mm_segment_t fs;
	loff_t pos;
	memset(&tx_data,0xd5,MAX_T_LEN);
	tx_ptr = 0;			//memset(&tx_ptr,0x0,MAX_CHANNEL*4);
	for (i = 0; i < MAX_CHANNELS; i++)
		memset(&rx_data[i],0xd5,MAX_R_LEN);
	rx_ptr = 0;			//memset(&rx_ptr,0x0,MAX_CHANNEL*4);

	pFile = filp_open("./send.pcm",O_RDWR,0);
	if(IS_ERR(pFile)){
		printk("Open send.pcm error\n");
		return ;
	}
	printk("\nOpen send.pcm Success!\n");
	fs = get_fs();
	set_fs(KERNEL_DS);
	pos=0;
	act_rd_length = vfs_read(pFile,tx_data,MAX_T_LEN,&pos);
	printk("send.pcm rd length: %08x\n", act_rd_length);
	filp_close(pFile,NULL);
	set_fs(fs);
}


void record_buf_to_file(unsigned char channel)
{

	struct file *Recv_File;
	mm_segment_t fs;
	loff_t pos;
	char temp_file_name[100];

	sprintf(temp_file_name,"/tmp/recv%d.pcm",channel);
	Recv_File = filp_open(temp_file_name,O_RDWR | O_CREAT,0644);

	if(IS_ERR(Recv_File)){
		printk("Open /tmp/recv%d.pcm error\n",channel);
		return ;
	}
	
	fs = get_fs();
	set_fs(KERNEL_DS);
	pos=0;
	vfs_write(Recv_File,rx_data[channel],MAX_R_LEN,&pos);	
	filp_close(Recv_File,NULL);
	set_fs(fs);

	printk("Save record data to file OK!\n");
}

void record_buf_clear(unsigned char channel)
{
	memset(&rx_data[channel][0],0xd5,MAX_R_LEN);
}


void pcm_init(void)
{	
	unsigned int i;

	/*set pcm out buf at dma area*/
	pcm_out_buf = dma_alloc_coherent(&s905x_pcm_dev,pcm_out_buf_size,&pcm_out_phys_addr,GFP_KERNEL);
	if(NULL == pcm_out_buf)
	{
	  printk("pcmout'dma_alloc_coherent failed \n");
	  return ;
	}

//	printk("pcm_out_buf virt addr = %08x\n",pcm_out_buf);
//	printk("pcm_out_buf phys addr = %08x\n",pcm_out_phys_addr);
	for(i=0;i<pcm_out_buf_size;i++)
	{
		if(i%MAX_CHANNELS)
			*(pcm_out_buf+i) = 0;
		else
			*(pcm_out_buf+i) = 0xd5;
	}


	/*set pcm in buf at dma area*/
	pcm_in_buf = dma_alloc_coherent(&s905x_pcm_dev,pcm_in_buf_size,&pcm_in_phys_addr,GFP_KERNEL);
	if(NULL == pcm_in_buf)
	{
	  printk("pcmin' dma_alloc_coherent failed \n");
	  return ;
	}
//	printk("pcm_in_buf virt addr = %08x\n",pcm_in_buf);
//	printk("pcm_in_buf phys addr = %08x\n",pcm_in_phys_addr);
	for(i=0;i<pcm_in_buf_size;i++)
		*(pcm_in_buf+i) = 0xd5; 

	/*set up pcm out*/
	pcm_out_set_buf(pcm_out_phys_addr,pcm_out_buf_size);
	pcm_out_enable(1);
	printk("pcm out config ok!\n");

	/*set up pcm in*/
	pcm_in_set_buf(pcm_in_phys_addr,pcm_in_buf_size);
	pcm_in_enable(1);
	printk("pcm in config ok!\n");
	
}

void pcm_exit(void)
{
#if 0	
	unsigned int i;
	for(i=0;i<0x1000;i++){
		if(!(i%5))
			printk("\n");
		printk("  out = %04x in = %04x  ",test_time[i],test_time1[i]);
	}
#endif

	pcm_in_enable(0);
	printk("disable pcm in!\n");
	msleep(1);
	pcm_out_enable(0);
	printk("pcm out is mute!\n");
	dma_free_coherent(&s905x_pcm_dev,pcm_in_buf_size,pcm_in_buf,pcm_in_phys_addr);
	pcm_in_buf = NULL;
	dma_free_coherent(&s905x_pcm_dev,pcm_out_buf_size,pcm_out_buf,pcm_out_phys_addr);
	pcm_out_buf = NULL;
}


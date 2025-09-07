#include "include.h"
#include "gpio.h"
#include "fxs_ring.h"






/******************************		*************************/
unsigned short	channel_state[MAX_CHANNELS] = {0};

/* In UMGX1000-D32SP board.
 * every module(0~3), have 8 channels, in register it reverse
 * (such as module 1 SHK 0x80, means channel 8[8*1+(8-8)] bit 1 in pickup status)
 */








/**************  functions     ****************/
#if 0
void MpiWriteByte(uint8_t id, uint8_t data)
{
	//printk("write spi id = %d,data = %x\n",id,data);
	write_local_data(0x2+id, data);				//mpi_write(id,data);
}

void MpiReadByte(uint8_t id, uint8_t *data)
{
	//printk("read spi id = %d\n",id);
	*data = 0xff&read_local_data(0x2+id);			//*data=mpi_read(id);
}
#endif

int 
set_channel_led(uint16_t ch, uint8_t mode)
{
	int ret;

	if(ch > MAX_CHANNELS || ch < 0)
		return -1;
	if(mode > 2 || mode < 0)
		return -2;
	ret = write_local_data(0x18, ((ch<<2)|mode));
	if (ret)
		return ret;

	return 0;
}


int
write_spi_data(uint8_t modnum, uint8_t reg, uint8_t data)
{
	int ret;

	if(modnum > MODULE_NUM || modnum < 0)
		return -1;
	write_local_data(modnum+SPI_NUM0_BASE, WRITE_CTRL_BYTE);		//spi write mode
	udelay(100);
	write_local_data(modnum+SPI_NUM0_BASE, reg);
	udelay(100);
	ret = write_local_data(modnum+SPI_NUM0_BASE, data);
	if (ret)
		return ret;
	return 0;
}

int 
read_spi_data(uint8_t modnum, uint8_t reg, uint8_t *data)
{
	int 		ret;
	uint32_t	rdata;

	if(modnum > MODULE_NUM || modnum < 0)
		return -1;
	write_local_data(modnum+SPI_NUM0_BASE, READ_CTRL_BYTE);		//spi read mode
	udelay(100);
	ret = write_local_data(modnum+SPI_NUM0_BASE, reg);
	udelay(200);
	if (ret)
		return ret;
	rdata = read_local_data(modnum+SPI_NUM0_BASE);
	*data = rdata&0xff;
	if (*data == 0xff)
		return -2;

	return 0;
}


bool 
get_fxs_bat(uint16_t channel)
{
	uint8_t state;
	int	ret;
	uint8_t modnum, chnum;

	modnum = channel / MOD_CHANNELS;
	chnum = channel % MOD_CHANNELS;
	chnum = MOD_CHANNELS - 1 - chnum;

	ret = read_spi_data(modnum, WR_REG_VBATCTRL, &state);
	if (ret) {
		printk("%s failed to read spi %x\n", __func__, ret);
	}

	if ((state>>chnum)&0x1)
		return true;
	else
		return false;
	
}

int
stop_ring_fxs(uint16_t channel)
{
	uint8_t	modnum, chnum, data, module_ring_status;
	int 	ret;
	
	if(channel > MAX_CHANNELS || channel < 0)
		return -1;
	modnum = channel/MOD_CHANNELS;
	chnum = channel%MOD_CHANNELS;
	chnum = MOD_CHANNELS - 1 - chnum;

	if ((ret = read_spi_data(modnum, WR_REG_RINGCTRL, &data)) != 0) {
		return ret;
	}
	module_ring_status = data&(~(0x1<<chnum));
	ret = write_spi_data(modnum, WR_REG_RINGCTRL, module_ring_status);
	if (ret)
		printk("stop ring channel : %d failed.\n", channel);

	return ret;
}

int
start_ring_fxs(uint16_t channel)
{
	uint8_t	modnum, chnum;
	uint8_t	data, module_ring_status;
	int	ret;
	
	if(channel >= MAX_CHANNELS || channel < 0)
		return -1;
	modnum = channel/MOD_CHANNELS;
	chnum = channel%MOD_CHANNELS;
	chnum = MOD_CHANNELS - 1 - chnum;
	
	if ((ret = read_spi_data(modnum, WR_REG_RINGCTRL, &data)) != 0) {
		return ret;
	}
	module_ring_status = data|(0x1<<chnum);
#if 0
	if ((data>>chnum)&0x1) {						// in ring
		write_spi_data(modnum, WR_REG_RINGCTRL, data&(~(0x1<<chnum)));
		return -2;
	}
#endif
	ret = write_spi_data(modnum, WR_REG_RINGCTRL, module_ring_status);
	if (ret)
		printk("ring channel : %d failed.\n", channel);
	return ret;
}


bool 
get_fxs_ring(uint16_t channel)
{
	uint8_t	modnum, chnum, tmpdata;
	int	ret;

	modnum = channel / MOD_CHANNELS;
	chnum = channel % MOD_CHANNELS;
	chnum = MOD_CHANNELS - 1 - chnum;

	
	if ((ret = read_spi_data(modnum, WR_REG_RINGCTRL, &tmpdata)) != 0)
		return ret;
	if ((tmpdata>>chnum)&0x1)
		return true;
	else
		return false;	
}

bool 
get_fxs_hook(uint16_t channel)
{
	uint8_t	modnum, chnum, tmpdata;
	int	ret;

	modnum = channel / MOD_CHANNELS;
	chnum = channel % MOD_CHANNELS;
	chnum = MOD_CHANNELS - 1 - chnum;

	
	if ((ret = read_spi_data(modnum, RD_REG_SHK, &tmpdata)) != 0)
		return ret;
	if ((tmpdata>>chnum)&0x1)
		return true;
	else
		return false;	
}


int 
fxs_init(void)
{
	int	 ret;
	uint8_t	 modnum, tmpdata;
	uint8_t  modexist[MODULE_NUM] = {0};
	uint8_t	 module_exist_cnt;

	finished_fxs_config_flag = false;
	module_exist_cnt = 0;

#if 0
	write_local_data(0x0, 0x0);		//poweroff all fxs
	msleep(1000);
	write_local_data(0x0, 0xff);		//poweron all fxs
	msleep(500);
#endif

	for (modnum = 0; modnum < MODULE_NUM; modnum++) {
		if ((ret = read_spi_data(modnum, RD_REG_ID, &tmpdata)) != 0) {
			printk("%s read_spi_data 0x%x\n", __func__, ret);
			return ret;
		}
		if(tmpdata == MODULE_ID) {		//qx-381542 id 
			printk("Module 0x%x ID 0x%x\n", modnum, tmpdata);
			write_spi_data(modnum, WR_REG_VBATCTRL, 0xff);			//open LDO to ouput voltage
			write_spi_data(modnum, WR_REG_RINGFRE, 0x00);			//enable a-law audio, 25Hz Ring
			printk("open VBAT, and set a-Law, 25Hz ring \n");
			modexist[modnum] = 0x1;
			tmpdata = 0;
		}
		else {
			pr_err("Module %d Not Exist id = 0x%x!! \n", modnum, tmpdata);
			modexist[modnum] = 0x0;

		}
	}

	for(modnum = 0; modnum < MODULE_NUM; modnum++) { 
		if (modexist[modnum]) 
			module_exist_cnt++;
	}
	if (module_exist_cnt == MODULE_NUM) {
		finished_fxs_config_flag = true;
		memset(&channel_state, 0x0, MAX_CHANNELS);
	}
	else
		return (0 - module_exist_cnt);

	return 0;
}



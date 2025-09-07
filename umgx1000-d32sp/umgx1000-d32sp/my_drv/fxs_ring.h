#ifndef _FXS_RING_H_
#define _FXS_RING_H_


/**************  registers of QX381542   ****************/
#define	RD_REG_ID	0
#define	RD_REG_VER0	1
#define	RD_REG_VER1	2
#define	RD_REG_SHK	3
#define	WR_REG_VBATCTRL	10
#define	WR_REG_RINGFRE	11
#define	WR_REG_RINGCTRL	12
#define	WR_REG_RRCTRL	13
#define	WR_REG_SET_VH	15

#define	MODULE_ID	0x38

/******************************		**************************/
#define	READ_CTRL_BYTE	0x30
#define	WRITE_CTRL_BYTE	0x20



/****************************** function **************************/

int set_channel_led(uint16_t ch, uint8_t mode);
int write_spi_data(uint8_t modnum, uint8_t reg, uint8_t data);
int read_spi_data(uint8_t modnum, uint8_t reg, uint8_t *data);
bool get_fxs_bat(uint16_t channel);
int stop_ring_fxs(uint16_t channel);
int start_ring_fxs(uint16_t channel);
bool get_fxs_ring(uint16_t channel);
bool get_fxs_hook(uint16_t channel);
int fxs_init(void);


#endif /* _end fxs_ring_h_ */

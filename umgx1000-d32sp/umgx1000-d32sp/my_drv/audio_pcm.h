unsigned int get_current_pcmout_offset(void);
unsigned int get_current_pcmin_offset(void);
void update_pcmout_buf_data(unsigned int channel,unsigned int tx_en);
void download_pcmin_buf_data(unsigned int channel,unsigned int rx_en);
void send_record_pcm_init(void);
void record_buf_to_file(unsigned char channel);
void record_buf_clear(unsigned char channel);
void pcm_init(void);
void pcm_exit(void);

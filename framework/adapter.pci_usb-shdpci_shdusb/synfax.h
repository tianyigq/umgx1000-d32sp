#ifndef __synfax_h__
#define __synfax_h__

#ifndef MAX_CH
#define MAX_CH                      64
#endif

typedef enum
{
    rpSignal    = 0,
    rpPcmData   = 1,
    rpT38Data   = 2
}
CReportParam;

typedef enum
{
    spVersion    = 0,       // T38Version:  0/1/2/3
    spSpeed      = 1,       // T38Speed:    14400/9600/4800
    spTCF        = 2,       // T38TCF:      1: LocalTCF/ 2: TransferredTCF
    spUDPEC      = 3,       // T38UdpEc:    0: t38UDPRedundancy/1: t38UDPFEC
    spECM        = 4        // T30Ecm:      0/1
}
CSetParam;

typedef void (*sfax_report_func_t)(int ch, int param, int valuelen, const void* value);

#ifdef __cplusplus
extern "C" {
#endif

int     sfax_setparam(int ch, int param, int valuelen, void* value);
int     sfax_init(int ch, int calling_party, sfax_report_func_t func);

int     sfax_pcm_in(int ch, short sample_buffer[], int samples);
int     sfax_t38_in(int ch, void*ts, unsigned char* pkt, int len);
int     sfax_timing_update(int ch, int perpacksize, int packcount);
int     sfax_free(int ch);

#ifdef __cplusplus
};
#endif

#endif

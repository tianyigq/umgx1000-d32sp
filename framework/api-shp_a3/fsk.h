#define C_SIN_POINTS  8192	//1024->4096 SC-2554 我方发送的FSK对方收不到
#define C_FSK_ADJ_RATE  1600000L //int 400000 => float 1.0
#define C_HALF_FSK_ADJ_RATE 800000L //int 400000 => float 0.5

typedef struct tagFSK_OP
{
    LPBYTE  pFskDataBuf;
    DWORD  dwFskMaxBit;
    DWORD  dwFskBitPos;
    DWORD  dwFskRmnBytes;
    BYTE  btFskRmnByteBuf[10];
	double		lFskStartTime;
	double		lFskStartPhase;
	BOOL		bIsZXJ10;	//only for ZXJ10 switch SC-2554,在FSK数据发送结束之后，再发送20个0xAA的A-law数据
    HANDLE  fhFsk;    //only for debug of FSK function
}FSK_OP, *PFSK_OP;

typedef struct tagFSK
{
    LONG lFreqBit0;  //carrier frequence for bit 0
    LONG lFreqBit1;  //carrier frequence for bit 1
    LONG lBaudrate;  //modulaton baud rate
    LONG lMdlAmp;  //modulation amplitude

	double	lBitKeepTime;	//time lengthper bit
    BYTE btTable[C_SIN_POINTS];
	double	lTimeStep;
	double	lBit0PhaseStep;
	double	lBit1PhaseStep;
	double	l2PaiF0;		//double can save larger number
	double	l2PaiF1;		//double can save larger number
}FSK, *PFSK;

#ifdef _FSK_CPP
FSK Fsk;
#else
extern FSK Fsk;
#endif

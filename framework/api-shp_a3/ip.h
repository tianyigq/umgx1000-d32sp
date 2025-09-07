
typedef struct tagIP_CFG
{
    int   nBoardChType[MAX_BOARD];
} IP_CFG, *PIP_CFG;


enum
{
    ST_IP_IDLE = 0,
    ST_IP_TXING,
    ST_IP_NULL,
};

typedef struct tagStrm_INFO
{
    UCHAR status;
    UCHAR nCodec;
} STRM_INFO, *PSTRM_INFO;

typedef struct tagIPCH_INFO
{
    STRM_INFO dwnStrmInfo;
    STRM_INFO  upStrmInfo;
    PDWORD  pdwUser;
} IP_CH_INFO, *PIP_CH_INFO;

typedef struct tagMEDIACH_INFO{
	int mode;
	char localIP[50];
	int localPort;
	char remoteIP[50];
	int remotePort;
	int sendCodecType;
	int dtmfpayload;
}MEDIA_CH_INFO, *PMEDIA_CH_INFO;

enum
{
    INVALID_PROTOC = -1, //无效的IP协议
    H323_PROTOC = 0,  //H323协议
    SIP_PROTOC = 1,  //SIP协议
	MEDIA_PROTOC = 2,
};


#ifndef ISUP_CONST
#define ISUP_CONST

#define BPI   8
//定义定时器
#define T1     10 *  1000 / BPI  //10s
#define T2     3  * 60 * 1000 / BPI      //3m
#define T3     3  * 60 * 1000 / BPI     //3m
#define T4     10 * 1000 / BPI  //10s
#define T5     1  * 60 * 1000 / BPI  //1m
#define T6     3  * 60 * 1000 / BPI   //2-3m
#define T7     25 * 1000 / BPI   //25s
#define T8     13 * 1000 / BPI   //13s
#define T9     1  * 60 * 1000 / BPI   //1m //不定
#define T10    5  * 1000 / BPI   //5s
#define T11    18 * 1000 / BPI   //18s
#define T12    10 * 1000 / BPI   //10s
#define T13    1  * 60 * 1000 / BPI   //1m
#define T14    10 * 1000 / BPI   //10s
#define T15    1  * 60 * 1000 / BPI   //1m
#define T16    10 * 1000 / BPI   //10s
#define T17    1  * 60 * 1000 / BPI   //1m
#define T18    10 * 1000 / BPI   //10s
#define T19    1  * 60 * 1000 / BPI   //1m
#define T20    10 * 1000 / BPI   //10s
#define T21    1  * 60 * 1000 / BPI   //1m
#define T22    10 * 1000 / BPI   //10s
#define T23    1  * 60 * 1000 / BPI   //1m
#define T24    1  * 1000 / BPI   //1s
#define T25    5  * 1000 / BPI   //5s
#define T26    2  * 60 * 1000 / BPI   //2m
#define T27    4  * 60 * 1000 / BPI   //4m
#define T28    10 * 1000 / BPI   //10s
#define T29    1  * 450 / BPI   //450ms
#define T30    8  * 1000 / BPI   //8s
#define T31    6  * 60 * 1000 / BPI   //6m
#define T32    4  * 1000 / BPI   //4s
#define T33    15 * 1000 / BPI   //15s
#define T34    15 * 1000 / BPI   //15s


//定义ISUP消息
#define C_ISUP_IAM   0x01  //起始地址     ...........1
#define C_ISUP_SAM   0x02  //后继地址
#define C_ISUP_INR   0x03  //信息请求
#define C_ISUP_INF   0x04  //信息

#define C_ISUP_COT   0x05  //导通           ?

#define C_ISUP_ACM   0x06  //地址全      
#define C_ISUP_CON   0x07  //地址全并摘机   
#define C_ISUP_FOT   0x08  //前向传送
#define C_ISUP_ANM   0x09  //应答
#define C_ISUP_REL   0x0c  //释放        ............10
#define C_ISUP_SUS   0x0d  //暂停           
#define C_ISUP_RES   0x0e  //恢复           
#define C_ISUP_RLC   0x10  //释放完成  

#define C_ISUP_CCR   0x11  //导通检验请求   ?

#define C_ISUP_RSC   0x12  //电路复原
#define C_ISUP_BLO   0x13  //阻断
#define C_ISUP_UBL   0x14  //阻断解除       
#define C_ISUP_BLA   0x15  //阻断确认
#define C_ISUP_UBA   0x16  //阻断解除确认
#define C_ISUP_GRS   0x17  //群复原         ..............20
#define C_ISUP_CGB   0x18  //群阻断        
#define C_ISUP_CGU   0x19  //群阻断解除       
#define C_ISUP_CGBA  0x1a  //群阻断确认
#define C_ISUP_CGUA  0x1b  //群阻断解除证实

#define C_ISUP_CMRJ  0x1c  //呼叫改变拒绝  ? v88
#define C_ISUP_CMC   0x1d  //呼叫改变完成  ? v88
#define C_ISUP_CMR   0x1e  //呼叫改变请求  ? v88
#define C_ISUP_FAR   0x1f  //性能请求     ?
#define C_ISUP_FAA   0x20  //性能接受    ?
#define C_ISUP_FRJ   0x21  //性能拒绝    ?      ............30
#define C_ISUP_LBA   0x24  //环回证实        ?(china)
#define C_ISUP_DRS   0x27  //延迟释放     (china) ?v88
#define C_ISUP_PAM   0x28  //传递            ?

#define C_ISUP_GRA   0x29  //群复原证实    
#define C_ISUP_CQM   0x2a  //群询问           
#define C_ISUP_CQR   0x2b  //群询问响应        
#define C_ISUP_CPG   0x2c  //呼叫进展    

//+++START+++ modified by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
//#define C_ISUP_UUI   0x2d  //用户-用户信息
#define C_ISUP_USR   0x2d  //用户-用户信息  
//+++ END +++ modified by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7

#define C_ISUP_UCIC  0x2e  //未分配的CIC  (china)
#define C_ISUP_CFN   0x2f  //混淆             ...................40

#define C_ISUP_OLM   0x30  //过负荷            ? (china)     
#define C_ISUP_CHG   0x31  //计费              ?
#define C_ISUP_NRM   0x32  //网络资源管理      ?
#define C_ISUP_FAC   0x33  //性能              ? 
#define C_ISUP_UPT   0x34  //用户部分测试消息  ?
#define C_ISUP_UPA   0x35  //用户部分可用消息  ?
#define C_ISUP_IDM   0x36  //识别请求      ?
#define C_ISUP_IDR   0x37  //识别响应      ?

#define C_ISUP_SGM   0x38  //分段消息      ?  

#define C_ISUP_LPP   0x40  //循环预防       ?   ..............50
#define C_ISUP_TLS   0xff  //话务员信号     ?
#define C_ISUP_MPM   0xfe  //计次脉冲       ?  52
#define C_ISUP_CCL	 0xfc  //主叫用户挂机消息

//定义ISUP参数
#define C_ISUP_PARAM_ADI    0x2e   //Access Delivery Information   ?
#define C_ISUP_PARAM_AT     0x03   //Access Transport
#define C_ISUP_PARAM_ACL    0x2f   //Automatic congestion Level   ?
#define C_ISUP_PARAM_BCI    0x11   //Backward call Indicator
#define C_ISUP_PARAM_BGVNS  0x4d   //Backward GVNS           ?
#define C_ISUP_PARAM_CDI    0x36   //Call Diversion information  ?
#define C_ISUP_PARAM_CDTI   0x6e   //Call diversion treatment indicators ?
#define C_ISUP_PARAM_CHI    0x2d   //Call history information  ?
#define C_ISUP_PARAM_COTI   0x70   //Call offering treatment indicators ?
#define C_ISUP_PARAM_CF     0x01   //Call reference                ?   .....10
#define C_ISUP_PARAM_CTN    0x45   //Call transfer number      ?
#define C_ISUP_PARAM_CTR    0x43   //Call transfer reference   ?
#define C_ISUP_PARAM_CINN   0x6f   //Called IN number          ?
#define C_ISUP_PARAM_CDPN   0x04   //Called party number
#define C_ISUP_PARAM_CGPN   0x0a   //Calling party number
#define C_ISUP_PARAM_CPC    0x09   //Calling party's category  (5)
#define C_ISUP_PARAM_CI     0x12   //Cause indicators
#define C_ISUP_PARAM_CCSS   0x4b   //CCSS               ?
#define C_ISUP_PARAM_CPI    0x71   //Charged party identification  ?
#define C_ISUP_PARAM_CAP    0x25   //Circuit assignment map      ?   ....20
#define C_ISUP_PARAM_CGSMT  0x15   //Circuit group supervision message type
#define C_ISUP_PARAM_CSI    0x46   //Circuit state indicator
#define C_ISUP_PARAM_CUGIC  0x1a   //Closed user group interlock code  ?
#define C_ISUP_PARAM_CCR    0x79   //Collect call request   ?
#define C_ISUP_PARAM_CTI    0x72   //Conference treatment indicators ?
#define C_ISUP_PARAM_CN     0x21   //Connected number   ?
#define C_ISUP_PARAM_CR     0x0d   //Connection request  ?
#define C_ISUP_PARAM_CONI   0x10   //Continuity indicators  ?
#define C_ISUP_PARAM_CID    0x65   //Correlation id   ?
#define C_ISUP_PARAM_DI     0x73   //Display information         ......30
#define C_ISUP_PARAM_ECI    0x37   //Echo control information
#define C_ISUP_PARAM_EOP    0x00   //End of optional parameters
#define C_ISUP_PARAM_EI     0x44   //Event information     (10)
#define C_ISUP_PARAM_FI     0x18   //Facility indicator  ?
#define C_ISUP_PARAM_FCI    0x07   //Forward call indicators
#define C_ISUP_PARAM_FGVNS  0x4c   //Forward GVNS      ?
#define C_ISUP_PARAM_GD     0xc1   //Generic digits ?
#define C_ISUP_PARAM_GNI    0x2c   //Generic notification indicator ?
#define C_ISUP_PARAM_GN     0xc0   //Generic number     ?
#define C_ISUP_PARAM_HC     0x3d   //Hop counter              .......40
#define C_ISUP_PARAM_INFO   0x0f   //Information indicators
#define C_ISUP_PARAM_IRI    0x0e   //Information request indicators
#define C_ISUP_PARAM_LN     0x3f   //Location number ?
#define C_ISUP_PARAM_LPI    0x44   //Loop prevention indicators ?
#define C_ISUP_PARAM_MCIDQI 0x3b   //MCID request indicators  ?
#define C_ISUP_PARAM_MCIDRI 0x3c   //MCID response indicators  ?
#define C_ISUP_PARAM_MCI    0x38   //Message compatibility information  ?
#define C_ISUP_PARAM_MLPPP  0x3a   //MLPP precedence ?
#define C_ISUP_PARAM_NOCI   0x06   //Nature of connection indicators
#define C_ISUP_PARAM_NMC    0x5b   //Network management controls      ?     .....50
#define C_ISUP_PARAM_NSF    0x2f   //Network specific facility    ?
#define C_ISUP_PARAM_OBCI   0x29   //Optional backward call indicators  ?
#define C_ISUP_PARAM_OFCI   0x08   //Optional forward call indicators  ?
#define C_ISUP_PARAM_OCN    0x28   //Original called number             (15)  
#define C_ISUP_PARAM_OICP   0x2b   //Origination ISC point code      ?
#define C_ISUP_PARAM_PCI    0x39   //Parameter compatibility information ?
#define C_ISUP_PARAM_PDC    0x31   //Propagation delay counter
#define C_ISUP_PARAM_RAS    0x16   //Range and status
#define C_ISUP_PARAM_RCA    0x4e   //Redirect capability        ?
#define C_ISUP_PARAM_RC     0x77   //Redirect counter            ?       ......60
#define C_ISUP_PARAM_RGN    0x0b   //Redirecting number       ?
#define C_ISUP_PARAM_RI     0x13   //Redirection information   ?
#define C_ISUP_PARAM_RN     0x0c   //Redirection number         ?
#define C_ISUP_PARAM_RNR    0x40   //Redirection number restriction   ?
#define C_ISUP_PARAM_RO     0x32   //Remote operations           ?
#define C_ISUP_PARAM_SCFID  0x66   //SCF id         ?
#define C_ISUP_PARAM_SA     0x33   //Service activation      ?
#define C_ISUP_PARAM_SPC    0x1e   //Signalling point code       ?
#define C_ISUP_PARAM_SN     0x05   //Subsequent number
#define C_ISUP_PARAM_SRI    0x22   //Suspend/Resume indicators    ?         .....70
#define C_ISUP_PARAM_TNC    0x23   //Transit network selection     
#define C_ISUP_PARAM_TMR    0x02   //Transmission medium requirement    (must) (20)
#define C_ISUP_PARAM_TMRP   0x3e   //Transmission medium requirement prime ?
#define C_ISUP_PARAM_TMU    0x35   //Transmission medium used  ?
#define C_ISUP_PARAM_UIDAI  0x74   //UID action indicators    ?
#define C_ISUP_PARAM_UIDCI  0x75   //UID capability indicators   ?
#define C_ISUP_PARAM_USI    0x1d   //User service information      ?
#define C_ISUP_PARAM_USIP   0x30   //User service information prime   ?
#define C_ISUP_PARAM_UTI    0x34   //User teleservice information   ?
#define C_ISUP_PARAM_UTUI   0x2a   //User-to-user indicators                  ....80
#define C_ISUP_PARAM_UTUINF 0x20   //User-to-user information      (22)



#define MAX_ISUP_LINK 256
#define ISUP_MAX_PREFIX 16
#define	INVALID_ISUPPCM_INDEX	0xFFFF
#define INVALID_ISUPCIC_INDEX 4096
#define ISUPCIC_CONTROL_UNKNOWN     2


//定义事件
enum
{
    E_ISUP_TIMER = 0x0100,
    E_ISUP_PICKUP,
    E_ISUP_HANGUP,
    E_ISUP_APPENDPHONUM,
    E_ISUP_AUTODIAL,
    E_ISUP_SETKB,
    E_ISUP_BLOCK,
    E_ISUP_UNBLOCK,
    E_ISUP_RESET,
    E_ISUP_RELEASE,
    E_ISUP_MTP3_UNUSED,
    E_ISUP_MTP3_USED,
    E_ISUP_PCM_LOS,
    E_ISUP_PCM_SYNC,
    E_ISUP_DISCONNECT,
    E_ISUP_SearchIdleCh,
    E_ISUP_SetTxCallerID,
    E_ISUP_SETFlag,//added by cxq for 带号码改发信息的REL, 2006.07.03
};

//定义函数模块
enum
{
    F_ISUP_SYS = 0,
    F_ISUP_APP ,
    F_ISUP_BLR,
    F_ISUP_BLS,
    F_ISUP_CGRS,
    F_ISUP_CGRR,
    F_ISUP_CPC,
    F_ISUP_CRR,
    F_ISUP_CRS,
    F_ISUP_MGBR,
    F_ISUP_HGBR,
    F_ISUP_MGBS,
    F_ISUP_HGBS,
    F_ISUP_SPRC,
    F_ISUP_HRB,
    F_ISUP_HLB,
};

enum
{
    S_ISUP_UNAVAILABLE = 0,
    S_ISUP_IDLE ,
    S_ISUP_WAIT_BLA,
    S_ISUP_LOCALBLOCK,
    S_ISUP_REMOTEBLOCK,
    S_ISUP_WAIT_UBA,
    S_ISUP_WAIT_CGBA,
    S_ISUP_WAIT_CGUA,
    S_ISUP_WAIT_RLC,
    S_ISUP_WAIT_GRA,
    S_ISUP_WAIT_ACM,
    S_ISUP_WAIT_SENDACM,
    S_ISUP_WAIT_ANM,
    S_ISUP_TALKING,
    S_ISUP_WAIT_CRS,
    S_ISUP_WAIT_GRS,
};

#define C_ISUP_REL_UNN           0x01   //空号
#define C_ISUP_REL_NORMAL_REL    0x10   //正常拆线
#define C_ISUP_REL_BUSY          0x11   //用户忙
#define C_ISUP_REL_NOREPLY       0x12   //无应答
#define C_ISUP_REL_DENY          0x15   //拒绝
#define C_ISUP_REL_LACKADDR      0x1c   //地址不全
#define C_ISUP_REL_NORMAL        0x1f   //正常
#define C_ISUP_REL_BLOCK         0x2a   //交换设备拥塞
#define C_ISUP_USER_ABSENT       0x14   //用户缺席 added by mengjin for 东信,2005.5.17
#define C_ISUP_REL_RIPHO   0x16 //号码改变,added by cxq for 带号码改发信息的REL, 2006.07.03

typedef struct tag_ISUP_PARAM
{
    UCHAR    ucType;
    UCHAR    ucLength;
    UCHAR    ucContent[250];
}ISUP_PARAM, *PISUP_PARAM;

typedef struct tag_ISUP_INFO
{
    WORD   wLocPcm;
    WORD            wCic;
    UCHAR   ucMessageType;
    UCHAR           ucOption;

    UCHAR           ucIsupParamTotal_F;
    ISUP_PARAM  IsupParam_F[5];

    UCHAR           ucIsupParamTotal_V;
    ISUP_PARAM  IsupParam_V[3];

    UCHAR           ucIsupParamTotal_O;
    ISUP_PARAM  IsupParam_O[30];
}ISUP_INFO, *PISUP_INFO;

typedef struct tag_ISUP_MSU
{
    UCHAR  ucSIO;
    SPC   Dpc; // DPC: 24 bits
    SPC   Opc; // OPC: 24 bits
    UCHAR       ucSLS;
    WORD  wCic; // CIC: 16 bits(4:12)
    UCHAR       ucMessageType;
    UCHAR       pData[270];
}ISUP_MSU, *PISUP_MSU;



typedef struct tagISUP_RULE
{
    UCHAR ucMaxPhoNum;
    UCHAR ucPrefixLen;
    UCHAR szPrefix[ISUP_MAX_PREFIX];
    BOOL bNeedCallerId;
    BOOL    bPhoNumIsUnfixed;//added by yxh for 改进SS7收号规则, 2003.11.14
}ISUP_RULE, *PISUP_RULE;

enum
{
    ISUP_CALL_NO = 0,
    ISUP_CALL_IN,
    ISUP_CALL_OUT,
};

#define MAX_MESSAGE_LENGTH 274

enum
{
    ISUP_PENDING = 0,
    ISUP_NOPENDING,
};


typedef struct tagISUPCIC_INFO
{
    // physical location of circuit
    PCH_INFO pCh;
    UCHAR  ucLocalPcmNo;
	UCHAR  ucPcmMyCtrl;
    UCHAR  ucTs;
    WORD  wIndex;

    // logical location in CIC to PBX
    WORD  wCic; // CIC: 16 bits(4:12)
    BOOL  ucIsUnderMyCtrl;
    UCHAR       ucCallDirection;//呼叫方向;0:无呼叫,1:呼入,2:呼出

    WORD  wLast;  // FIFO variables
    WORD  wNext;


    // state variables for ISUP-specified event handler
    WORD  wState;
    DWORD  dwTimerCnt;
    UCHAR   ucWaitRLCType;

    UCHAR  ucAppSetBckSetupMsg; // SBM or UBM set by application when CIC is in S_CALL_PENDING state

    UCHAR  ucMaxPhoNum;  // IAM/IAI: maximum length of phone number to receive
    BOOL  bNeedCallerId;      //目前不支持是否要主叫号码
    WORD        wACM;
    UCHAR  ucRxCallerIdBuf[8];
    UCHAR  ucOrginalAddrBuf[8];


    DWORD       dwT[35];   //定时器
    UCHAR       ucEnT[35];  //定时器是否开启

    WORD  wBlockCicStatus;//阻断电路状态
    WORD        wBLRStep;  //阻断接收程序状态
    WORD        wBLSStep;  //阻断发送程序状态
    WORD        wHLBStep;
    WORD        wHRBStep;

    WORD        wCRSStep;  //电路复原发送程序状态
    UCHAR       ucCRSFlag;  //复原标记


    //配置参数
    UCHAR      ucNatureOfConnectionInd;
    WORD       wForwardCallInd;
    UCHAR      ucCAT;

    WORD       wPhoNumParam; //被叫号码参数
    WORD       wOriginalCalleeParam;//原被叫参数 added by liuby for 原被叫号码 04.8.2
    WORD       wCallerNumParam; //主叫号码参数
	WORD	   wRedirectingNumberParam; //改发的号码参数
    WORD       wCauseParam;  //原因参数
    WORD       wBackwardCallInd;//后向呼叫表示语

    UCHAR      ucTransmissionMediumRequire;  //added by ouyang for TMR可配置,2003.12.31
    WORD       wINRData;//added by liuby 04.7.27 for 等待设置主叫号码

    ISUP_MSU MsuCpg;  //added by xxb,for API get CPG msu,2005.05.27.
    int   nMsuCpgLen; //added by xxb,for API get CPG msu,2005.05.27.

    // added by cxq for ISUP用户部分参数设置,05.06.06
    BOOL  bIAM;
    WORD  wIAMLength;
    UCHAR  ucIAMContent[281];//初始地址消息

    BOOL  bACM;
    WORD  wACMLength;
    UCHAR  ucACMContent[281];//地址全消息

    // added by cxq, for Isup 获取主叫号码参数设置, 2005.12.14
    //+++START+++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
    BOOL  bREL;
    WORD  wRELLength;
    UCHAR  ucRELContent[281];//地址全消息
    //+++ END +++ added by yushu for 060915 - NEW - 北京敏讯通 - 在独立网关客户端新增函数ShgGetRealeaseReason取得ISUP或ISDN通道的释放原因值 on 2006.10.12
    WORD       wInboundPhoNumParam;  //被叫号码参数
    WORD       wInboundCallerNumParam; //主叫号码参数

    // added by xxb, for new no voice res circuit,2005.07.28
    CALL_OP  CallOp;
    EVENT_INFO evtCICRxPhoNumBuf;
    EVENT_INFO evtCICState;
    EVENT_INFO evtCICAutoDial;
//+++START+++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    EVENT_INFO  evtSs7IsupUtuinf;
//+++ END +++ added by yushu for 061027-NEW-上海欣国-增加ISUP信令中的消息类型C_ISUP_PARAM_UTUINF（用户到用户信息）, 2006-11-7
    EVENT_INFO  evtSs7IsupCpg; //added by gaoliang for SC-1300 客户希望我方驱动提供一个驱动收到cpg消息的事件2008/07/10
    //begin added by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7
    UCHAR           ucANMIsupParamTotal_O;
    ISUP_PARAM  IsupANMParam_O[30];
    //end added  by lgr for 070516-bug-上海欣国-客户希望SsmSetIsupParameter能对ANM消息配置参数 2007.6.7

    DWORD  dwREL_DENY_SetToOther; // added by cxq, for Isup 呼叫被拒设置为其它情况, 2005.12.15

    // added by cxq for 带号码改发信息的REL, 2006.07.03
    BOOL bRiREL;
    WORD wRIMsg;
    WORD wRIPhoNumPara;
    WORD wPhoNumLen;
    UCHAR ucRIPhoNum[20];

    // added by xxb,for 060405-new-上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
    UCHAR           ucIAMIsupParamTotal_O;
    ISUP_PARAM  IsupIAMParam_O[30];

	// added by fangbo for DS-56310, 设置ACM消息, 2017-08-28
	UCHAR           ucACMIsupParamTotal_O;
	ISUP_PARAM	IsupACMParam_O[30];

    //added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.28
    DWORD  dwBlockRemoteCicStatus;

	int nMaxWaitAutoDialAnswerTime;//added by yy for SC-5215, 2010.08.24
}ISUPCIC_INFO, *PISUPCIC_INFO;

typedef struct tagISUP_PCM
{
    UCHAR  ucLocalPcmNo;
    UCHAR  ucIsSs7Link;

    WORD  wState;

    SPC   Dpc;   // for determining CIC that is under my control
    SPC   Opc;

    WORD  wIsupPcmSync;  // appended by cxg for V3.31,南京

    DWORD  dwLocalBlockReason;

    WORD        wBlockStatus;

    WORD        wMGBSStep[16];  //维护阻断发送程序状态
    DWORD       dwT18_20[2][16];
    UCHAR       ucEnT18_20[2][16];
    DWORD       dwT19_21[2][16];
    UCHAR       ucEnT19_21[2][16];

    WORD        wHGBSStep[16];  //硬件阻断发送程序状态
    WORD        wCGRSStep[16];  //电路群复原发送程序状态

    DWORD       dwT22[16];
    UCHAR       ucEnT22[16];
    DWORD       dwT23[16];
    UCHAR       ucEnT23[16];

    DWORD  dwUnavailableFlag; // appended by xxb,2002.8.5

    //+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
    DWORD  dwBlockRemoteWithMGBStatus;
    DWORD  dwBlockRemoteWithHGBStatus;

    BOOL  bRetryGB1;
    BOOL  bRetryGB2;
    //+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

    PISUPCIC_INFO pCicInfo;

}ISUP_PCM, *PISUP_PCM;

typedef struct tagISUP_CFG
{
    //配置参数
    BOOL  bAutoSendACM;   // =1:收号结束后由驱动程序立即发送ACM的值
    UCHAR       ucNatureOfConnectionInd;
    WORD        wForwardCallInd;
    UCHAR       ucCAT;


    WORD       wPhoNumParam; //被叫号码参数
    WORD       wOriginalCalleeParam;//原被叫参数 added by liuby for 原被叫号码 04.8.2
	WORD	   wRedirectingNumberParam;//改发的号码参数
    WORD       wCallerNumParam; //主叫号码参数
    WORD       wCauseParam;  //原因参数
    WORD       wBackwardCallInd;//后向呼叫表示语

    // variables for TUP-rule
    WORD  wMaxRule;
    PISUP_RULE pRule;

    // variables for PCM handler
	WORD		wMaxIsupPcm;
    PISUP_PCM pIsupPcm;
    WORD  wLocalPcmNoToPcmIdx[MAX_ISUP_LINK];
    UCHAR       ucDefaultRcvPhoNumLen;
    BOOL        bNeedCallerId;
    UCHAR       ucMaxPrefixLen;
    // variables for circuit handler
    WORD  wMaxCic;  // total circuits under TUP-control
    PISUPCIC_INFO pCicInfo;
    WORD  wCicToCicIdx[MAX_ISUP_LINK][32];

    char  szCalloutCallerId[TxCallerIdBUFSIZE];
	char szCalloutCallerIdPcm[MAX_ISUP_LINK][TxCallerIdBUFSIZE];//modify by yy for DS-577 

    BOOL  bDVIsupCallProc;  // appended by cxg for V3.31
    UCHAR       ucSendSTSignal;    //added by ouyang for send ST Signal,2003.3.20
	UCHAR		ucSendCalledSTSignal;//added by yy for OS-1728, 2012.08.02
    UCHAR       ucTransmissionMediumRequire;  //added by ouyang for TMR可配置,2003.12.31
	UCHAR		ucTransmissionMediumRequireList[40];	//add by pgy 不同的pcm可以配置不同的TMR
    BOOL        bAutoSendINF;//added by liuby for 等待设置主叫号码 04.7.27

    //added by xxb, for 呼入摘机发送消息ANM/CON可配置,2005.05.27
    UCHAR  ucCalledPickupMsgInd; //0x07 C_ISUP_CON, 0x09 C_ISUP_ANM.
    char  AddressSignal[16]; //added by xxb,for ISUP地址信号增加备用信号,2005.06.27


    char  szSubscriberSI[20]; // added by cxq for 用户业务信息,2005.6.29

    // added by cxq for 任选前向呼叫表示语,2005.9.14
    char  cOptionalFCI;
    BOOL  bOptionalFCI;

    BOOL        bRingToPending; // added by mengjin for RingToPending.2005.7.11
    DWORD  wIsupMaxWaitAutoDialAnswerTime; //added by yxh for IsupWaitRemotePickUp, 2005.11.28


    DWORD  dwREL_DENY_SetToOther; // added by cxq for 用户业务信息,2005.6.29


    BOOL  bSaveRGNTo1stPhoNumStr; // by xxb, for 广州国联-Isup中增加配置项，选择原始被叫号码或者改发号码为第一被叫号码,2006.04.04

    // added by xxb,for 上海欣国-Isup驱动提供UserTouserInfo参数的配置项,2006.08.23
    UCHAR  Usr2UsrInfo[131];
    int   nUsr2UsrInfoLen;
    BOOL  bCircuitReset;
	//+++START+++added by xxb for SC-2258 ISUP呼叫需要增加LOCATION NUMBER参数信息/2009/03/19
	UCHAR	LocationNumber[50];
	int		Len_LocationNumber;
	//+++END+++added by xxb for SC-2258 ISUP呼叫需要增加LOCATION NUMBER参数信息/2009/03/19
}ISUP_CFG, *PISUP_CFG;

#endif

#ifdef _ISUP_CPP
#define ISUP_CPP
#else
#define ISUP_CPP extern
#endif

ISUP_CPP ISUP_CFG IsupCfg;

ISUP_CPP BOOL ISUP_CPCI_OnCicEvent(WORD wEvent, PISUPCIC_INFO p, PVOID pvData, WORD wMsuLen, WORD wFuncModule);
ISUP_CPP BOOL ISUP_CPCO_OnCicEvent(WORD wEvent, PISUPCIC_INFO p, PVOID pvData, WORD wMsuLen, WORD wFuncModule);
ISUP_CPP BOOL IsupOnCicEvent(WORD wEvent, PISUPCIC_INFO p, PVOID pvData, WORD wMsuLen, WORD wFuncModule);
ISUP_CPP void IsupDispatch(WORD wLen, PUCHAR pMsuData, UCHAR ucDpcId);
ISUP_CPP void IsupHandlePcmEvent(WORD wEvent, PISUP_PCM pIsupPcm, PUCHAR pMsuData, WORD wLen);

ISUP_CPP BOOL InitIsup(LPSTR lpstrCfgFile);
ISUP_CPP BOOL CloseIsup();
ISUP_CPP BOOL InitIsupCicInfo(void);
ISUP_CPP BOOL ReadIsupConfig(LPSTR lpstrCfgFile);
ISUP_CPP void FreeIsupPcmInfo();
ISUP_CPP BOOL InitIsupPcmInfo();
ISUP_CPP BOOL CheckIsupSupport();
ISUP_CPP BOOL IsupStepToIdle(PISUPCIC_INFO p);

ISUP_CPP void IsupOnTimer();
ISUP_CPP void IsupOnMtp3StatusTrans(int nDpcIndex, BOOL bMtp3Ok);
ISUP_CPP int IsupAutoDial(PISUPCIC_INFO pCic, LPCSTR szPhoNum);
ISUP_CPP int IsupSetTxCallerId(PISUPCIC_INFO pCic, LPSTR pszTxCallerId);
ISUP_CPP int IsupGetTxCallerId(PISUPCIC_INFO pCic, LPSTR pszTxCallerId);
ISUP_CPP BOOL IsupPickup(PISUPCIC_INFO pCic);
ISUP_CPP BOOL IsupPickupANX(PISUPCIC_INFO pCic, int nANX);
ISUP_CPP BOOL IsupHangup(PISUPCIC_INFO pCic);
ISUP_CPP BOOL IsupHangupEx(PISUPCIC_INFO pCic, UCHAR ucCauseVal);
ISUP_CPP void IsupCallProcInit(PCH_INFO pCh, BOOL bFirstTime);
ISUP_CPP BOOL IsupAppendPhoNum(PISUPCIC_INFO pCic, LPCSTR szPhoNum);
ISUP_CPP int IsupSetMaxWaitAutoDialAnswerTime(PISUPCIC_INFO pCic, int nSeconds);// added by yy for SC-5215, 2010.08.24
ISUP_CPP BOOL ISUP_SetKB(PISUPCIC_INFO pCic, BYTE btSigKB);
ISUP_CPP void IsupRmvFromIdleCicQueue(PISUPCIC_INFO pCic);
ISUP_CPP int  IsupSearchIdleCalloutCh(DWORD dwSearchMode = 0 , int nLinkSet = 0); // appended by cqb for 031024 : 指定信令链路组搜索空闲通道 , 2003.10.30
ISUP_CPP BOOL OpenIsupApi();
ISUP_CPP BOOL CloseIsupApi();

ISUP_CPP int IsupBlockRemoteCic(PISUPCIC_INFO pCic);
ISUP_CPP int IsupUnblockRemoteCic(PISUPCIC_INFO pCic);

ISUP_CPP int IsupBlockRemotePCM(UCHAR ucLocalPcmNo, DWORD dwBlockMode);
ISUP_CPP int IsupUnblockRemotePCM(UCHAR ucLocalPcmNo, DWORD dwBlockMode);
ISUP_CPP int IsupGetRemoteChBlockStatus(PISUPCIC_INFO pCic);
ISUP_CPP int IsupGetLocalChBlockStatus(PISUPCIC_INFO pCic);
//+++start+++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27
ISUP_CPP int IsupGetRemotePCMBlockStatus(UCHAR ucLocalPcmNo, DWORD dwBlockMode);
ISUP_CPP void IsupSetRemotePCMBlockStatus(PISUP_PCM p, WORD wBlockMode, WORD wRemotePCMBlockStatus);
//+++ end +++ added by cxq for SsmGetRemotePCMBlockStatus支持ISUP, 2006.11.27

ISUP_CPP int ISUP_SetTxOriginalCalleeID(PISUPCIC_INFO p, BYTE* pszTxCallerId);

ISUP_CPP int GetIsupUPPara(PCH_INFO pCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent);
ISUP_CPP int SetIsupUPPara(PCH_INFO pCh, WORD wEventType, LPWORD pwLength, PUCHAR pucContent);
ISUP_CPP int SendIsupMsg(PCH_INFO pCh, WORD wEventType);
ISUP_CPP BOOL CpyEventData(PISUPCIC_INFO p, WORD wEvent, PVOID pvData, WORD wMsuLen);
ISUP_CPP BOOL VerifyIAM(LPWORD pwLength, PUCHAR pucContent);
ISUP_CPP BOOL VerifyACM(LPWORD pwLength, PUCHAR pucContent);

ISUP_CPP void IsupSetSubscriberSI(PISUPCIC_INFO p, LPSTR pszSubscriberSI);

ISUP_CPP int IsupGetRedirectionInfReason(PISUPCIC_INFO p);

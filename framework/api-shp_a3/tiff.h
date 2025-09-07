
#ifndef TIFF_CPP
#define TIFF_CPP extern
#endif
#ifdef OS_MSWIN
#include <windows.h>
#include <io.h>
#endif
//#pragma once

//support TIFF file 2002.11.08

#define DLE  16 // DLE character
#define MAXPAGENUM 350
#define RESERVESPACE 120
#define MAXTAGNUM 17

#define MAXEcmPartialNum 20

#define NewSubfileType	0xFE
#define ImageWidth		0x100
#define ImageLength		0x101
#define BitesPerSample	0x102
#define COMPRESSION		0X103
#define Photopretation  0x106
#define FILLORDER		0X10A
#define STRIPOFFSET		0X111
#define ORIENTATION		0x112
#define SamplesPerPixel 0x115
#define RowsPerStrip	0x116
#define STRIPBYTECOUNTS 0X117
#define XRESOLUTION		0X11A
#define YRESOLUTION		0X11B
#define PLConfiguration 0x11C
#define T4OPTIONS		0x124
#define T6OPTIONS		0x125
#define ResolutionUnit  0x128
#define PAGENUMBER		0X129


//+++end+++  added by xxh for xp fax, 2004.5.31

#define _TELL(x) SetFilePointer(x, 0,  NULL, FILE_CURRENT)
#ifdef OS_UNIX
#undef BIG_ENDIAN
#undef LITTLE_ENDIAN
#endif
enum
{
    FAX,
    TIFF,
};

enum
{
    BIG_ENDIAN,
    LITTLE_ENDIAN,
};

enum
{
    For_None,  //初始化
    For_Partial, //传真分页 //added by xxh for support ECM
    For_Page,
};  //传真页

//+++start+++	added by xxh for support 2 dimensional code, 2007.7.24

//////////////////RFC2301/////////////////////////////////////////////////
//T4Options was also known as Group3Options in a prior version of
//[TIFF].
//Bit 0 = 1 indicates MR encoding, = 0 indicates MH encoding.
//Bit 1 must be 0
//Bit 2 = 1 indicates that EOLs are byte aligned, = 0 EOLs not byte
//aligned
//////////////////////////////////////////////////////////////////////////
enum{
	MH_CODE,		//1d compress = 3 T4Options = 4 EOL
	MR_CODE,		//2d T4 compress = 3 T4Options = 5 EOL
	MMR_CODE,		//2d T6
	MH2_CODE,		//1d compress = 2 NO EOL
	MH0_CODE,		//1d compress = 3 T4Options = 0 NO EOL
	MR0_CODE,		//2d T4 compress = 3 T4Options = 1 NO EOL
	UNKNOWN_CODE,	//未知
	};
//MR_CODE、MR0_CODE实际测试情况与定义的情况不一致
//compress = 3 T4Options = 1时同样存在EOL，还没碰到过compress = 3 T4Options = 5的文件
//+++end+++		added by xxh for support 2 dimensional code, 2007.7.24
#pragma pack(1)

typedef struct tagHDLC_MSG     // format of HDLC message
{
    UCHAR   addr;        // address byte (always 0xff)
    UCHAR   ctl_fld;    // control field
    UCHAR   fax_ctl_fld;   // FAX control field (FCF)
    UCHAR   data[65];    // optional data
    int  len;      // received frame length
}HDLC_MSG;

#define SIZE 100 //add by mjb 2001.11.14

//+++start+++ added by xxh for multi fax, 2004.10.13

typedef struct tagFAX_MULTI_FILE
{
    HANDLE FaxHandle;
    int  nStartPage;
    int  nEndPage;
    int  nReserve1;
    int  nReserve2;
    int  nCountPage;
    UCHAR bFlag;
}FAX_MULTI_FILE, *PFAX_NULTI_FILE;

//+++end+++ added by xxh for multi fax, 2004.10.13

//+++start+++ added by xxh for support ECM, 2006.11.23

typedef struct tagECM_RESEND
{
    PUCHAR pReSend;  //本帧数据存放处，动态分配
    int  nDataLen;  //本帧数据长度
}ECM_RSDATA, *PECM_RSDATA;

typedef struct tagECM_RcvData
{
    PUCHAR pucPageBuf;    //Ecm Rcv Buf of one page
    DWORD dwDataLen;
    UCHAR ucCRC[32];    //for crc return
    UCHAR pCheckFlag[256];  //frame crc Flag
    UCHAR ucCurPage;    //current page NO
    UCHAR ucCurBlock;    //current block NO
    UCHAR ucRcvPage;
    UCHAR ucRcvBlock;
    UCHAR ucRcvFrame;
    int  nStartFrame;   //接收开始的FraemNo
    UCHAR ucReRcvTimes;
    UCHAR ucGetCTC;    //用来测试
    int  nActRcvFrame;   //added by xxh for finish flag
}ECM_RCVDATA, *PECM_RCVDATA;
typedef struct _TagMRData
{
	PUCHAR	pucBuf;
	PUCHAR	pucNxt;
	DWORD	dwSize;
	UCHAR	ucBit;
	DWORD	dwRow;
	int     nLen;////test
} TagMRDATA, *PTagMRDATA;

typedef struct _MrLinePos
{
	int		nLinPos;
	int		nRunPos;
	UCHAR	ucColor;
}MRLINPOS, *PMRLINEPOS;

typedef struct _DataStruct	//用于获取数组的bit流
{
	DWORD dwDataLen;	//数据组长度
	DWORD dwDataPos;	//数据组获取的字节索引
	DWORD dwRowCount;	//用于记录行数
	UCHAR ucBitPos;		//数据组获取的Bit索引
	UCHAR ucData;		//数据组获取的字节（用于保存）
}DATASTRUCT, *PDATASTRUCT;

typedef struct _MRCodeStruct
{
	short RLBuf[2][2060];	//一行run	//一行1728个点--A4  一行2048点--B4
	UCHAR ucPrePtr;
	short shPreNum;			//索引
	short shCurNum;			
	short shWidth;			//run的长度
	short shHeigh;			//行数
	UCHAR ucWhite;			//当前run的颜色 1==white 0==black
	UCHAR ucBegin;			//1==有效参考行的开始
	UCHAR ucIsFirst;		//表示第一行编码，用于指示MR和MMR编码的第一行MH
	UCHAR ucMRFlag;			// 0-->MR 1-->MMR 用于指示编码方式 
	MRLINPOS a0;			//用于MR的解码
	MRLINPOS b1;
	MRLINPOS b2;
	UCHAR ucKFactor;		//K因子，MR时的编码
	WORD wB4Flag;			//0--A4 1--B4	
}MRCODESTRUCT, *PMRCODESTRUCT;

//还是按页编码来吧，因为SsmFaxGetAllBytes是获取的页总字节数
//#define CODEC_WITH_BLOCKS	//added by netwolf for 按页编解码还是按块编解码，2011.01.04

typedef struct tagFAX_ECM
{
    BOOL  bEcmOp;   //FALSE(不具备ECM功能) TRUE(具备ECM功能)
    BOOL  bEcmFaxType; //针对fax格式文件，只支持数据流模式
    BOOL  bEcmConnect; //握手过程中ECM模式认可
    int   nEcmPackSize; //ECM传输包的大小 64 or 256
    int   nBlockNO;  //ECM正在发送的BLOCK No
    int   nFrameNO;  //ECM正在发送的Frame No
    int   nErrFrame;  //ECM发送出错的帧数
    UCHAR  ucErrFrameNO[256]; //Ecm发送出错的帧号
    int   nRSMaxBlock; //ECM重发数据的存放的块数
    int   nRSMaxFrame; //ECM重发数据的存放的帧数
    ECM_RSDATA pRSEcm[256]; //ECM重发数据存放
    PUCHAR  pucRSBuf;  //形成的重发数据缓存
    int   nRSBufLen;  //重发缓存大小
    int   nRSOffset;  //重发缓存发送的数据
    int   nRSTimes;  //重发次数，超过4次将被停止
    int   nEcmCTCTimes;
    UCHAR  ucPartialFlag; //表示页是否结束
    PUCHAR  ppSendBuf[MAXEcmPartialNum]; //如果一页数据大于256 * 256，那么就需要分页
    PUCHAR  pucLastBlockAddr; //最后block的地址
	//+++start+++ added by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
	DWORD	dwTOrgSize;			//TIF文件原始数据大小
	DWORD	wTBMaxSize;			//一个块大小的上限
	UCHAR*	pucTOrgBuf;			//存放TIF原始数据的缓冲区
	TagMRDATA		MrData;		//用来存放编码后的数据
	DATASTRUCT		DtSrcStr;	//用来存放解码位置
	MRCODESTRUCT	DtSrcMr;	//用来存放解码出来的扫描线
	MRCODESTRUCT	DtDstMr;	//用来存放用于编码的扫描线
	UCHAR	ucSendEnd;			//是否发送结束
#endif
	//+++ end +++ added by netwolf for 统一内存大小,2010.12.02
}FAX_ECM, *PFAX_ECM;

//+++end+++  added by xxh for support ECM, 2006.11.23

typedef struct tagTiffTag
{
    DWORD dwRowNum;
    DWORD dwDataLen;
    DWORD dwStripOffset;
    DWORD dwNextIFDAddr;
    DWORD dwFaxMode;	
}TIFF_TAG, *PTIFF_TAG;

typedef struct _tagPAGEINFO
{
    DWORD dwTagAddr;  //Tag Addr
    DWORD dwDataLen;  //Data Len
    DWORD dwRowNum;   //Data Row
    DWORD dwStripOffset; //Data Addr
    DWORD dwNextIFDAddr; //Next IFD addr
    DWORD dwNextLen;	//用于累计长度
    DWORD dwNextRow;	//用于累计行树	//这两项用于ECM 分页累计计算
    DWORD dwStartFlag; //added by xxh for finish flag//用于表示本页接收开始
    DWORD dwFinishFlag; //指示是否完成当前页的写文件 //added by xxh for finish flag

	WORD  wCompress;	//3-->1d 4-->2d	
	WORD  wT4Option;	//0-->G3 1d, 1-->G3 2d
	WORD  wFaxMode;	//0--普通模式（204 98） 1--精细模式（204 196） 2--超精细模式（300 300暂时没用）
	WORD  wB4Flag;	// 0 -- A4 1---B4
}PAGEINFO, *PPAGEINFO;

typedef struct _HEADER
{
    WORD	wByteOrder;
    WORD	wTiffMark;
    DWORD	dwFirstIFDOffset;
}HEADER;

typedef struct _tagIFDENTRY
{
    WORD	wTag;
    WORD	wType;
    DWORD	dwCount;
    union
    {
        BYTE  byVal[4];
        WORD  wVal[2];
        DWORD dwValOrOffset;
    };
}IFDENTRY, *PIFDENTRY;

typedef struct _tagRational
{
    DWORD fraction;
    DWORD denominator;
}RATIONAL;

typedef struct TagT4Table
{
    UCHAR length;
    UCHAR code;
} T4TABLEENTRY;//T4_table_entry;

typedef struct _tagImagTag
{
    char bEndian;
    WORD wCompress;
	WORD wT4Option;
    WORD wFillOrder;
    DWORD dwStripNum;
    char cStripOfftype;
    char cStripByteCnttype;
    union
    {
        PWORD pwStripOff;
        PDWORD pdwStripOff;
    };
    union
    {
        PWORD pwStripByteCnt;
        PDWORD pdwStripByteCnt;
    };
    RATIONAL XResolution;
    RATIONAL YResolution;
    WORD wPageNum[2];

 
    DWORD dwProIdfOff;	//保存上页的便宜地址
    DWORD dwIfdOff;
    DWORD dwnextReadAddr; //

    DWORD dwImagSize;
    PVOID pvImagBuf;
    PCHAR pcImagPnt;
    WORD  wFaxMaxSpeed; //added by xxh for 扫描速度, 2003.8.25
    int   nPrintTime;	//added by xxh for 传真速度改进, 2004.6.9
	WORD  wB4Flag;		// 0 -- A4 1---B4
//	WORD  wPageWidth;	//记录页的像素宽 1728--Max_Fax3_Width--A4    2048--Max_Fax3_B4_Width---B4  
	WORD  bIsFine;		//记录页的精细度0 --- 普通(204*98 200*100) 1----精细(204*196 200*200) 2---超精细(300*300 尚未支持)
}IMAGTAG, *PIMAGTAG;

typedef struct tagFAX_OP
{
    char MsgBuf[100];
    UCHAR    dcs_msg[3];
    char    dcs_received;
    char    dis_received;
    char station[21];    // our station id
    char callid[21];     // our station id
    int  waittimes;

    union          // accesss HDLC msg as chars
    {
        HDLC_MSG hmsg;      // HDLC message area
        UCHAR   cmsg[68];
    } msg; //   and line status register

    int  FaxStat;
    char PageRcvStat;
    char PageSendStat;
    char SubStat;
    char SubSubStat;

    LONG total_bytes;
    LONG sent_bytes;
    char msgbuf[30];
    DWORD dwStartTime;//   DWORD start_time; //support ECM
    DWORD dwWaitTime; //   DWORD wait_time;
    char chDleFlag;                    // dle not seen yet
    char *nxtchar;                           // next receive address
    char connected;
    int  trainerror;
    int  nTrain;
    char issend; //1==send  0==rcv


    int     speed;
    int     nextspeed;                          // next link speed
	int		nFaxMaxSpeedPerCh; //added by xxj for MN-556 通道速度分开设置 2012.09.18 
	int		nFaxTypePerCh; //added by xxj for MN-556 通道速度分开设置 2012.09.18 

    unsigned long   pagelen;              // receive :bytes of receiving  page
    // send  :remain bytes of sending page

    int   curpagelen;   // send  :totoal bytes of sending page
    //int  fax_handle;  //masked by xxh for support ECM, 2007.3.12
    HANDLE fax_handle;   //added by xxh for support ECM, 2007.3.12
    char *page_buf;
    int page_offset;
    char page_end;
    //char fax_end;
    char mps_received;
    char UserStop;
    unsigned int  len;                               // string length
    char b[64];                             // work buffer pointer

    int is_fine;
    int rcv_fine;
    int train_count;
    int page_count;
    int send_size;
    int fax_error;
    int xoff_received;

    FAX_MULTI_FILE fmPool[SIZE]; //added by xxh for multi fax, 2004.10.13
    char ucMultiFax;    //added by xxh for multi fax, 2004.10.13
    int  nPageNumSend;   //added by xxh for multi fax, 2004.10.13

    //describe append fax file
    HANDLE  faxpool[SIZE]; //add by mjb 2001.11.14
    char bEndian[SIZE]; //add by mjb 2002.11.13 suppor_tiff
    int  opPnt; //add by mjb 2001.11.14
    int  addPnt; //add by mjb 2001.11.14
    CRITICAL_SECTION Sec; //add by mjb 2001.11.14
    BOOL  bhangup; //add by mjb 2001.11.14
    int   curFileNum; //add by mjb 2001.11.5

    DWORD dwRcvBreakCnt; //added by xxh for Ganada Fax, 2008.2.18
    //UCHAR ucRcvBreakCnt; //add by mjb 2002.05.20 //masked by xxh for Ganada Fax, 2008.2.18

    int   nNoDataCnt; //soft-fax mjb 2002.08.21

    //add by mjb 2002.11.06 support_tiff
    BYTE bFlag;  //FAX OR TIFF document
    PAGEINFO PageInfo[MAXPAGENUM];
    WORD byPageNum;
    UCHAR ucTagReady; //added by xxh for support Ecm, 2007.3.12
    IMAGTAG ImagTag;
    WORD wChFaxState;
    WORD wFaxDspStatus; //added by xxh for Dsp Status
    int nCountPage; //added by xxh for 增加指定页发送传真, 2003.4.15

	//0: 传真正常结束；1:传真非正常结束； 2:传真还没结束，只是从V.34跳转到V.17
    int bFaxToPhone; //added by xxh phone_fax, 2003.7.23
					
    UCHAR ucFaxEnd; //1-传真数据发送完成 0-数据没有发送完成  //added by xxh for 软传真支持4路, 2004.2.9
    UCHAR ucMCF_Mps;//发送的mcp对方没有收到      //added by xxh for 软传真支持4路, 2004.2.9
    UCHAR go;  //added by xxh for 软传真支持4路, 2004.2.23 //表示传真是否在处理文件句柄
    UCHAR ucEopReceived; //added by xxh for 软传真收DCN, 2004.2.23

    UCHAR bDeleteFile;   //added by xxh for delete file, 2004.4.6
    char  szFileName[MAX_PATH]; //added by xxh for delete file, 2004.4.6
    UCHAR bGetDis;  //added by xxh for fax send speed, 2005.6.15

    int   nRcvDisTimes; //added by xxh for more dis receive, 2006.9.5
    int   nDcsTimes; //by xxh for support ECM
    FAX_ECM  EcmTab;   //Ecm数据发送结构 //added by xxh for support ECM, 2006.11.23
    ECM_RCVDATA EcmRcv;   //Ecm数据接收结构 //added by xxh for support ECM, 2006.11.29
    int  nFaxEndReason;  //获取传真失败原因值
    BOOL bOpFax144;   //16C/fax support ECM
    BOOL bOpShutEcho;   //added by xxh for 10f fax
    LONG nClearInVoiceOnRxDT; //added by xxh for 10f fax
    int  nMsgLen; //added by xxh for support 2 dimensional code, 2007.7.24
    int  nMCFTimes;
    UCHAR ucDcnReady; //added by xxh for support 16C/Fax, 2007.11.2
    int  nCTCFlag; //added by xxh for Ganada Fax, 2008.2.18
    int  nTrainFlag; //added by xxh for Canada Fax Train, 2008.2.28
    DWORD dwRRT5;  //added by xxh for 240D for Fax, 2008.2.28
	int	 nPageTime;//开始收传真时能承受的干扰次数

	int	 nEchoFlag;	//跟踪语音通道的回波原始值

	//T6 Handle //added by xxh for T6
	int	nPageStep;	//Page 处理 步点 idle--空闲(default)，所有处理完成后都回到idle
	int nPageRcvOk;	//page 接收的页面质量标志 2--ok  1 -- error  0--未处理(default)
	
	//+++start+++ added by netwolf for v.34,2010.11.02
	int nHighSpeed;	//v.34的速度上限
	int nLowSpeed;		//v.34的速度下限
	//+++ end +++ added by netwolf for v.34,2010.11.02


	int		n2Dimensional;		//0--MH	 1--MR	 2--MMR			//added by xxh for support 2 dimensional code, 2007.7.24	
	int		nOpFax_CodeMode;	//0--MH  1--MR   2--MMR

	UCHAR ucFaxType;
	int	chDlePairFlag;
    BOOL bOpFaxV34;		//added by netwolf for v.34,2010.11.05
	UCHAR ucHitNum;		//added by netwolf for analyze v.34 no carrier at phase rcvpage,2010.11.10
	char ucStopLink;	//added by netwolf for SHF卡总线断开链接
	
	WORD  wB4Flag;		//0---A4 1---B4
	WORD  bNextPageDif; // 0---不相同  1---相同
	//WORD  wPageWidth;
	//UCHAR ucSetChTypeFlag;
	WORD  wV8Flag;
}FAX_OP, *PFAX_OP;

#pragma pack()

TIFF_CPP int AnalyzeEcmCode(PFAX_OP pFaxOp, PUCHAR pBuf, int nLen, int * pnFrame, int * pucFlag);  //added by xxh for support ECM, 2006.12.29
TIFF_CPP int AnalyzeEcmRcvPage(PFAX_OP pFaxOp);   //added by xxh for support ECM, 2006.12.29
TIFF_CPP int AddRcvPageNO(PFAX_OP pFaxOp);    //added by xxh for finish flag
TIFF_CPP int InitFaxFileHead(PFAX_OP pFaxOp);   //added by xxh for support ECM
TIFF_CPP int InitFaxFileTag(PFAX_OP pFaxOp);   //added by xxh for support ECM
TIFF_CPP int UpdateFaxFileTag(PFAX_OP pFaxOp);   //added by xxh for support ECM
TIFF_CPP int AnalyzePageData(BYTE *lpDataBuf,DWORD dwDataSize, PPAGEINFO lpPageInfo);
TIFF_CPP int AnalyzeV34PageData(BYTE *lpDataBuf, DWORD dwDataSize, PPAGEINFO lpPageInfo);
//+++ end +++ added by netwolf for v.34,2010.11.05
TIFF_CPP int Analyze1DPageData(BYTE *lpDataBuf, PPAGEINFO lpPageInfo);
TIFF_CPP int Analyze2DPageData(BYTE *lpDataBuf, PPAGEINFO lpPageInfo);
TIFF_CPP int AnalyzeG4PageData(BYTE *lpDataBuf, PPAGEINFO lpPageInfo);

TIFF_CPP int WriteTifTag(HANDLE hFile, PPAGEINFO lpPageInfo);

TIFF_CPP DWORD proceedInfo(
    PPAGEINFO lpPageInfo,
    WORD byPageNum);
TIFF_CPP WORD btol(WORD wData);
TIFF_CPP DWORD btol(DWORD dwData);
TIFF_CPP int  analyzeDirectoryEntry(
    HANDLE  hFile,
    PIFDENTRY lpDE,
    PIMAGTAG pImagTag);
TIFF_CPP int EcmMoveSendData(PFAX_OP pFaxOp);
TIFF_CPP int ClearPartialMem(PFAX_OP pFaxOp); //added by xxh for support EcM
TIFF_CPP int PartialPageHandle(PFAX_OP pFaxOp); //added by xxh for support ECM
TIFF_CPP void StoreEcmData(PECM_RSDATA pRS, PUCHAR sz, DWORD dwLen);
TIFF_CPP int AllocMemForRSEcm(PFAX_ECM pFaxEcm, DWORD dwLen, DWORD dwFrameSize); //support ECM
TIFF_CPP int ReleaseRSEcm(PFAX_ECM p, int nFrame);
TIFF_CPP int EcmMoveRsPack(PFAX_OP pFaxOP);  //added by xxh for support ECM
TIFF_CPP int EcmCombine(PFAX_OP pFaxOp); //added by xxh for Fax support ECM, 2006.11.23

//+++start+++ marsked by netwolf for EcmConvertTif,2010.11.25
//TIFF_CPP int EcmMHToMMR(PFAX_OP pFaxOp);
// TIFF_CPP int EcmMRToMMR(PFAX_OP pFaxOp);
//+++ end +++ marsked by netwolf for EcmConvertTif,2010.11.25

//+++start+++ added by netwolf for 剩余的编码转换,2010.11.23
TIFF_CPP int EcmConvertTif(PFAX_OP pFaxOp,int nSrcType,int nDstType);

TIFF_CPP int EcmPreparData(PFAX_OP pFaxOp,int nSrcType,int nDstType);
//+++ end +++ added by netwolf for 剩余的编码转换,2010.11.23
TIFF_CPP DWORD TiffConvert(PUCHAR * puBuf, DWORD dwSrcLen, int nSrcType, int nDstType, BOOL bIsFile, WORD bB4Flag);

TIFF_CPP int combine(PFAX_OP pFaxOp, int nSrcType, int nDstType);	//changed by netwolf for 文件自适应，2010.12.09
TIFF_CPP int MHCombine(HANDLE hFile, PIMAGTAG pImagTag);  //added by xxh for Fax Support MH, 2004.4.17
TIFF_CPP int checkTiff(HANDLE hFile, PIMAGTAG pImagTag);
TIFF_CPP int TifPageMatch(HANDLE h, PFAX_OP pFaxOp);
TIFF_CPP short f_get_bit(UCHAR *BaseAdd, DWORD dwSize, DWORD *pdw, UCHAR*pucBit,DWORD * pdwCurPnt,short *pw,short * pc); //added by xxh for xp fax, 2004.5.31
//added by xxh for support ECM, 2006.11.29
TIFF_CPP int  EcmMoveBit(PUCHAR pt, DWORD dwTotalLen, UCHAR ucMove, PUCHAR ps, DWORD dwSize, PUCHAR pucBit);

//1、 标记added by xxh for 196, 2003.7.31
//  支持高分辨率
//2、 标记by xxh for 支持扫描速度, 2003.8.1
//  发送传真时候调整传真的扫描速度
//support tiff 2002.11.08
#include "platform/compat.h"
#define TIFF_DEBUG 1			//用来打印Tiff的Tag信息
#define TIFF_CPP
#define MAX_NULL_NUMBER  48 //added by xxh for 支持扫描速度, 2003.8.1
#define END_OF_NOW   -14  //added by xxh for support Ecm, 2006.12.29
#define HDLC_7E    1000 //added by xxh for support ECm, 2006.12.29

#include "tiff.h"
#include "Gsm.h" //added by xxh for support ECM, 2006.11.23
#include "stdio.h"
//added by xxh for Fax Support MH, 2007.4.17
struct  fax3_encode_entry                        // encode entry
{
    UCHAR code;									// codeword (right justified) Hex maybe better
    UCHAR bits;									// length of codeword in bits
} encode_table[96][2] =							// encode codeword table

{
    { {   53,  8 }, {   55, 10 } },         //    0
    { {    7,  6 }, {    2,  3 } },         //    1
    { {    7,  4 }, {    3,  2 } },         //    2
    { {    8,  4 }, {    2,  2 } },         //    3
    { {   11,  4 }, {    3,  3 } },         //    4
    { {   12,  4 }, {    3,  4 } },         //    5
    { {   14,  4 }, {    2,  4 } },         //    6
    { {   15,  4 }, {    3,  5 } },         //    7
    { {   19,  5 }, {    5,  6 } },         //    8
    { {   20,  5 }, {    4,  6 } },         //    9
    { {    7,  5 }, {    4,  7 } },         //   10
    { {    8,  5 }, {    5,  7 } },         //   11
    { {    8,  6 }, {    7,  7 } },         //   12
    { {    3,  6 }, {    4,  8 } },         //   13
    { {   52,  6 }, {    7,  8 } },         //   14
    { {   53,  6 }, {   24,  9 } },         //   15
    { {   42,  6 }, {   23, 10 } },         //   16
    { {   43,  6 }, {   24, 10 } },         //   17
    { {   39,  7 }, {    8, 10 } },         //   18
    { {   12,  7 }, {  103, 11 } },         //   19
    { {    8,  7 }, {  104, 11 } },         //   20
    { {   23,  7 }, {  108, 11 } },         //   21
    { {    3,  7 }, {   55, 11 } },         //   22
    { {    4,  7 }, {   40, 11 } },         //   23
    { {   40,  7 }, {   23, 11 } },         //   24
    { {   43,  7 }, {   24, 11 } },         //   25
    { {   19,  7 }, {  202, 12 } },         //   26
    { {   36,  7 }, {  203, 12 } },         //   27
    { {   24,  7 }, {  204, 12 } },         //   28
    { {    2,  8 }, {  205, 12 } },         //   29
    { {    3,  8 }, {  104, 12 } },         //   30
    { {   26,  8 }, {  105, 12 } },         //   31
    { {   27,  8 }, {  106, 12 } },         //   32
    { {   18,  8 }, {  107, 12 } },         //   33
    { {   19,  8 }, {  210, 12 } },         //   34
    { {   20,  8 }, {  211, 12 } },         //   35
    { {   21,  8 }, {  212, 12 } },         //   36
    { {   22,  8 }, {  213, 12 } },         //   37
    { {   23,  8 }, {  214, 12 } },         //   38
    { {   40,  8 }, {  215, 12 } },         //   39
    { {   41,  8 }, {  108, 12 } },         //   40
    { {   42,  8 }, {  109, 12 } },         //   41
    { {   43,  8 }, {  218, 12 } },         //   42
    { {   44,  8 }, {  219, 12 } },         //   43
    { {   45,  8 }, {   84, 12 } },         //   44
    { {    4,  8 }, {   85, 12 } },         //   45
    { {    5,  8 }, {   86, 12 } },         //   46
    { {   10,  8 }, {   87, 12 } },         //   47
    { {   11,  8 }, {  100, 12 } },         //   48
    { {   82,  8 }, {  101, 12 } },         //   49
    { {   83,  8 }, {   82, 12 } },         //   50
    { {   84,  8 }, {   83, 12 } },         //   51
    { {   85,  8 }, {   36, 12 } },         //   52
    { {   36,  8 }, {   55, 12 } },         //   53
    { {   37,  8 }, {   56, 12 } },         //   54
    { {   88,  8 }, {   39, 12 } },         //   55
    { {   89,  8 }, {   40, 12 } },         //   56
    { {   90,  8 }, {   88, 12 } },         //   57
    { {   91,  8 }, {   89, 12 } },         //   58
    { {   74,  8 }, {   43, 12 } },         //   59
    { {   75,  8 }, {   44, 12 } },         //   60
    { {   50,  8 }, {   90, 12 } },         //   61
    { {   51,  8 }, {  102, 12 } },         //   62
    { {   52,  8 }, {  103, 12 } },         //   63
    { {   27,  5 }, {   15, 10 } },         //   64
    { {   18,  5 }, {  200, 12 } },         //  128
    { {   23,  6 }, {  201, 12 } },         //  192
    { {   55,  7 }, {   91, 12 } },         //  256
    { {   54,  8 }, {   51, 12 } },         //  320
    { {   55,  8 }, {   52, 12 } },         //  384
    { {  100,  8 }, {   53, 12 } },         //  448
    { {  101,  8 }, {  108, 13 } },         //  512
    { {  104,  8 }, {  109, 13 } },         //  576
    { {  103,  8 }, {   74, 13 } },         //  640
    { {  204,  9 }, {   75, 13 } },         //  704
    { {  205,  9 }, {   76, 13 } },         //  768
    { {  210,  9 }, {   77, 13 } },         //  832
    { {  211,  9 }, {  114, 13 } },         //  896
    { {  212,  9 }, {  115, 13 } },         //  960
    { {  213,  9 }, {  116, 13 } },         // 1024
    { {  214,  9 }, {  117, 13 } },         // 1088
    { {  215,  9 }, {  118, 13 } },         // 1152
    { {  216,  9 }, {  119, 13 } },         // 1216
    { {  217,  9 }, {   82, 13 } },         // 1280
    { {  218,  9 }, {   83, 13 } },         // 1344
    { {  219,  9 }, {   84, 13 } },         // 1408
    { {  152,  9 }, {   85, 13 } },         // 1472
    { {  153,  9 }, {   90, 13 } },         // 1536
    { {  154,  9 }, {   91, 13 } },         // 1600
    { {   24,  6 }, {  100, 13 } },         // 1664
    { {  155,  9 }, {  101, 13 } },         // 1728
	{ {    8, 11 }, {    8, 11 } },         // 1792
	{ {  0xc, 11 }, {  0xc, 11 } },         // 1856
	{ {  0xd, 11 }, {  0xd, 11 } },         // 1920
	{ { 0x12, 12 }, { 0x12, 12 } },         // 1984
	{ { 0x13, 12 }, { 0x13, 12 } },         // 2048
	//先支持到B4，以后需要再更新此表
};

static const T4TABLEENTRY MR_Codes[] =	//R1 - C1 决定 
{
    { 7, 0x03},	//0        /* VR3          0000 011 */	
    { 6, 0x03}, //1        /* VR2          0000 11 */		
    { 3, 0x03}, //2        /* VR1          011 */
    { 1, 0x01}, //3        /* V0           1 */
    { 3, 0x02}, //4        /* VL1          010 */
    { 6, 0x02}, //5        /* VL2          0000 10 */
    { 7, 0x02}, //6        /* VL3          0000 010 */
    { 3, 0x01}, //7        /* horizontal   001 */
    { 4, 0x01}  //8        /* pass         0001 */
};
#ifdef CODEC_WITH_BLOCKS
DWORD ConvertFactory2(PFAX_OP pFaxOp);	//added by netwolf for 统一内存大小,2010.12.02
#endif
DWORD ConvertFactory(PUCHAR pBuf, DWORD dwBufLen, PTagMRDATA pMr, int nSrcType, int nDstType, BOOL bIsFine, WORD bB4Flag);//added by netwolf for 转换文件类型
int	GetG3FileType(PUCHAR puc,DWORD dwDataLen,int nType);	//added by netwolf for 获取文件的真正类型
extern int	MHFixData(PCHAR pSource, DWORD dwsSourceLen, PCHAR pTarget, DWORD * pDataLen, int nLineLen);

BOOL		IsCRCRight(PUCHAR m_cBuf, short m_nByteCount);
DWORD		G4CountRowNum(UCHAR *pStr, PPAGEINFO lpPageInfo);

short	decode_black_word(PUCHAR puc, PDATASTRUCT pDt);
short	decode_black_run (PUCHAR puc, PDATASTRUCT pDt);
short	decode_white_word(PUCHAR puc, PDATASTRUCT pDt);
short	decode_white_run (PUCHAR puc, PDATASTRUCT pDt);
inline BYTE		next_bit(PUCHAR puc, PDATASTRUCT pDt);
short	null_mode(PUCHAR puc, PDATASTRUCT pDt);
inline int		PutFax3Code(PTagMRDATA pMr, WORD nCode, UCHAR nBit);
WORD	ReserveCode(unsigned short sh);
inline int		PutFax3Span(PTagMRDATA pMr, int nColor, int nLen);
inline int		PutFax3Run(PTagMRDATA pMr, PMRCODESTRUCT pMrCode);
//+++start+++ added by xxh for support ECM, 2006.11.29

WORD crctab16[] =
{
    0x0000, 0x1189, 0x2312, 0x329b, 0x4624, 0x57ad, 0x6536, 0x74bf,
    0x8c48, 0x9dc1, 0xaf5a, 0xbed3, 0xca6c, 0xdbe5, 0xe97e, 0xf8f7,
    0x1081, 0x0108, 0x3393, 0x221a, 0x56a5, 0x472c, 0x75b7, 0x643e,
    0x9cc9, 0x8d40, 0xbfdb, 0xae52, 0xdaed, 0xcb64, 0xf9ff, 0xe876,
    0x2102, 0x308b, 0x0210, 0x1399, 0x6726, 0x76af, 0x4434, 0x55bd,
    0xad4a, 0xbcc3, 0x8e58, 0x9fd1, 0xeb6e, 0xfae7, 0xc87c, 0xd9f5,
    0x3183, 0x200a, 0x1291, 0x0318, 0x77a7, 0x662e, 0x54b5, 0x453c,
    0xbdcb, 0xac42, 0x9ed9, 0x8f50, 0xfbef, 0xea66, 0xd8fd, 0xc974,
    0x4204, 0x538d, 0x6116, 0x709f, 0x0420, 0x15a9, 0x2732, 0x36bb,
    0xce4c, 0xdfc5, 0xed5e, 0xfcd7, 0x8868, 0x99e1, 0xab7a, 0xbaf3,
    0x5285, 0x430c, 0x7197, 0x601e, 0x14a1, 0x0528, 0x37b3, 0x263a,
    0xdecd, 0xcf44, 0xfddf, 0xec56, 0x98e9, 0x8960, 0xbbfb, 0xaa72,
    0x6306, 0x728f, 0x4014, 0x519d, 0x2522, 0x34ab, 0x0630, 0x17b9,
    0xef4e, 0xfec7, 0xcc5c, 0xddd5, 0xa96a, 0xb8e3, 0x8a78, 0x9bf1,
    0x7387, 0x620e, 0x5095, 0x411c, 0x35a3, 0x242a, 0x16b1, 0x0738,
    0xffcf, 0xee46, 0xdcdd, 0xcd54, 0xb9eb, 0xa862, 0x9af9, 0x8b70,
    0x8408, 0x9581, 0xa71a, 0xb693, 0xc22c, 0xd3a5, 0xe13e, 0xf0b7,
    0x0840, 0x19c9, 0x2b52, 0x3adb, 0x4e64, 0x5fed, 0x6d76, 0x7cff,
    0x9489, 0x8500, 0xb79b, 0xa612, 0xd2ad, 0xc324, 0xf1bf, 0xe036,
    0x18c1, 0x0948, 0x3bd3, 0x2a5a, 0x5ee5, 0x4f6c, 0x7df7, 0x6c7e,
    0xa50a, 0xb483, 0x8618, 0x9791, 0xe32e, 0xf2a7, 0xc03c, 0xd1b5,
    0x2942, 0x38cb, 0x0a50, 0x1bd9, 0x6f66, 0x7eef, 0x4c74, 0x5dfd,
    0xb58b, 0xa402, 0x9699, 0x8710, 0xf3af, 0xe226, 0xd0bd, 0xc134,
    0x39c3, 0x284a, 0x1ad1, 0x0b58, 0x7fe7, 0x6e6e, 0x5cf5, 0x4d7c,
    0xc60c, 0xd785, 0xe51e, 0xf497, 0x8028, 0x91a1, 0xa33a, 0xb2b3,
    0x4a44, 0x5bcd, 0x6956, 0x78df, 0x0c60, 0x1de9, 0x2f72, 0x3efb,
    0xd68d, 0xc704, 0xf59f, 0xe416, 0x90a9, 0x8120, 0xb3bb, 0xa232,
    0x5ac5, 0x4b4c, 0x79d7, 0x685e, 0x1ce1, 0x0d68, 0x3ff3, 0x2e7a,
    0xe70e, 0xf687, 0xc41c, 0xd595, 0xa12a, 0xb0a3, 0x8238, 0x93b1,
    0x6b46, 0x7acf, 0x4854, 0x59dd, 0x2d62, 0x3ceb, 0x0e70, 0x1ff9,
    0xf78f, 0xe606, 0xd49d, 0xc514, 0xb1ab, 0xa022, 0x92b9, 0x8330,
    0x7bc7, 0x6a4e, 0x58d5, 0x495c, 0x3de3, 0x2c6a, 0x1ef1, 0x0f78,
};

#define NULL_MODE			9
#define PASS_MODE			8
#define HORIZONTAL_MODE		7
#define VERTICAL_V0_MODE	3
#define VERTICAL_VR1_MODE	2
#define VERTICAL_VR2_MODE	1
#define VERTICAL_VR3_MODE	0
#define VERTICAL_VL1_MODE	4
#define VERTICAL_VL2_MODE	5
#define VERTICAL_VL3_MODE	6
#define EXT_MODE_UNCOMPRESSED 10
#define ERROR_MODE			11
#define ERROR_MODE_1		12

//MH====================
#define INVALID_CODE	0//-1
#define INCOMPLETE_CODE 0//-2
#define EOL_CODE		-3

#define Max_Fax3_Width	1728
#define Max_Fax3_B4_Width 2048

#define COLOR_WHITE 1
#define COLOR_BLACK 0

void DebugMsg(LPTSTR lpszMessage, ...)
{
    va_list VAList;
    static TCHAR   szMsgBuf[1024];

    // Pass the variable parameters to wvsprintf to be formated.
    va_start(VAList, lpszMessage);
    wvsprintf(szMsgBuf, lpszMessage, VAList);
    va_end(VAList);

    OutputDebugString(szMsgBuf);
}
// 计算给定长度数据的16位CRC。
WORD GetCrc16(UCHAR* pData, int nLength)
{
    WORD fcs = 0xffff;    // 初始化

    while (nLength > 0)
    {
        fcs = (fcs >> 8) ^ crctab16[(fcs ^ *pData) & 0xff];
        nLength--;
        pData++;
    }

    return ~fcs;    // 取反
}

// 检查给定长度数据的16位CRC是否正确。
bool IsCrc16Good(UCHAR* pData, int nLength)
{
    WORD fcs = 0xffff;    // 初始化

    while (nLength > 0)
    {
        fcs = (fcs >> 8) ^ crctab16[(fcs ^ *pData) & 0xff];
        nLength--;
        pData++;
    }

    return (fcs == 0xf0b8);  // 0xf0b8是CRC-ITU的"Magic Value"
}

//+++end+++ added by xxh for support ECM, 2006.11.29

void reserve(unsigned char* pBuf, ULONG dwSize)
{
    unsigned int i, j;
    unsigned char cAux, cTmp;

    for (i = 0; i < dwSize; i++)
    {
        cAux = *(pBuf + i);
        cTmp = 0;

        for (j = 0; j < 8; j++)
            cTmp |= ((cAux & 1 << j) >> j) << (7 - j);

        *(pBuf + i) = cTmp;
    }

    return;
}

ULONG single(unsigned char* pBuf, ULONG dwSize)
{
    unsigned char uctmp;
    ULONG i, bflag, dwLen;
    bflag = 0;
    dwLen = 0;

    for (i = 0; i < dwSize; i++)
    {
        uctmp = *(pBuf + i);

        if (uctmp == DLE)
        {
            if (bflag)
            {
                bflag = 0;
                continue;
            }
            else
            {
                bflag = 1;
            }
        }
        else
            bflag = 0;

        *(pBuf + dwLen++) = uctmp;
    }

    if (*(WORD *)(pBuf + dwLen - 2) == 0x0310)  //delete DLE EXT
        dwLen -= 2;

    return dwLen;
}

//从fbuffer中读取下一字节;如果缓冲区中的数据已读完,则从
//G3文件中读入缓冲区,并将计数器置零.直到读完本页.
//short f_get_next_byte(UCHAR *BaseAdd, DWORD dwSize)   //masked by xxh for xp fax, 2004.5.31
short f_get_next_byte(UCHAR *BaseAdd, DWORD dwSize, DWORD *pDw,DWORD * pdwCurPnt) //added by xxh for xp fax, 2004.5.31
{
    DWORD dwCurPnt = 0;

	short sRet=0;
	dwCurPnt=*pdwCurPnt;	//增加pdwCurPnt的目的仅仅是为了在最上层保存这个变量！其他逻辑和原逻辑完全一致！

    if (dwCurPnt == dwSize)
    {
        dwCurPnt = 0;
        return -1;
    }

    if (pDw != NULL)
        *pDw = dwCurPnt;  //added by xxh for xp fax, 2004.5.31

	sRet= *(BaseAdd + dwCurPnt);
	dwCurPnt++;	//point to next pos.
	*pdwCurPnt=dwCurPnt;

    return sRet; 
}

// 利用f_get_next_byte()函数读取下一字节,并处理DLE
//short f_get_byte(UCHAR *BaseAdd, DWORD dwSize)   //masked by xxh for xp fax, 2004.5.31
//masked by pgy
// short f_get_byte(UCHAR *BaseAdd, DWORD dwSize, DWORD *pdw) //added by xxh for xp fax, 2004.5.31
// {
//     short v;
// 
//     /* while (1)
//      {
//       v = f_get_next_byte(BaseAdd, dwSize);
//       if(v == -1)  return(-1);
// 
//       if (v == DLE)
//       {
//        v = f_get_next_byte(BaseAdd, dwSize);
//        if(v == -1)  return(-1);
// 
//        if (v == DLE)  return(v);
//       }
//       else return(v);
//       }
//     */
//     //v = f_get_next_byte(BaseAdd, dwSize);   //masked by xxh for xp fax, 2004.5.31
//     v = f_get_next_byte(BaseAdd, dwSize, pdw);  //added by xxh for xp fax, 2004.5.31
//     return(v);
// }

//读入F_PTR指向的字节的一个BIT
//-1 出错或文件结束;0 BIT=0; 1 BIT=1
//short f_get_bit(UCHAR *BaseAdd, DWORD dwSize)    //masekd by xxh for xp fax, 2004.5.31
short f_get_bit(UCHAR *BaseAdd, DWORD dwSize, DWORD *pdw, UCHAR *pucBit,DWORD * pdwCurPnt,short *pw,short * pc) //added by xxh for xp fax. 2004.5.31
{
    short   w, c = 0;

	w=*pw;	//增加pw和pc的目的仅为w，c这两个变量的保存方式由静态改为参数保存，不改变原有逻辑。
	c=*pc;

    w >>= 1;
    //if( f_ptr == f_buffer || c == 0)
    //+++start+++ added by xxh for Fax Support MH, 2006.4.17

    if (pucBit != NULL)
    {
        if (*pucBit == 0xFF)
            c = 0;
    }

    //+++end+++  added by xxh for Fax Support MH, 2006.4.17
    if (c == 0)
    {
        //w = f_get_byte(BaseAdd, dwSize); //masked by xxh for xp fax, 2004.5.31
        w = f_get_next_byte(BaseAdd, dwSize, pdw,pdwCurPnt); //added by xxh for xp fax, 2004.5.31

        if (w == -1)
		{
			*pw=w;
			*pc=c;
			return(-1);
		}

        c = 8;
    }

    c--;

    if (pucBit != NULL)
        *pucBit = (UCHAR)c;

	*pw=w;
	*pc=c;
    return(w & 1);
}



int f_get_eol(UCHAR *BaseAdd, DWORD dwSize,DWORD * pdwCurPnt,short *pw,short * pc)
{
    short a, b;

    for (a = 0xfff; a != 1;)
    {
        //b = f_get_bit(BaseAdd, dwSize); //masked by xxh for xp fax, 2004.5.31
        b = f_get_bit(BaseAdd, dwSize, NULL, NULL,pdwCurPnt,pw,pc);  //added by xxh for xp fax, 2004.5.31

        if (b == -1) return -1;

        a = ((a << 1) | b) & 0xfff;
    }

    return 1;
}
//读取一个G3页,页象素阵列存放于page中
DWORD f_get_lines(UCHAR *BaseAdd, DWORD dwSize,DWORD * pdwCurPnt,short *pw,short * pc)
{
    int nRet;
    DWORD dwLines = 0;

    nRet = f_get_eol(BaseAdd, dwSize,pdwCurPnt,pw,pc);

    while (nRet == 1)
    {
        nRet = f_get_eol(BaseAdd, dwSize,pdwCurPnt,pw,pc);
        dwLines++;
    }
	DebugMsg("Lines = %d", dwLines);
    return dwLines;
}
//+++start+++ added by netwolf for 去除MR黑线，2010.11.25
int _f_get_eol(UCHAR *BaseAdd, DWORD dwSize,DWORD * pdwCurPnt,short *pw,short * pc,BOOL& bSpanValue)
{
    short a, b;
	bSpanValue = FALSE;
    for (a = 0xfff; a != 1;)
    {
        //b = f_get_bit(BaseAdd, dwSize); //masked by xxh for xp fax, 2004.5.31
        b = f_get_bit(BaseAdd, dwSize, NULL, NULL,pdwCurPnt,pw,pc);  //added by xxh for xp fax, 2004.5.31

        if (b == -1) return -1;

        a = ((a << 1) | b) & 0xfff;

		if(a != 1 && b == 1)
			bSpanValue = TRUE;
    }

    return 1;
}
DWORD _f_get_lines(UCHAR *BaseAdd, DWORD dwSize,DWORD * pdwCurPnt,short *pw,short * pc)
{
    int nRet;
    DWORD dwLines = 0;
	BOOL bSpanValue = FALSE;
    nRet = f_get_eol(BaseAdd, dwSize,pdwCurPnt,pw,pc);

    while (nRet == 1)
    {
        nRet = _f_get_eol(BaseAdd, dwSize,pdwCurPnt,pw,pc,bSpanValue);
       if(bSpanValue) dwLines++;
    }
	DebugMsg("Lines = %d", dwLines);
    return dwLines;
}
//+++ end +++ added by netwolf for 去除MR黑线，2010.11.25
//+++start+++ added by xxh for support ECM, 2006.12.29

short read_bit(PUCHAR puc, DWORD dw,DWORD * pdwCurPnt,short *pw,short * pc)
{
    short sh = f_get_bit(puc, dw, NULL, NULL,pdwCurPnt,pw,pc);

    if (sh == -1) return  END_OF_NOW;
    else   return  sh;
}

short Search_7EFlag(PUCHAR puc, DWORD dw,DWORD * pdwCurPnt,short *pw,short * pc)
{

    short count  = 0;
    short syn_ok = 0;
    short i      = 1;

    while (i == 1)
    {
        i = read_bit(puc, dw,pdwCurPnt,pw,pc);

        if (i == END_OF_NOW)
            return END_OF_NOW;
    }

    count = 1;

    while (syn_ok == 0)
    {
        if (count == 8)
            syn_ok = 1;

        if ((i = read_bit(puc, dw,pdwCurPnt,pw,pc)) == END_OF_NOW)
            return END_OF_NOW;

        switch (count)
        {
        case 0:

            if (i) count = 0;
            else  count = 1;

            break;

        case 1:
            if (i) count = 2;
            else  count = 1;

            break;

        case 2:
            if (i) count = 3;
            else  count = 1;

            break;

        case 3:
            if (i) count = 4;
            else  count = 1;

            break;

        case 4:
            if (i) count = 5;
            else  count = 1;

            break;

        case 5:
            if (i) count = 6;
            else  count = 1;

            break;

        case 6:
            if (i) count = 7;
            else  count = 1;

            break;

        case 7:
            if (i) count = 0;
            else
            {
                count = 8; syn_ok = 1;
            }

            break;
        }
    }

    return  syn_ok;
}

short Read_Short(PUCHAR puc, DWORD dwLen, short codelen , unsigned short sok,DWORD * pdwCurPnt,short *pw,short * pc)
{
    unsigned short tm = 0 , i;
    short j;
    short insertflag = 0;
    static short m_t1 = 0;
    i = codelen;

    while (i > 0)
    {
        tm >>= 1;

        if ((j = read_bit(puc, dwLen,pdwCurPnt,pw,pc)) == END_OF_NOW) return END_OF_NOW;

        if (j)
        {
            m_t1 += 1;
            tm |= 0x8000;

            if (m_t1 == 6)
            {
                if ((j = read_bit(puc, dwLen,pdwCurPnt,pw,pc)) == END_OF_NOW) return END_OF_NOW;

                if (j)
                {
                    m_t1 = 0;
                    return(0x00ff);
                }
                else
                {
                    m_t1 = 0;
                    insertflag = 0;
                    return(HDLC_7E);
                }
            }
        }
        else
            if ((m_t1 == 5) && (sok == 1))
            {
                insertflag = 1;
                tm <<= 1;
                m_t1 = 0;
                i++;
            }
            else m_t1 = 0;

        i--;
    }

    tm >>= 8;

    return (tm & 0x00ff);
}

int AnalyzeEcmRcvPage(PFAX_OP pFaxOp)
{
    UCHAR ucFlag;
    UCHAR ucPage, ucBlock, ucFrame;

    ucFlag = pFaxOp->msg.hmsg.data[0];
    ucPage = pFaxOp->msg.hmsg.data[1];
    ucBlock = pFaxOp->msg.hmsg.data[2];
    ucFrame = pFaxOp->msg.hmsg.data[3];
    pFaxOp->EcmRcv.ucRcvPage = ucPage;
    pFaxOp->EcmRcv.ucRcvBlock = ucBlock; //这个要用起来，对于大文件传真时能用的着

    //if(pFaxOp->EcmRcv.ucRcvFrame < ucFrame) //防止重收时被覆盖

    if (pFaxOp->EcmRcv.ucReRcvTimes == 0  && pFaxOp->EcmRcv.ucRcvFrame == 0) 
		pFaxOp->EcmRcv.ucRcvFrame = ucFrame; //第一次发的是总帧数

    for (int i = 0; i < pFaxOp->EcmRcv.ucRcvFrame; i++)
    {
        if (pFaxOp->EcmRcv.pCheckFlag[i]) return 0; //此条件是否过严
    }

    return 1; //added by xxh for Ganada Fax OK, 2008.2.28

    //masked by xxh for Ganada Fax OK, 2008.2.18
    /*if(ucFrame == 0 && pFaxOp->EcmRcv.nStartFrame == 0) return 2; //上次接收成功
    if(pFaxOp->EcmRcv.nStartFrame - 1 >= ucFrame){
     return 1;
    }
    else{
     return 0;
    }*/
    //masked by xxh for Ganada Fax OK, 2008.2.18
}

//+++start+++ added by xxh for finish flag
int AddRcvPageNO(PFAX_OP pFaxOp)
{
    if ((++pFaxOp->byPageNum) >= MAXPAGENUM)  pFaxOp->byPageNum = MAXPAGENUM - 1;

    pFaxOp->PageInfo[pFaxOp->byPageNum].dwFinishFlag = 0;

    pFaxOp->PageInfo[pFaxOp->byPageNum].dwStartFlag  = 0;

    return 1;
}

//+++end+++  added by xxh for finish flag
int InitFaxFileHead(PFAX_OP pFaxOp) //init FaxFile head
{
    char fax_head[128];
    DWORD dwWrite;
    HEADER header;
    DWORD dwTemp;

    if (pFaxOp->fax_handle != INVALID_HANDLE_VALUE) return 2;

    pFaxOp->fax_handle = CreateFile(pFaxOp->szFileName, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ, NULL, CREATE_ALWAYS, 0, NULL);

    if (pFaxOp->fax_handle == INVALID_HANDLE_VALUE) return 0;

    if (pFaxOp->bFlag == FAX)
    {
        strncpy(fax_head, "G3", 2);
        if (!WriteFile(pFaxOp->fax_handle, fax_head, 128, &dwWrite, NULL)) return 0;
    }

    if (pFaxOp->bFlag == TIFF)
    {
        pFaxOp->byPageNum   = 0;
        pFaxOp->PageInfo[0].dwStartFlag		= 0; //added by xxh for finish flag, 2007.7.9
        pFaxOp->PageInfo[0].dwFinishFlag	= 0; //added by xxh for Finish Flag, 2007.7.9
        header.wByteOrder			= 0x4949;   //"II" little-endian
        header.wTiffMark			= 0x2a;		//'*'  TIFF mark
        header.dwFirstIFDOffset		= 8 + RESERVESPACE;  //128byte，后面为分辨率数据
        //tiff head

        if (!WriteFile(pFaxOp->fax_handle, &header, sizeof(HEADER), &dwWrite, NULL))  return 0;

        //XResolution
        dwTemp  = 204;

        if (!WriteFile(pFaxOp->fax_handle, &dwTemp, sizeof(DWORD), &dwWrite, NULL))  return 0;

        dwTemp  = 1;

        if (!WriteFile(pFaxOp->fax_handle, &dwTemp, sizeof(DWORD), &dwWrite, NULL))  return 0;

        //YResolution
        dwTemp  = 98; //normal offset 16

        if (!WriteFile(pFaxOp->fax_handle, &dwTemp, sizeof(DWORD), &dwWrite, NULL))  return 0;

        dwTemp  = 1;

        if (!WriteFile(pFaxOp->fax_handle, &dwTemp, sizeof(DWORD), &dwWrite, NULL))  return 0;

        //YResolution
        dwTemp  = 196; //fine offset 24

        if (!WriteFile(pFaxOp->fax_handle, &dwTemp, sizeof(DWORD), &dwWrite, NULL))  return 0;

        dwTemp   = 1;

        if (!WriteFile(pFaxOp->fax_handle, &dwTemp, sizeof(DWORD), &dwWrite, NULL))  return 0;

        //preserve 120 byte
        char tmp[RESERVESPACE - 24];

        memset(tmp, 0xff, sizeof(tmp));
		memcpy(tmp+2,"Synway Info In Hangzhou   ", 24);

        if (!WriteFile(pFaxOp->fax_handle, tmp, sizeof(tmp), &dwWrite, NULL))   return 0;
    }

    return 1;
}

int InitFaxFileTag(PFAX_OP pFaxOp)
{
    DWORD  dwAddr, dwWrite;;
    WORD  wPageNum;
    HANDLE  hFile = pFaxOp->fax_handle;
    PPAGEINFO pPageInfo = &pFaxOp->PageInfo[pFaxOp->byPageNum];

    dwAddr = SetFilePointer(hFile, 0, NULL, FILE_CURRENT); //取得当前所在的文件索引

    if (pFaxOp->byPageNum) //将上页的Tag连接好
    {
        wPageNum = pFaxOp->byPageNum - 1;
        pFaxOp->PageInfo[wPageNum].dwNextIFDAddr = dwAddr;
        SetFilePointer(hFile, pFaxOp->PageInfo[wPageNum].dwTagAddr + 2 + (MAXTAGNUM * 12), NULL, FILE_BEGIN);
        WriteFile(hFile, &dwAddr, sizeof(DWORD), &dwWrite, NULL);
        SetFilePointer(hFile, dwAddr, NULL, FILE_BEGIN);
    }

    pPageInfo->dwTagAddr  = dwAddr;  //保存本Tag的开始位置

    pPageInfo->dwRowNum   = 0;
    //pPageInfo->dwDataLen  = 0; //masked by xxh for RTN
    pPageInfo->dwStripOffset = pPageInfo->dwTagAddr + 6 + (MAXTAGNUM * 12);
    pPageInfo->dwNextIFDAddr = 0;
    pPageInfo->dwNextLen  = 0;
    pPageInfo->dwNextRow  = 0;
	//support G4, G3 2d
	pPageInfo->wFaxMode		= pFaxOp->rcv_fine;
	pPageInfo->wT4Option	= 0;
	if(pFaxOp->n2Dimensional == MMR_CODE)
		pPageInfo->wCompress	= 4;
	else if(pFaxOp->n2Dimensional == MH_CODE)
	{
		pPageInfo->wT4Option	= 4; //根据标准，MH的tif中T4Option应该为4
		pPageInfo->wCompress	= 3;
	}
	else if(pFaxOp->n2Dimensional == MR_CODE)
	{
		pPageInfo->wCompress	= 3;
		pPageInfo->wT4Option	= 1;
	}
	pPageInfo->wB4Flag = pFaxOp->wB4Flag;
	WriteTifTag(pFaxOp->fax_handle, pPageInfo);    

    return 1;
}

int UpdateFaxFileTag(PFAX_OP pFaxOp)
{
    DWORD  dwAddr;
    HANDLE  hFile = pFaxOp->fax_handle;
    PPAGEINFO pPageInfo = &pFaxOp->PageInfo[pFaxOp->byPageNum];
    pFaxOp->pagelen = 0; //added by xxh for finish flag
    pPageInfo->dwFinishFlag  = 1; //added by xxh for finish flag
    dwAddr = pPageInfo->dwTagAddr;
    dwAddr = SetFilePointer(hFile, dwAddr, NULL, FILE_BEGIN);//文件索引移到Tag的当前位置
    pPageInfo->dwStripOffset = pPageInfo->dwTagAddr + 6 + (MAXTAGNUM * 12);
    pPageInfo->dwNextIFDAddr = 0;
//	pPageInfo->wB4Flag = pFaxOp->wB4Flag;

	WriteTifTag(pFaxOp->fax_handle, pPageInfo);
    return 1;
}

//本函数功能分析接收到的数据，并把数据按帧方式进行备份

int AnalyzeEcmCode(PFAX_OP pFaxOp, PUCHAR puc, int nLen, int * pnStartFrame, int * pucFlag)
{
    int    nSize;
    UCHAR   ucFrameNo;
    PUCHAR   pS;
    short   shVal;
    LONG   f_data_len_w   = 0L;
    unsigned char ucBuf[600];
    unsigned short w = 0;
    short   ret_val_code  = 0x00ff;
    LONG   nBlock = 0;
    int    iCount = 0;
    DWORD   dw = (DWORD)nLen;
    WORD   w_p  = 0;
    //WORD   wFC = 0;
    UCHAR   bFlag = 0;
    static int  nn = 0;
    PFAX_ECM  pFaxEcm  = &pFaxOp->EcmTab;  //Ecm数据结构
    PECM_RSDATA  pRsData  = pFaxEcm->pRSEcm;
    PECM_RCVDATA pEcmRcv  = &pFaxOp->EcmRcv;

	DWORD dwCurPnt=0;
	short sw=0;
	short sc=0;

    pS = puc;
    nSize = 0;
    //=======================================================================================================================
    //static UCHAR uu = 0;
    //HANDLE hHandle;
    //DWORD dwWrite;
    //char szName[50];
    //sprintf(szName, "EcmRcvData%d.tst", uu++);
    //hHandle = CreateFile("EcmRcv.tst", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //WriteFile(hHandle, pS, nLen, &dwWrite, NULL);
    //CloseHandle(hHandle);
   
	//+++start+++ added by netwolf for v.34,2010.11.05
	//V.34获取上来的已经是处理好的数据了，只要按帧分开就行
	if(pFaxOp->ucFaxType == 1)
	{
		int dwI;		//DWORD-->int消除warning
		int nFrameSeq = 0;
		int nFrameLength = 0;
		unsigned char ucFlag = 0;
		unsigned char ucTemp = 0;
		pEcmRcv->nStartFrame = 0;
		pEcmRcv->nActRcvFrame = 0;
		for(dwI = 0; dwI < nLen - 3; dwI++)
		{
			if(puc[dwI] == 0xFF && puc[dwI+1] == 0x03 && puc[dwI+2] == 0x06)	
			{//FCD
				memset(ucBuf,0,600);
				pS = puc + dwI;
                ucFrameNo = puc[dwI+3];
                pFaxOp->EcmRcv.nActRcvFrame = pFaxOp->EcmRcv.nActRcvFrame > ucFrameNo ? pFaxOp->EcmRcv.nActRcvFrame : ucFrameNo;			

				 for(nFrameLength = 0; dwI < nLen - 2; dwI++)
				 {
					 ucTemp = puc[dwI];
					 if(ucFlag == 1)
					 {
						ucFlag = 0;	
						if(ucTemp == 0x10)
							ucBuf[nFrameLength++] = ucTemp;													
						else if(ucTemp == 0x1a)
						{
							ucBuf[nFrameLength++] = 0x10;
							ucBuf[nFrameLength++] = 0x10;
						}
						else if(ucTemp == 0x03)	//0x10 0x03表示一帧数据结束
							break;
						else //如果在文件数据中出现0x10 + 其他值的组合，暂时不判断
						{
							ucBuf[nFrameLength++] = ucTemp;	
						}
					 }
					 else 
					 {
						if(ucTemp == 0x10)
							ucFlag = 1;
						else
							ucBuf[nFrameLength++] = puc[dwI];
					 }
					 if(nFrameLength > 580) 
					 {
						 //=================================
						 //hHandle = CreateFile("EcmRcv.tst", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
						 //WriteFile(hHandle, pS, nFrameLength + 10, &dwWrite, NULL);
						 //CloseHandle(hHandle);
						 //DebugMsg("XXXXXXXXX writefile");
						 //================================
						 nFrameLength = 580;
					 }
				 }
					
				 if(IsCRCRight(ucBuf, nFrameLength))
                 {
                     pEcmRcv->nStartFrame++;  //接收到的有效数据
                     pEcmRcv->pCheckFlag[ucFrameNo] = 0;
                     pEcmRcv->ucCRC[ucFrameNo / 8] &= ~(1 << (ucFrameNo % 8)); //标识位置0
                 }
                 else
                 {
                        bFlag = 1;
                 }

                 //WriteFile(hHandle, ucBuf+4, nFrameLength-6, &dwWrite, NULL);
                 StoreEcmData(&pRsData[ucFrameNo], ucBuf + 4, nFrameLength - 6); //把数据存入

                 nSize += nFrameLength - 6;
			}
			else if(puc[dwI] == 0xFF && puc[dwI+1] == 0x03 && puc[dwI+2] == 0x86)
			{//RCP
			
			}
		}

		//CloseHandle(hHandle);

		*pucFlag = bFlag;
		return nSize;
	}
    //+++ end +++ added by netwolf for v.34,2010.11.05

	//========================================================================================================================
    //memset(pFaxOp->EcmRcv.ucCRC, 0xFF, 32);
    //memset(pFaxOp->EcmRcv.pCheckFlag, 1, 256); //default : fail
    Search_7EFlag(pS, dw,&dwCurPnt,&sw,&sc);
    pEcmRcv->nStartFrame = 0;
    pEcmRcv->nActRcvFrame = 0; //added by xxh for finish Flag

    while (1)
    {
        shVal = Read_Short(pS, dw, 8, 1,&dwCurPnt,&sw,&sc);
        if (shVal == END_OF_NOW) break;
        if (shVal != HDLC_7E)
        {
            ucBuf[w_p++]  = (UCHAR)shVal;
            if (w_p >= 600) w_p = 599;
        }
        else
        {
            if (w_p >= 5)
            {
                if ((ucBuf[0] == 0xff) && (ucBuf[1] == 0x03) && (ucBuf[2] == 0x06))
                {
                    //wFC++;
                    ucFrameNo = ucBuf[3];
                    pFaxOp->EcmRcv.nActRcvFrame = pFaxOp->EcmRcv.nActRcvFrame > ucFrameNo ? pFaxOp->EcmRcv.nActRcvFrame : ucFrameNo;

                    if (IsCRCRight(ucBuf, w_p))
                        //&&(ucFrameNo != 2 || uu++ % 3== 0))
                        //&& (ucFrameNo != 2))//!=2是用来测试
                        //((ucFrameNo != 59
                    {
                        pEcmRcv->nStartFrame++;  //接收到的有效数据
                        pEcmRcv->pCheckFlag[ucFrameNo] = 0;
                        pEcmRcv->ucCRC[ucFrameNo / 8] &= ~(1 << (ucFrameNo % 8)); //标识位置0
                    }
                    else
                    {
                        bFlag = 1;
                        //pEcmRcv->pCheckFlag[ucFrameNo] = 1; //added by xxh for Canada Set Train
                    };

                    //WriteFile(hHandle, ucBuf+4, w_p-6, &dwWrite, NULL);		//调试用的，把调试数据写入到临时文件
                    StoreEcmData(&pRsData[ucFrameNo], ucBuf + 4, w_p - 6); //把数据存入

                    nSize += w_p - 6;
                }
                else if ((ucBuf[0] == 0xff) && (ucBuf[1] == 0x03))
                {
                    //memcpy(pV, ucBuf, w_p);
                    //pV+= w_p;
                    //mm = 1;
                }
            }

            w_p = 0;

            memset(ucBuf, 0x00, 256);
        }
    }

    //nn++;

    //CloseHandle(hHandle);
    //HANDLE hHandle;// = CreateFile("BBAA.bin", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //DWORD dwWrite;
    //char szName[50];
    //sprintf(szName, "LastFrame%d.Fra", nn);
    //hHandle = CreateFile(szName, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //if(hHandle != INVALID_HANDLE_VALUE){
    // WriteFile(hHandle, pucData, pV - pucData, &dwWrite, NULL);
    // CloseHandle(hHandle);
    //}
    *pucFlag = bFlag;
    return nSize;
}

//+++end+++  added by xxh for support ECM, 2006.12.29

//本函数用于清除传真数据中冗余的DLE
int AnalyzePageData(BYTE *lpDataBuf,
                    DWORD dwDataSize,
                    PPAGEINFO lpPageInfo)
{
    DWORD dwProceededLen;
    dwProceededLen = single(lpDataBuf, dwDataSize);
    //dwRowNum = f_get_lines(lpDataBuf, dwProceededLen);

    lpPageInfo->dwDataLen = dwProceededLen;
    //lpPageInfo->dwRowNum = dwRowNum;
    return 1;
}
//+++start+++ added by netwolf for v.34,2010.11.05
//过滤V.34时从DSP获取上来的文件数据的多余DLE 和 DLE ETX
int AnalyzeV34PageData(BYTE *pBuf,DWORD dwSize,
						PPAGEINFO lpPageInfo)
{
    unsigned char uctmp;
    unsigned long i, bflag, dwLen;
    bflag = 0;
    dwLen = 0;

    for (i = 0; i < dwSize; i++)
    {
        uctmp = *(pBuf + i);

        if (uctmp == DLE)
        {
            if (bflag)
            {
                bflag = 0;
                continue;
            }
            else
            {
                bflag = 1;
            }
        }
		else if(uctmp == 0x1a && bflag)
		{
			DebugMsg("XXXX 0x10 0x1a get");
			bflag = 0;	
		}
        else
            bflag = 0;

        *(pBuf + dwLen++) = uctmp;
    }
	lpPageInfo->dwDataLen = dwLen;

    return 1;
}
//+++ end +++ added by netwolf for v.34,2010.11.05
//功能：获取MH编码的行数
int Analyze1DPageData(BYTE *lpDataBuf, PPAGEINFO lpPageInfo)
{
    //DWORD dwProceededLen;
    DWORD dwRowNum;
	DWORD dwCurPnt=0;
	short w=0;
	short c=0;
	DWORD dwDataSize = lpPageInfo->dwDataLen;
    //dwProceededLen = single(lpDataBuf, dwDataSize);
    dwRowNum = f_get_lines(lpDataBuf, dwDataSize,&dwCurPnt,&w,&c);

    //lpPageInfo->dwDataLen = dwProceededLen;
    lpPageInfo->dwRowNum = dwRowNum;
    return 1;
}


//获取MR编码的行数
int Analyze2DPageData(BYTE *lpDataBuf, PPAGEINFO lpPageInfo)
{
    //DWORD dwProceededLen;
    DWORD dwRowNum;
	DWORD dwCurPnt=0;
	short w=0;
	short c=0;
	DWORD dwDataSize = lpPageInfo->dwDataLen;
    //dwProceededLen = single(lpDataBuf, dwDataSize);
    dwRowNum = _f_get_lines(lpDataBuf, dwDataSize,&dwCurPnt,&w,&c);

    //lpPageInfo->dwDataLen = dwProceededLen;
    lpPageInfo->dwRowNum = dwRowNum;
    return 1;
}
//获取MMR编码的行数,MMR编码没有Eol，只能采用破译编码的方式
int AnalyzeG4PageData(BYTE *lpDataBuf, PPAGEINFO lpPageInfo)
{	//G4编码要求苛刻，不允许一个bit出错，否则会导致后面的数据全错，无法纠错
	lpPageInfo->dwRowNum = G4CountRowNum(lpDataBuf, lpPageInfo);
	DebugMsg("row Num %d", lpPageInfo->dwRowNum);
    return 1;
}

/*#define NewSubfileType	0xfe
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
#define PAGENUMBER		0X129*/
int WriteTifTag(HANDLE hFile, PPAGEINFO pInfo)
{
    IFDENTRY	ifdEntry;
    WORD		wDirEntryNum; //Number of Directory Entrie
    DWORD		dwWrite;

    wDirEntryNum = MAXTAGNUM;
    if (!WriteFile(hFile, &wDirEntryNum, 2, &dwWrite, NULL)) return 0;
    
	//1
    ifdEntry.wTag			= ImageWidth;	//0x100
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= pInfo->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width; // 1728; //0x6c0
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //2
    ifdEntry.wTag			= ImageLength;	//0x101
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= pInfo->dwRowNum;	//dwRowNum;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //3
    ifdEntry.wTag			= BitesPerSample;	//0x102
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 0x1;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //4
    ifdEntry.wTag			= COMPRESSION;		//0x103
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    //(3 T4=0)-->G3 1d;(3 T4=1)-->G3 2d;(2)-->G3无EOL (4 T4 T6=0)-->G4 
	ifdEntry.dwValOrOffset	= pInfo->wCompress;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //5
    ifdEntry.wTag			= Photopretation;	//0x106
    ifdEntry.wType			= 3;  //SHORT
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 0; //WhiteIsZero
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //6
    ifdEntry.wTag			= FILLORDER;		//0x10A
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 2;  // 1- lowCol at high bit 2- lowCol at low bit
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //7
    ifdEntry.wTag			= STRIPOFFSET;		//0x111
    ifdEntry.wType			= 4;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= pInfo->dwStripOffset;//dwStripOffset;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //8
    ifdEntry.wTag			= ORIENTATION;		//0x112
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 1;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //9
    ifdEntry.wTag			= SamplesPerPixel;	//0x115
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 1;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //10
    ifdEntry.wTag			= RowsPerStrip;		//0x116
    ifdEntry.wType			= 4;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= DWORD(-1); //default
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //11
    ifdEntry.wTag			= STRIPBYTECOUNTS; //0x117
    ifdEntry.wType			= 4;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= pInfo->dwDataLen;//dwDataLen;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //12
    ifdEntry.wTag			= XRESOLUTION; //0x11A
    ifdEntry.wType			= 5;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 8;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //13
    ifdEntry.wTag			= YRESOLUTION; //0x11B
    ifdEntry.wType			= 5;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= pInfo->wFaxMode ? 24 : 16;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //14
    ifdEntry.wTag			= PLConfiguration; //0x11C
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 1;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //15
    ifdEntry.wTag			= T4OPTIONS; //0x124
    ifdEntry.wType			= 4;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= pInfo->wT4Option; //0-->G3 1d    1-->G3 2d  
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
	//16
    ifdEntry.wTag			= T6OPTIONS; //0x125
    ifdEntry.wType			= 4;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 0; //Always 0
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;
    //17
    ifdEntry.wTag			= ResolutionUnit; //0x128
    ifdEntry.wType			= 3;
    ifdEntry.dwCount		= 1;
    ifdEntry.dwValOrOffset	= 2;
    if (!WriteFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dwWrite, NULL)) return 0;

    if (!WriteFile(hFile, &pInfo->dwNextIFDAddr, sizeof(DWORD), &dwWrite, NULL)) return 0;
    return 1;
}


DWORD proceedInfo(PPAGEINFO lpPageInfo, WORD byPageNum)
{
    WORD i;
    DWORD dwtmp;

    dwtmp = 8 + RESERVESPACE;
    for (i = 0; i < byPageNum; i++)
    {
        lpPageInfo[i].dwStripOffset = dwtmp;
        dwtmp += lpPageInfo[i].dwDataLen;
    }
    for (i = 0; i < byPageNum; i++)
    {
        lpPageInfo[i].dwNextIFDAddr = dwtmp + (6 + MAXTAGNUM * 12) * (i + 1);
        if (i == byPageNum - 1)
            lpPageInfo[i].dwNextIFDAddr = 0;
    }
    return dwtmp;  //return first IFD offset
}

WORD btol(WORD wData)
{
    WORD wtmp;
    wtmp = wData;
    wtmp <<= 8;
    wtmp |= wData >> 8;
    return wtmp;
}

DWORD btol(DWORD dwData)
{
    DWORD dwret;
    WORD  whigh, wlow;
    wlow = (WORD)dwData;
    whigh = (WORD)(dwData >> 16);
    whigh = btol(whigh);
    wlow  = btol(wlow);

    dwret = (wlow << 16) + whigh;
    return dwret;
}

//----------------------------------------------------------------
//RET:
//  0--failed
//  1--keen item
//  2--not keen item
//----------------------------------------------------------------
void DbgPrint(LPTSTR lpszMessage, ...)
{
    va_list VAList;
    static TCHAR   szMsgBuf[1024];

    // Pass the variable parameters to wvsprintf to be formated.
    va_start(VAList, lpszMessage);
    wvsprintf(szMsgBuf, lpszMessage, VAList);
    va_end(VAList);

    OutputDebugString(szMsgBuf);
    //WriteLog(szMsgBuf);
}

int GetTagName(int nTag, char *p)
{
	switch(nTag)
	{
	case ResolutionUnit:
		sprintf(p, "0x%03x ResolutionUnit ", nTag);break;
	case PLConfiguration:
		sprintf(p, "0x%03x PLConfiguration", nTag);break;
	case ORIENTATION:
		sprintf(p, "0x%03x ORIENTATION    ", nTag);break;
	case COMPRESSION://		0X103
		sprintf(p, "0x%03x COMPRESSION    ", nTag);break;
	case FILLORDER://		0X10A
		sprintf(p, "0x%03x FILLORDER      ", nTag);break;
	case STRIPOFFSET://		0X111
		sprintf(p, "0x%03x STRIPOFFSET    ", nTag);break;
	case STRIPBYTECOUNTS:// 0X117
		sprintf(p, "0x%03x STRIPBYTECOUNTS", nTag);break;
	case XRESOLUTION://		0X11A
		sprintf(p, "0x%03x XRESOLUTION    ", nTag);break;
	case YRESOLUTION://		0X11B
		sprintf(p, "0x%03x YRESOLUTION    ", nTag);break;
	case PAGENUMBER://		0X129
		sprintf(p, "0x%03x PAGENUMBER     ", nTag);break;
	case T4OPTIONS://		0x124
		sprintf(p, "0x%03x T4OPTIONS      ", nTag);break;
	case T6OPTIONS://		0x125
		sprintf(p, "0x%03x T6OPTIONS      ", nTag);break;
	case NewSubfileType://	0xfe
		sprintf(p, "0x%03x NewSubfileType ", nTag);break;
	case ImageWidth://		0x100
		sprintf(p, "0x%03x ImageWidth     ", nTag);break;
	case ImageLength://		0x101
		sprintf(p, "0x%03x ImageLength    ", nTag);break;
	case BitesPerSample://	0x102
		sprintf(p, "0x%03x BitesPerSample ", nTag);break;
	case Photopretation://  0x106
		sprintf(p, "0x%03x Photopretation ", nTag);break;
	case SamplesPerPixel:// 0x115
		sprintf(p, "0x%03x SamplesPerPixel", nTag);break;
	case RowsPerStrip://	0x116
		sprintf(p, "0x%03x RowsPerStrip   ", nTag);break;
	default:
		sprintf(p, "0x%03x Y", nTag);break;
	}
	return 1;
}

int  analyzeDirectoryEntry(HANDLE hFile, PIFDENTRY lpDE, PIMAGTAG pImagTag)
{
//	char buf[1000];
//	char sz[50];
	WORD	ww;
    DWORD i;
    int nRet;
    int nOriginOff;
    DWORD dwtmp;
    UCHAR ucUnitByteNum;
    PVOID pVoid;
#ifdef OS_MSWIN
    unsigned __int64 tmp;
#elif defined(OS_UNIX)
    uint64_t tmp;
#endif
	ww = lpDE->wVal[0];
    if (pImagTag->bEndian == BIG_ENDIAN)
    {
        lpDE->wTag = btol(lpDE->wTag);
        lpDE->wType = btol(lpDE->wType);
        lpDE->dwCount = btol(lpDE->dwCount);
		ww = btol(lpDE->wVal[0]);
    }
	
//	GetTagName(lpDE->wTag, sz);
//	sprintf(buf, "Tag %s Type 0x%02x Count 0x%02x Data 0x%04x--=>%d",
//			sz, lpDE->wType, lpDE->dwCount, ww, ww);
//	DbgPrint(buf);


    switch (lpDE->wTag)
    {
	case ImageWidth:
		//ww = lpDE->wVal[0];
		//if (pImagTag->bEndian == BIG_ENDIAN) ww = btol(lpDE->wVal[0]);
		//支持compress=2 的REL tif文件
		if(lpDE->wType == 4)
		{
			ww = (WORD)(lpDE->dwValOrOffset);
			if (pImagTag->bEndian == BIG_ENDIAN) ww = (WORD)btol(lpDE->dwValOrOffset);
		}
		else
		{
			ww = lpDE->wVal[0];
			if (pImagTag->bEndian == BIG_ENDIAN) ww = btol(lpDE->wVal[0]);
		}
		//

		if(ww != Max_Fax3_Width && ww != Max_Fax3_B4_Width)	return 0;
//		if(pImagTag->wPageWidth == 0xFFFF)		pImagTag->wPageWidth = ww;							
		if(pImagTag->wB4Flag == 0xFFFF)			pImagTag->wB4Flag = (ww == Max_Fax3_Width) ? 0 : 1;	//确保获取第一页，防止被后面的页覆盖		
		nRet = 1;
 		break ;
    case COMPRESSION: //3 //Get Compress Mode
		//DbgPrint("Tag 0x%04x Type 0x%02x Count 0x%02x Data 0x%04x",
		//	lpDE->wTag, lpDE->wType, lpDE->dwCount, lpDE->wVal);
        if (lpDE->wType != 3 || lpDE->dwCount != 1) return 0;

        if (pImagTag->bEndian == BIG_ENDIAN)  pImagTag->wCompress = btol(lpDE->wVal[0]);
        else         pImagTag->wCompress = lpDE->wVal[0];
		//DbgPrint("COMPRESSION %d  wVal %d", pImagTag->wCompress, lpDE->wVal[0]);
        nRet = 1;

        break;

    case FILLORDER:  //2 /1
        if (lpDE->wType != 3 || lpDE->dwCount != 1) return 0;

        if (pImagTag->bEndian == BIG_ENDIAN) pImagTag->wFillOrder = btol(lpDE->wVal[0]);
        else        pImagTag->wFillOrder = lpDE->wVal[0];

        nRet = 1;

        break;

    case STRIPOFFSET: //Get Page Data Addr
        if (lpDE->wType != 3 && lpDE->wType != 4) return 0;

        if (lpDE->wType == 3) ucUnitByteNum = 2;
        else     ucUnitByteNum = 4;

        dwtmp = lpDE->dwCount * ucUnitByteNum;

        pVoid = (PVOID)GlobalAlloc(GMEM_FIXED, dwtmp);
		//+++start+++ added by netwolf for 容错，2010.09.09
		if(pVoid == NULL)
			return 0;
		//+++ end +++ added by netwolf for 容错，2010.09.09
		if(pVoid == NULL) return 0;
		
        if (dwtmp > 4) //offset
        {
            nOriginOff = _TELL(hFile);

            if (pImagTag->bEndian == BIG_ENDIAN) lpDE->dwValOrOffset = btol(lpDE->dwValOrOffset);

            if (0xFFFFFFFF == SetFilePointer(hFile, lpDE->dwValOrOffset, NULL, FILE_BEGIN)) return 0;

            if (!ReadFile(hFile, pVoid, dwtmp, &i, NULL))         return 0;

            if (0xFFFFFFFF == SetFilePointer(hFile, nOriginOff, NULL, FILE_BEGIN))   return 0;
        }
        else //value
            memcpy(pVoid, &lpDE->dwValOrOffset, dwtmp);

        pImagTag->dwStripNum = lpDE->dwCount;

        if (lpDE->wType == 3)
        {
            pImagTag->cStripOfftype = 2;
            pImagTag->pwStripOff = (PWORD)pVoid;
        }

        if (lpDE->wType == 4)
        {
            pImagTag->cStripOfftype = 4;
            pImagTag->pdwStripOff = (PDWORD)pVoid;
        }

        if (pImagTag->bEndian == BIG_ENDIAN)
        {
            for (i = 0; i < pImagTag->dwStripNum; i++)
            {
                if (pImagTag->cStripOfftype == 2)
                    pImagTag->pwStripOff[i] = btol(pImagTag->pwStripOff[i]);

                if (pImagTag->cStripOfftype == 4)
                    pImagTag->pdwStripOff[i] = btol(pImagTag->pdwStripOff[i]);
            }
        }

        nRet = 1;

        break;

    case STRIPBYTECOUNTS: //Get Data Num

        if (lpDE->wType != 3 && lpDE->wType != 4) return 0;

        if (lpDE->wType == 3) ucUnitByteNum = 2;
        else     ucUnitByteNum = 4;

        dwtmp = lpDE->dwCount * ucUnitByteNum;

        pVoid = (PVOID)GlobalAlloc(GMEM_FIXED, dwtmp);
		//+++start+++ added by netwolf for 容错，2010.09.09
		if(pVoid == NULL)
			return 0;
		//+++ end +++ added by netwolf for 容错，2010.09.09
        if (dwtmp > 4) //offset
        {
            nOriginOff = _TELL(hFile);

            if (pImagTag->bEndian == BIG_ENDIAN)
                lpDE->dwValOrOffset = btol(lpDE->dwValOrOffset);

            if (0xFFFFFFFF == SetFilePointer(hFile, lpDE->dwValOrOffset, NULL, FILE_BEGIN)) return 0;

            //_llseek(hFile, lpDE->dwValOrOffset, SEEK_SET);
            if (!ReadFile(hFile, pVoid, dwtmp, &i, NULL)) return 0;

            //_lread(hFile, pVoid, dwtmp);
            if (0xFFFFFFFF == SetFilePointer(hFile, nOriginOff, NULL, FILE_BEGIN)) return 0;

            //_llseek(hFile, nOriginOff, SEEK_SET);
        }
        else //value
            memcpy(pVoid, &lpDE->dwValOrOffset, dwtmp);

        pImagTag->dwStripNum = lpDE->dwCount;

        if (lpDE->wType == 3)
        {
            pImagTag->cStripByteCnttype = 2;
            pImagTag->pwStripByteCnt = (PWORD)pVoid;
        }

        if (lpDE->wType == 4)
        {
            pImagTag->cStripByteCnttype = 4;
            pImagTag->pdwStripByteCnt = (PDWORD)pVoid;
        }

        if (pImagTag->bEndian == BIG_ENDIAN)
        {
            for (i = 0; i < pImagTag->dwStripNum; i++)
            {
                if (pImagTag->cStripByteCnttype == 2)
                    pImagTag->pwStripByteCnt[i] = btol(pImagTag->pwStripByteCnt[i]);

                if (pImagTag->cStripByteCnttype == 4)
                    pImagTag->pdwStripByteCnt[i] = btol(pImagTag->pdwStripByteCnt[i]);
            }
        }

        nRet = 1;

        break;

    case XRESOLUTION:

        if (lpDE->wType != 5 || lpDE->dwCount != 1) return 0;

        nOriginOff = _TELL(hFile);

        if (pImagTag->bEndian == BIG_ENDIAN)
            lpDE->dwValOrOffset = btol(lpDE->dwValOrOffset);

        if (0xFFFFFFFF == SetFilePointer(hFile, lpDE->dwValOrOffset, NULL, FILE_BEGIN)) return 0;

        if (!ReadFile(hFile, &tmp, sizeof(tmp), &i, NULL))        return 0;

        if (0xFFFFFFFF == SetFilePointer(hFile, nOriginOff, NULL, FILE_BEGIN))   return 0;

        if (pImagTag->bEndian == BIG_ENDIAN)
        {
            pImagTag->XResolution.fraction  = btol((DWORD)tmp);
            pImagTag->XResolution.denominator = btol((DWORD)(tmp >> 32));
        }
        else
        {
            pImagTag->XResolution.fraction  = (DWORD)tmp;
            pImagTag->XResolution.denominator = (DWORD)(tmp >> 32);
        }
		//DbgPrint("XRESOLUTION Fraction %d denominator %d", 
		//	pImagTag->XResolution.fraction , pImagTag->XResolution.denominator);
        nRet = 1;

        break;

    case YRESOLUTION:

        if (lpDE->wType != 5 || lpDE->dwCount != 1) return 0;

        nOriginOff = _TELL(hFile);

        if (pImagTag->bEndian == BIG_ENDIAN)
            lpDE->dwValOrOffset = btol(lpDE->dwValOrOffset);

        if (0xFFFFFFFF == SetFilePointer(hFile, lpDE->dwValOrOffset, NULL, FILE_BEGIN)) return 0;

        if (!ReadFile(hFile, &tmp, sizeof(tmp), &i, NULL))        return 0;

        if (0xFFFFFFFF == SetFilePointer(hFile, nOriginOff, NULL, FILE_BEGIN))   return 0;

        if (pImagTag->bEndian == BIG_ENDIAN)
        {
            pImagTag->YResolution.fraction = btol((DWORD)tmp);
            pImagTag->YResolution.denominator = btol((DWORD)(tmp >> 32));
        }
        else
        {
            pImagTag->YResolution.fraction = (DWORD)tmp;
            pImagTag->YResolution.denominator = (DWORD)(tmp >> 32);
        }
		if(pImagTag->bIsFine == 0xFFFF)
		{
			if (pImagTag->YResolution.fraction / pImagTag->YResolution.denominator  >= 190)
					pImagTag->bIsFine = 1;
			else	pImagTag->bIsFine = 0;
		}
        nRet = 1;

        break;

    case PAGENUMBER:
        
        if (pImagTag->bEndian == BIG_ENDIAN)
        {
            pImagTag->wPageNum[0] = btol(lpDE->wVal[0]);
            pImagTag->wPageNum[1] = btol(lpDE->wVal[1]);
        }
        else
        {
            pImagTag->wPageNum[0] = lpDE->wVal[0];
            pImagTag->wPageNum[1] = lpDE->wVal[1];
        }

        nRet = 1;

        break;

	case T4OPTIONS:
		if (pImagTag->bEndian == BIG_ENDIAN)
			pImagTag->wT4Option =  btol(lpDE->wVal[0]);
		else
			pImagTag->wT4Option =  lpDE->wVal[0];
		nRet = 1;
		break;
    default :
        nRet = 2;
        break;
    }

    return nRet;
}

// combine into one buffer , and double 0x10
// RET:  0--failure
//   1--success

//masked by xxh for 支持扫描速度, 2003.8.1
/*int combine(int hFile, PIMAGTAG pImagTag)
  {
  DWORD i,j, dwDLECnt, dwLen;
  DWORD dwByteCnt, dwStripOff;

  PVOID pvImagData;
  PCHAR pcActivePnt;
  PCHAR pcStripBasePnt;
  PCHAR pcStripTailPnt;
  PCHAR pcStripHeadPnt;

  dwDLECnt = 0;
  pImagTag->dwImagSize = 0;

  for( i=0; i<pImagTag->dwStripNum; i++ )
  {
  if( pImagTag->cStripByteCnttype ==2 )
  pImagTag->dwImagSize += pImagTag->pwStripByteCnt[i];

  if( pImagTag->cStripByteCnttype ==4 )
  pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[i];
  }

//reserve space
pvImagData = malloc( pImagTag->dwImagSize *2);
if( pvImagData ==NULL ) return 0;

pcActivePnt = (PCHAR)pvImagData;

for( i=0; i<pImagTag->dwStripNum; i++ )
{
if( pImagTag->cStripByteCnttype ==2 )
dwByteCnt = pImagTag->pwStripByteCnt[i];
if( pImagTag->cStripByteCnttype ==4 )
dwByteCnt = pImagTag->pdwStripByteCnt[i];
pcStripBasePnt = (PCHAR)malloc( dwByteCnt );

if( pImagTag->cStripOfftype ==2 )
dwStripOff = pImagTag->pwStripOff[i];
if( pImagTag->cStripOfftype ==4 )
dwStripOff = pImagTag->pdwStripOff[i];
_llseek( hFile, dwStripOff, SEEK_SET);

_lread(hFile, pcStripBasePnt, dwByteCnt);

if( pImagTag->wFillOrder == 1)
reserve((PUCHAR)pcStripBasePnt, dwByteCnt);

pcStripHeadPnt = pcStripBasePnt;
pcStripTailPnt = pcStripBasePnt;
dwLen = 0;
for( j=0; j<dwByteCnt; j++ )
{
dwLen++;
if( *pcStripHeadPnt++ ==DLE )
{
memcpy( pcActivePnt, pcStripTailPnt, dwLen);

pcStripTailPnt = pcStripHeadPnt;
pcActivePnt += dwLen;
 *pcActivePnt++ = DLE;
 dwDLECnt++;
 dwLen = 0;
 }
 }
//put last segment to memory
memcpy( pcActivePnt, pcStripTailPnt, dwLen);
pcActivePnt += dwLen;

free( pcStripBasePnt );
}

//free analyzeDirectoryEntry allocate memory
free( pImagTag->pdwStripOff );
free( pImagTag->pdwStripByteCnt );

//updata imag size add double DLE and put data into a right size buffer
pImagTag->dwImagSize += dwDLECnt;
pImagTag->pvImagBuf = malloc( pImagTag->dwImagSize );
if( pImagTag->pvImagBuf ==NULL ) return 0;

 memcpy(pImagTag->pvImagBuf, pvImagData, pImagTag->dwImagSize);

 free( pvImagData );
 return 1;
}*/

//+++start+++ added by xxh for Fax Support MH, 2006.4.17
int MHCombine(HANDLE hFile, PIMAGTAG pImagTag)
{
    DWORD n, j, dwDLECnt, dwLen;
    DWORD dwByteCnt, dwStripOff;

    PCHAR pcActivePnt;
    PCHAR pcStripBasePnt;
    PCHAR pcStripTailPnt;
    PCHAR pcStripHeadPnt;

    UCHAR  ucValue  = 0;
    UCHAR  ucBit  = 0;
    int    nInsertCount = 0;
    UCHAR  ucCount  = 0; //计算0的个数
    UCHAR  ucFind  = 0;
    PCHAR  pcDataBuf, pcDataTrack;  //用来保存转换后的数据
    DWORD  dwAddCount = 0;//填充的总字节数
    DWORD  dwAddSpace;

    WORD  nMaxNullNumber;
    pImagTag->nPrintTime = 0;

    switch (pImagTag->nPrintTime)
    {
    case 40:
        nMaxNullNumber = MAX_NULL_NUMBER; //50
        break;
    case 20:
        nMaxNullNumber = 25;
        break;
    case 10:
        nMaxNullNumber = 13;
        break;
    case 5:
        nMaxNullNumber = 7;
        break;
    case 0:
        nMaxNullNumber = 5;
        break;
    default:
        nMaxNullNumber = 25;
        break;
    }

    dwDLECnt    = 0;

    pImagTag->dwImagSize = 0;

    for (n = 0; n < pImagTag->dwStripNum; n++)
    {
        if (pImagTag->cStripByteCnttype == 2)
            pImagTag->dwImagSize += pImagTag->pwStripByteCnt[n];//all len

        if (pImagTag->cStripByteCnttype == 4)
            pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[n];
    }

    pcActivePnt = (PCHAR)GlobalAlloc(GMEM_FIXED, pImagTag->dwImagSize * 2 + 5000);

    if (pcActivePnt == NULL)
    {
        return 0;
    }

    pcStripBasePnt = pcActivePnt;

    for (n = 0; n < pImagTag->dwStripNum; n++)
    {
        if (pImagTag->cStripByteCnttype == 2)
            dwByteCnt = pImagTag->pwStripByteCnt[n];

        if (pImagTag->cStripByteCnttype == 4)
            dwByteCnt = pImagTag->pdwStripByteCnt[n];

        if (pImagTag->cStripOfftype == 2)
            dwStripOff = pImagTag->pwStripOff[n];

        if (pImagTag->cStripOfftype == 4)
            dwStripOff = pImagTag->pdwStripOff[n];

        SetFilePointer(hFile, dwStripOff, NULL, FILE_BEGIN);

        //_llseek( hFile, dwStripOff, SEEK_SET);
        ReadFile(hFile, pcStripBasePnt, dwByteCnt, &j, NULL);

        //_lread(hFile, pcStripBasePnt, dwByteCnt);  //所有数据读到pcStripBasePnt---pvImagData
        dwByteCnt = j;

        if (pImagTag->wFillOrder == 1)  reserve((PUCHAR)pcStripBasePnt, dwByteCnt);

        pcStripBasePnt += dwByteCnt;
    }

    dwAddSpace = pImagTag->dwImagSize + 300000;

    pcDataBuf = (PCHAR)GlobalAlloc(GMEM_FIXED,  dwAddSpace);

    if (pcDataBuf == NULL)
    {
        pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
        //添加失败提示代码
        return 0;
    }

    pcDataTrack  = pcDataBuf;

    MHFixData(pcActivePnt, pImagTag->dwImagSize, pcDataBuf, &dwByteCnt , nMaxNullNumber);

    pcStripBasePnt = pcActivePnt;
    ucCount   = 0;
    ucFind   = 0;
    dwAddCount  = 0;  //补充0的个数
    nInsertCount = 0;

    if (dwByteCnt > pImagTag->dwImagSize * 2)
    {
        pImagTag->dwImagSize = dwByteCnt;
        pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
        pcActivePnt = (PCHAR)GlobalAlloc(GMEM_FIXED, 2 * pImagTag->dwImagSize + 1000);

        if (pcActivePnt == NULL)
        {
            return 0;
        }
    }

    pImagTag->dwImagSize = dwByteCnt;

    pcStripBasePnt = pcDataBuf;
    pcStripHeadPnt = pcStripBasePnt;
    pcStripTailPnt = pcStripBasePnt;
    pcDataTrack    = pcActivePnt;
    dwLen     = 0;

    for (j = 0; j < dwByteCnt; j++)
    {
        dwLen++;

        if (*pcStripHeadPnt++ == DLE)
        {
            memcpy(pcActivePnt, pcStripTailPnt, dwLen);
            pcStripTailPnt = pcStripHeadPnt;
            pcActivePnt  += dwLen;
            *pcActivePnt++ = DLE;
            dwDLECnt++;
            dwLen = 0;
        }
    }

    //put last segment to memory
    memcpy(pcActivePnt, pcStripTailPnt, dwLen);

    pcActivePnt += dwLen;

    pcActivePnt = pcDataTrack;

    pcDataBuf = (PCHAR)GlobalFree((HGLOBAL)pcDataBuf);

    if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

    if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

    pImagTag->dwImagSize += dwDLECnt;

    pImagTag->pvImagBuf = (PVOID)GlobalAlloc(GMEM_FIXED,  pImagTag->dwImagSize + 400);

    if (pImagTag->pvImagBuf == NULL)
    {
		pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);	//added by netwolf 可能会造成内存泄露,2010.09.09
        return 0;
    }

    memcpy(pImagTag->pvImagBuf, pcActivePnt, pImagTag->dwImagSize);

    pcDataBuf = (char *)pImagTag->pvImagBuf + pImagTag->dwImagSize;
    memset(pcDataBuf, 0, 400);
    pImagTag->dwImagSize += 400;
    pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
    return 1;
}

//+++end+++  added by xxh for Fax Support MH, 2006.4.17


//+++start+++ added by xxh for support ECM, 2006.11.23
BOOL IsCRCRight(PUCHAR m_cBuf, short m_nByteCount)
{
    char ch;
    short j = 0;
    unsigned short bitleft = 0;
    unsigned short k = 0;
    unsigned short i = 0;
    unsigned short m_crc = 0xFFFF;

    for (j = 0; j < m_nByteCount; j++)
    {
        ch = m_cBuf[j];

        for (bitleft = 0; bitleft < 8; bitleft++)
        {
            k = (ch & 0x01) ? 1 : 0;
            ch = ch >> 1;

            if (m_crc & 0x8000) i = 1 ^ k;
            else               i = 0 ^ k;

            m_crc <<= 1;

            if (i)
            {         //  x16+x12+x5+1
                m_crc ^= 0x1020;
                m_crc |= 0x01;
            }
        }
    }

    if (m_crc == 0x1d0f)   //CRC_OK 4eca //0x0b9e
    {
        return TRUE;
    }

    return FALSE;
}

//pt ：目标指针   dwtotalLen : pt的长度  ucMove:数据移动的比特数
//ps : 源指针    dwSize : ps的长度       pucbit:ps结尾数据的有效bit，返回下次操作需要进行bit移动的数据，
int EcmMoveBit(PUCHAR pt, DWORD dwTotalLen, UCHAR ucMove,
               PUCHAR ps, DWORD dwSize, PUCHAR pucBit)
{
    PUCHAR p   = ps;
    PUCHAR puc = pt;
    UCHAR uc, u;

    if (ucMove == 0)
    {
        memcpy(puc, p, dwSize);
        return dwSize;
    }
    else
    {
        pt = pt - 1 ;
    }

    for (DWORD i = 0; i < dwSize - 1; i++, p++)
    {
        u = *p << ucMove;
        uc = *p >> (8 - ucMove);
        *pt |= u;
        pt++;
        *pt = uc;
    }

    if (*pucBit > (8 - ucMove))
    {
        u = *p << ucMove;
        uc = *p >> (8 - ucMove);
        *pt |= u;
        pt++;
        *pt = uc;
        pt++;
        *pucBit = *pucBit - (8 - ucMove);
    }
    else if (*pucBit == (8 - ucMove))
    {
        *pt |= (*p << ucMove);
        *pt++;
        *pucBit = 0;
    }
    else
    {
        *pt |= (*p << ucMove);
        pt++;
        *pucBit = ucMove + *pucBit;
    }

    dwSize = pt - puc;

    return dwSize;
}

int EcmBitHandle(PUCHAR ps, DWORD dwSLen, PUCHAR pt, DWORD * pdwTLen, UCHAR * pucBit)
{
    DWORD dw;
    int  i;
    short n_1_Count;
    short n_Bit_Count;
    UCHAR ucRet;
    UCHAR nSData, nTData;
    PUCHAR  puc = pt;

    n_Bit_Count = 0;
    n_1_Count = 0;
    nTData  = 0;

    for (dw = 0; dw < dwSLen; dw++)
    {
        nSData = *(ps + dw);

        for (i = 0; i < 8; i++)
        {
            n_Bit_Count++;
            nTData >>= 1;

            if ((nSData & 1) == 1)
            {
                n_1_Count++;
                nTData |= 0x80;

                if (n_Bit_Count == 8)
                {
                    n_Bit_Count = 0;
                    *puc = nTData;
                    puc++;
                    nTData = 0;
                }

                if (n_1_Count == 5)
                {
                    nTData >>= 1;
                    n_1_Count = 0;
                    n_Bit_Count++;
                }
            }
            else
            {
                n_1_Count = 0;
            }

            if (n_Bit_Count == 8)
            {
                n_Bit_Count = 0;
                //ucData = (UCHAR)(nTData >> 8);
                *puc = nTData;
                puc++;
                nTData = 0;
            }

            nSData >>= 1;
        }
    }

    if (n_Bit_Count > 0)
    {
        *pucBit = (UCHAR) n_Bit_Count; //计算当前的所剩下bit数
        ucRet = nTData >> (8 - n_Bit_Count);
        *puc++ = ucRet; //把剩余数据也保存进去
    }
    else
    {
        *pucBit = 8;
        ucRet = 0;
    }

    *pdwTLen = puc - pt;

    return ucRet; //返回最后一个byte
}


/*short crc16_compute(unsigned char buf[],short bufcount)
{
 unsigned short crctm,j,bitleft,k,i;
 unsigned char ch;

 j=0;
 crctm=0x0000;
 while(j<bufcount){
  ch=buf[j];  j++;  bitleft=8;
  do{
   if (ch&1) k=1;
   else  k=0;
   ch = ch>>1;
   bitleft -= 1;
   if(crctm&0x8000) i=1^k;
   else             i=0^k;
   crctm<<=1;
   if(i){         //  x16+x12+x5+1
    crctm^=0x1020;
    crctm|=0x01;
   }
  }
 }
 if(crctm==0x0b9e) return 1;
 else     return 0;
}*/

int ReleaseRSEcm(PFAX_ECM p, int nFrame)
{
    PECM_RSDATA pEcmRSData = p->pRSEcm;

    if (pEcmRSData->pReSend != NULL)
    {
        pEcmRSData->pReSend  = (PUCHAR)GlobalFree((HGLOBAL)pEcmRSData->pReSend);
        pEcmRSData->nDataLen = 0;
    }

    for (int i = 0; i < nFrame; i++, pEcmRSData++)
    {
        if (pEcmRSData->pReSend != NULL)
        {
            pEcmRSData->pReSend   = NULL;
            pEcmRSData->nDataLen  = 0;
        }
    }

    return 1;
}

int AllocMemForRSEcm(PFAX_ECM pFaxEcm, DWORD dwLen, DWORD dwFrameSize)
{
    PECM_RSDATA pEcmRSData;
    PUCHAR puc;
    DWORD dw;

    //pFaxEcm->pRSEcm = (PECM_RSDATA)GlobalAlloc(GMEM_FIXED, dwLen * sizeof(ECM_RSDATA));
    //if(pFaxEcm->pRSEcm == NULL) return 0;
    pEcmRSData = pFaxEcm->pRSEcm;

    if (pEcmRSData->pReSend != NULL) return 0; //接收缓寸已经分配

    dw = dwFrameSize + 1; //每帧的长度，+1为保险

    puc = (PUCHAR)GlobalAlloc(GMEM_FIXED, dwLen * dw * sizeof(UCHAR));

    if (puc == NULL) return 0;

    for (DWORD i = 0; i < dwLen; i++)  //为各帧分配空间，多1byte防止冗余
    {
        //pEcmRSData->pReSend = (PUCHAR)GlobalAlloc(GMEM_FIXED, (dwFrameSize + 6 + 1) * sizeof(UCHAR));
        pEcmRSData->pReSend   = puc + i * dw;

        if (pEcmRSData->pReSend == NULL) return 0;

        pEcmRSData->nDataLen  = dwFrameSize; //帧内有效数据长度

        pEcmRSData++;
    }

    return 1;
}

void StoreEcmData(PECM_RSDATA pRS, PUCHAR sz, DWORD dwLen)
{
    if (pRS->pReSend != NULL) //写的小心了点 :(
    {
        dwLen = dwLen >= 256 ? 256 : dwLen;
        memcpy(pRS->pReSend, sz, dwLen);
        pRS->nDataLen  = dwLen;//把HDLC数据保存起来，便于重发
    }
}

int PartialPageHandle(PFAX_OP pFaxOp)
{
    PFAX_ECM pFaxEcm  = &pFaxOp->EcmTab;
    PIMAGTAG pImagTag = &pFaxOp->ImagTag;
	DWORD dwCurTime = GetTickCount();
	//+++start+++ changed by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
	if(pFaxOp->bFlag == FAX)
	{
#endif
		if (++pFaxEcm->nBlockNO >= pFaxEcm->nRSMaxBlock - 1)
		{
			pFaxEcm->ucPartialFlag = For_Page; //清除保存partial的内存
		}
		else
		{
			pFaxEcm->ucPartialFlag = For_Partial;
		}

		if (pFaxEcm->nBlockNO + 1 >= MAXEcmPartialNum
				|| pFaxEcm->ppSendBuf[pFaxEcm->nBlockNO + 1] == NULL
				|| pFaxEcm->ppSendBuf[pFaxEcm->nBlockNO] == NULL)
			return 0;

		pImagTag->dwImagSize = pFaxEcm->ppSendBuf[pFaxEcm->nBlockNO + 1] - pFaxEcm->ppSendBuf[pFaxEcm->nBlockNO];
		EcmMoveSendData(pFaxOp);
#ifdef CODEC_WITH_BLOCKS
	}
	else
	{
		ConvertFactory2(pFaxOp);
	}
	DebugMsg("PartialPageHandle cost time = %d",GetTickCount() - dwCurTime);
#endif
	//+++ end +++ changed by netwolf for 统一内存大小,2010.12.02

    return 1;
}

int EcmMoveRsPack(PFAX_OP pFaxOp)  //把ECM重发数据包存放入发送缓存
{
    int   nPack, i,j;
    DWORD  dwLen;
    PUCHAR  pcPack, puc, pucActive, pucTmp;
    UCHAR  ucBit, ucLastBit, ucRet;
    UCHAR  szFrame[262], *psz;  //数据采用256byte，数据帧258
    UCHAR  szHDLC[400];   //szFrame数据经过HDLC帧处理，存放到szHDLC
    PFAX_ECM pEcm = &pFaxOp->EcmTab;

    BOOL  bFlag;
    WORD  wFCS;
    DWORD  dwLeftSize, dwDataLen;
    UCHAR  ucFirst = 1;

    pEcm->nRSBufLen = (pEcm->nEcmPackSize + 6 + 80) *  pFaxOp->EcmTab.nErrFrame + 1200;
    pEcm->pucRSBuf = (PUCHAR)GlobalAlloc(GMEM_FIXED, pEcm->nRSBufLen);

    if (pEcm->pucRSBuf == NULL) return 0;

    pucActive = (PUCHAR)GlobalAlloc(GMEM_FIXED, pEcm->nRSBufLen);

    if (pucActive == NULL) return 0;

    pucTmp = pucActive;

    pcPack = pEcm->pucRSBuf;

    puc  = pcPack;

    nPack = pEcm->nRSBufLen;

    ucLastBit = 0;

    ucBit  = 0;

	//+++start+++ added by netwolf for v.34,2010.11.05
	if(pFaxOp->ucFaxType == 1)
	{
		unsigned char ucTempFrame[534];
		for (i = 0; i < pEcm->nRSMaxFrame; i++)
		{
			if (pEcm->ucErrFrameNO[i])
			{
				szFrame[0] = 0xFF;
				szFrame[1] = 0x03;
				szFrame[2] = 0x06;   //FCF (FCD)
				szFrame[3] = i;
				psz  = szFrame + 4;    //szFrame[3] for frame NO

				memcpy(psz, pEcm->pRSEcm[i].pReSend, pEcm->pRSEcm[i].nDataLen); //get a frame data to szFrame for HDLC Handling
				dwLen = pEcm->pRSEcm[i].nDataLen;
				psz = szFrame;
				for(dwDataLen = 0, j = 0; j < pEcm->pRSEcm[i].nDataLen + 4; j++)
				{
					ucTempFrame[dwDataLen++] = szFrame[j];
					if(szFrame[j] == 0x10)
						ucTempFrame[dwDataLen++] = szFrame[j];
				}
				ucTempFrame[dwDataLen++] = 0x10;
				ucTempFrame[dwDataLen++] = 0x03;
				memcpy(pcPack,ucTempFrame,dwDataLen);
				pcPack   += dwDataLen;
			}

			if (ucFirst && pEcm->ucErrFrameNO[i])
			{
				i--;
				ucFirst = 0;
			}
		}   //by xxh for 注意内存释放	

		szFrame[0] = 0xFF;
		szFrame[1] = 0x03;
		szFrame[2] = 0x86;
		szFrame[3] = 0x10;
		szFrame[4] = 0x03;
		for (i = 0 ; i < 3; i++)
		{
			memcpy(pcPack,szFrame,5);
			pcPack += 5;
		}
		pucActive = (PUCHAR)GlobalFree((HGLOBAL)pucActive);

		pEcm->nRSBufLen = pcPack - pEcm->pucRSBuf;
		pEcm->nFrameNO = pEcm->nErrFrame ;

		return 1;
	}
	//+++ end +++ added by netwolf for v.34,2010.11.05

    memset(pcPack, 0x7e, 300); //10 bytes Flag 0x7===10 bytes? whatever

    pcPack  += 300;

    ///////////////////////////////////////////////////////////////////////////////
// HANDLE hHandle;
// DWORD dwWrite;
// char sz[100];
    static int n = 0;

    ///////////////////////////////////////////////////////////////////////////
    //for(i = 0; i < pEcm->nFrameNO; i++)
    for (i = 0; i < pEcm->nRSMaxFrame; i++)
    {
        if (pEcm->ucErrFrameNO[i])
        {
            szFrame[0] = 0xFF;   //address field
            szFrame[1] = 0xC0;//C8;  //Control field
            szFrame[2] = 0x60;   //FCF (FCD)
            szFrame[3] = i;
            psz  = szFrame + 4;    //szFrame[3] for frame NO
            reserve(szFrame, 3);    //for sending order
            /////////////////////////////////////////////////////////////////////////////////////////
            //sprintf(sz, "ResendFrame%d_%d.TST", i, n);
            //hHandle = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
            //WriteFile(hHandle, pEcm->pRSEcm[i].pReSend, pEcm->pRSEcm[i].nDataLen, &dwWrite, NULL);
            //CloseHandle(hHandle);
            /////////////////////////////////////////////////////////////////////////////////////////
            memcpy(psz, pEcm->pRSEcm[i].pReSend, pEcm->pRSEcm[i].nDataLen); //get a frame data to szFrame for HDLC Handling
            dwLen = pEcm->pRSEcm[i].nDataLen;
            psz = szFrame;
            wFCS = GetCrc16(psz, dwLen + 4); //Get CRC WORD
            psz = szFrame + dwLen + 4;
            memcpy(psz, &wFCS, 2);
            bFlag = IsCRCRight(szFrame, (short)(dwLen + 6));   //CRC checkout for test

            ucRet = EcmBitHandle(szFrame, dwLen + 6, szHDLC, &dwDataLen, &ucBit); //ucBit表示最后一个字节的有效比特数
            dwLeftSize = nPack - (pcPack - puc);//calculate buf size left
            //把szHDLC数据按bit流存放如pcPack，便于一次性发送，ucLastBit保存pcPack最后byte的有效bit信息
            dwDataLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, dwDataLen, &ucBit);
            pcPack   += dwDataLen;
            //ucLastBitData = ucRet;
            ucLastBit   = ucBit;
            //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
            memset(szHDLC, 0x7E, 30); //move Flag 0x7E for next frame
            ucBit = 8;
            dwLeftSize = nPack - (pcPack - puc);
            dwDataLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 30, &ucBit);
            //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
            pcPack += dwDataLen;
            ucLastBit = ucBit;
        }

        if (ucFirst && pEcm->ucErrFrameNO[i])
        {
            i--;
            ucFirst = 0;
        }
    }   //by xxh for 注意内存释放

    for (i = 0 ; i < 3; i++)
    {
        szFrame[0] = 0xFF;    //address field
        szFrame[1] = 0xC0;//C8;   //Control field
        szFrame[2] = 0x61;//06;   //FCF
        psz = szFrame;
        reserve(psz, 3);
        wFCS = GetCrc16(psz, 3);
        psz  = szFrame + 3;
        memcpy(psz, &wFCS, 2);
        ucRet = EcmBitHandle(szFrame, 5, szHDLC, &dwDataLen, &ucBit);
        dwLeftSize = nPack - (pcPack - puc);
        dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, dwDataLen, &ucBit);
        pcPack += dwLen;
        ucLastBit = ucBit;

        memset(szHDLC, 0x7E, 5);
        ucBit = 8;
        dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 5, &ucBit);
        pcPack += dwLen;
        ucLastBit = ucBit;
    }

    memset(szHDLC, 0x7E, 50);

    ucBit = 8;
    dwLeftSize = nPack - (pcPack - puc);
    dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 50, &ucBit);
    pcPack += dwLen;

    pEcm->nRSBufLen =  pcPack - puc;
    pcPack = puc;
    dwLen = 0;

    for (i = 0; i < pEcm->nRSBufLen; i++)
    {
        dwLen++;

        if (*pcPack++ == DLE)
        {
            memcpy(pucActive, puc, dwLen);
            puc = pcPack;
            pucActive  += dwLen;
            *pucActive++ = DLE;
            dwLen   = 0;
        }
    }

    memcpy(pucActive, puc, dwLen);

    pucActive += dwLen;
    puc = (PUCHAR)GlobalFree((HGLOBAL)pEcm->pucRSBuf);
    pEcm->pucRSBuf = pucTmp;
    pEcm->nRSBufLen = pucActive - pucTmp;
    pEcm->nFrameNO = pEcm->nErrFrame ;
    ////////////////////////////////////////////////////////////////////////////////////////////////
    //HANDLE hHandle;
    //DWORD dwWrite;
    //char sz[100];
    //static int n = 0;
    //sprintf(sz, "EcmMoveRSPac%d.TST", n++);
    //hHandle = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //WriteFile(hHandle, puc, pEcm->nRSBufLen, &dwWrite, NULL);
    // CloseHandle(hHandle);
    ///////////////////////////////////////////////////////////////////////////////////////////
    return 1;
}

int ClearPartialMem(PFAX_OP pFaxOp)
{
    PFAX_ECM pFaxEcm = &pFaxOp->EcmTab;

	//+++start+++ changed by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
	if(pFaxOp->bFlag == FAX)
	{
#endif
		if (pFaxEcm->ppSendBuf[0] != NULL)
		{
			pFaxEcm->ppSendBuf[0] = (PUCHAR)GlobalFree((HGLOBAL)pFaxEcm->ppSendBuf[0]);
			pFaxEcm->ppSendBuf[0] = NULL;
		}

		for (int i = 0; i < MAXEcmPartialNum; i++)
			 pFaxOp->EcmTab.ppSendBuf[i] = NULL;
#ifdef CODEC_WITH_BLOCKS
	}
	else
		pFaxEcm->pucTOrgBuf = (PUCHAR)GlobalFree((HGLOBAL)pFaxEcm->pucTOrgBuf);
#endif
	//+++ end +++ changed by netwolf for 统一内存大小,2010.12.02
    return 1;
}

int EcmMoveSendData(PFAX_OP pFaxOp)
{
    DWORD  dwByteCnt, dwFrameSize;
    PIMAGTAG pImagTag; //tiff图形结构
    PFAX_ECM pFaxEcm; //Ecm数据结构
    PECM_RSDATA pEcmRSData; //Ecm重发数据结构
    PVOID  pvImagData;
    UCHAR  szFrame[262], *psz;  //数据采用256byte，数据帧258
    UCHAR  szHDLC[400];   //szFrame数据经过HDLC帧处理，存放到szHDLC
    DWORD  i, j, dwDLECnt, dwLen;
    PCHAR  pcActivePnt, pcStripBasePnt;

    PCHAR pcStripTailPnt;
    PCHAR pcStripHeadPnt;
    PUCHAR pcPack;
    DWORD dwSize;

    int  nFrame; //page No; block No; frame No
    WORD wFCS;
    UCHAR ucBit, ucRet;
    BOOL bFlag;
    UCHAR ucLastBitData, ucLastBit;  //保存上次所处理的bit数
    DWORD dwLeftSize;
    DWORD   dwDataLen;

    pImagTag = &pFaxOp->ImagTag; //get page info
    pFaxEcm  = &pFaxOp->EcmTab;  //get ecm info
    ucLastBitData = 0;
    ucLastBit   = 0;
    dwDLECnt   = 0;
    //dwSize  = pImagTag->dwImagSize + 8000;  //added by xxh for SC-84, 2007.10.23
    dwSize  = pImagTag->dwImagSize + (pImagTag->dwImagSize / 2) + 8000; //added by xxh for SC-84, 2007.10.23
    pvImagData = (PVOID)GlobalAlloc(GMEM_FIXED, dwSize);

    if (pvImagData == NULL)   return 0;

    pcStripBasePnt = (PCHAR)GlobalAlloc(GMEM_FIXED, dwSize);

    if (pcStripBasePnt == NULL)  
	{
		pvImagData = GlobalFree((HGLOBAL)pvImagData);	//added by netwolf for 可能造成内存泄漏，2010.09.09
		return 0;
	}

    dwFrameSize = (DWORD)pFaxEcm->nEcmPackSize;

    //AllocMemForRSEcm(pFaxEcm, 256, pFaxEcm->nEcmPackSize);
    pEcmRSData = pFaxEcm->pRSEcm;

    dwByteCnt  = pImagTag->dwImagSize;  //get origianal data len

    //把经过Ecm打包的是数据放在pcPack---pvImagData上，pcPack前进的
    pcPack   = (PUCHAR)pvImagData; //打包后的数据存放处

	//+++start+++ changed by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
	if(pFaxOp->bFlag == FAX)
#endif
		pcActivePnt  = (PCHAR)pFaxEcm->ppSendBuf[pFaxEcm->nBlockNO];
#ifdef CODEC_WITH_BLOCKS
	else
		pcActivePnt = (PCHAR)pFaxEcm->MrData.pucNxt;
#endif
	//+++ end +++ changed by netwolf for 统一内存大小,2010.12.02

    //pcActivePnt  = pcStripBasePnt;  //原始数据存放处
    //+++++++++++++++//数据打包成数据帧
    dwLen  = dwByteCnt;

	//+++start+++ added by netwolf for v.34,2010.11.05
	if(pFaxOp->ucFaxType == 1)
	{
		unsigned char ucTempFrame[534];
		nFrame = 0;
		while(1)
		{
			//把原始数据打包成ECM帧，存放在szFrame中
			szFrame[0] = 0xFF;
			szFrame[1] = 0x03;
			szFrame[2] = 0x06;
			szFrame[3] = nFrame;
			dwLen = dwByteCnt > dwFrameSize ? dwFrameSize : dwByteCnt;
			psz  = szFrame + 4;    //szFrame[3] for frame NO

			memcpy(psz, pcActivePnt, dwLen); //get a frame data to szFrame for HDLC Handling
			
			pcActivePnt +=  dwLen;

			if (dwLen < dwFrameSize)
			{
				memset(psz + dwLen, 0, dwFrameSize - dwLen);
				dwLen  = dwFrameSize;
			}

			////++++++++++++++++++++++++++++++++++++++++++++++++++++
			StoreEcmData(&pEcmRSData[nFrame], szFrame + 4, dwLen);

			////++++++++++++++++++++++++++++++++++++++++++++++++++++
			memset(ucTempFrame,0,sizeof(szHDLC));

			//added 0x10
			for(dwDataLen = 0, i = 0; i < dwFrameSize + 4; i++)
			{
				ucTempFrame[dwDataLen++] = szFrame[i];
				if(szFrame[i] == 0x10)
					ucTempFrame[dwDataLen++] = szFrame[i];
			}
			ucTempFrame[dwDataLen++] = 0x10;
			ucTempFrame[dwDataLen++] = 0x03;
			/////////////////////////////////////////////////////////////////////////////////////////

			nFrame++;
			
			memcpy(pcPack,ucTempFrame,dwDataLen);			
		
			pcPack += dwDataLen;

			if (dwByteCnt <= dwFrameSize) break;

			dwByteCnt -= dwFrameSize;			
		}
		szFrame[0] = 0xFF;
		szFrame[1] = 0x03;
		szFrame[2] = 0x86;
		szFrame[3] = 0x10;
		szFrame[4] = 0x03;
		for (i = 0 ; i < 3; i++)
		{
			memcpy(pcPack,szFrame,5);
			pcPack += 5;
		}

		dwByteCnt = pcPack - (PUCHAR)pvImagData;

		pcStripBasePnt = (PCHAR)GlobalFree((HGLOBAL)pcStripBasePnt);

		//free analyzeDirectoryEntry allocate memory //需要增加代码可靠释放
		if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

		if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

		pImagTag->pdwStripOff  = NULL;

		pImagTag->pdwStripByteCnt = NULL;

		//updata imag size add double DLE and put data into a right size buffer
		pImagTag->dwImagSize = dwByteCnt;

		pImagTag->pvImagBuf = (PVOID)pvImagData;

		pFaxOp->pagelen = pImagTag->dwImagSize;

		pFaxEcm->nFrameNO = nFrame;

		pFaxEcm->nRSMaxFrame = nFrame; //added by xxh for EcM
		
		return 1;

	}
	//+++ end +++ added by netwolf for v.34,2010.11.05

    memset(pcPack, 0x7e, 200); //10 bytes Flag 0x7===10 bytes? whatever

    pcPack  += 200;

    nFrame = 0;

    ////////////////////////////////////////////////////////////////////////////////////////////
    //===========================================================================================================================
    //HANDLE hHandle;// = CreateFile("BBAA.bin", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //DWORD dwWrite;
    //char szName[50];
    //static int nn = 0;
    //sprintf(szName, "EcmCombin%d.tst", nn++);
    //hHandle = CreateFile(szName, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //if(hHandle != INVALID_HANDLE_VALUE){
    // WriteFile(hHandle, pcActivePnt, dwByteCnt, &dwWrite, NULL);
    // CloseHandle(hHandle);
    //}
    //============================================================================================================================
    ////////////////////////////////////////////////////////////////////////////////////////////

    while (1)
    {
        //把原始数据打包成ECM帧，存放在szFrame中
        szFrame[0] = 0xFF;   //address field
        szFrame[1] = 0xC0;//C8;  //Control field
        szFrame[2] = 0x60;   //FCF (FCD)
        szFrame[3] = nFrame;
        dwLen = dwByteCnt > dwFrameSize ? dwFrameSize : dwByteCnt;
        psz  = szFrame + 4;    //szFrame[3] for frame NO

        memcpy(psz, pcActivePnt, dwLen); //get a frame data to szFrame for HDLC Handling

        pcActivePnt +=  dwLen;

        if (dwLen < dwFrameSize)
        {
            memset(psz + dwLen, 0, dwFrameSize - dwLen);
            dwLen  = dwFrameSize;
        }

        ////++++++++++++++++++++++++++++++++++++++++++++++++++++
        StoreEcmData(&pEcmRSData[nFrame], szFrame + 4, dwLen);

        ////++++++++++++++++++++++++++++++++++++++++++++++++++++
        reserve(szFrame, 3);    //for sending order

        psz = szFrame;

        wFCS = GetCrc16(psz, dwLen + 4); //Get CRC WORD

        psz = szFrame + dwLen + 4;

        memcpy(psz, &wFCS, 2); //add CRC data in szFrame

        bFlag = IsCRCRight(szFrame, (short)(dwLen + 6));   //CRC checkout for test

        /////////////////////////////////////////////////////////////////////////////////////////
        //WriteFile(hHandle, szFrame, dwLen + 6, &dwWrite, NULL);
        //////////////////////////////////////////////////////////////////////////////////////////
        //把一帧数据整理成一帧HDLC bit 格式
        //if(nFrame == 59
        // ||nFrame == 2
        // ||nFrame == 60
        // ||nFrame == 40) {
        // szFrame [7] = 11;
        // szFrame [8] = 11;
        // szFrame [9] = 11;
        //}
        ucRet = EcmBitHandle(szFrame, dwLen + 6, szHDLC, &dwDataLen, &ucBit); //ucBit表示最后一个字节的有效比特数

        nFrame++;

        dwLeftSize = dwSize - (pcPack - (PUCHAR)pvImagData);//calculate buf size left

        //把szHDLC数据按bit流存放如pcPack，便于一次性发送，ucLastBit保存pcPack最后byte的有效bit信息
        dwDataLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, dwDataLen, &ucBit);

        pcPack   += dwDataLen;

        ucLastBitData = ucRet;

        ucLastBit   = ucBit;

        //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
        memset(szHDLC, 0x7E, 5); //move Flag 0x7E for next frame

        ucBit = 8;

        dwLeftSize = dwSize - (pcPack - (PUCHAR)pvImagData);

        dwDataLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 5, &ucBit);

        //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
        pcPack += dwDataLen;

        ucLastBit = ucBit;

        if (dwByteCnt <= dwFrameSize) break;

        dwByteCnt -= dwFrameSize;
    }

    pFaxEcm->nFrameNO = nFrame;

    pFaxEcm->nRSMaxFrame = nFrame; //added by xxh for EcM
    memset(szHDLC, 0x7E, 5);
    ucBit = 8;
    dwLeftSize = dwSize - (pcPack - (PUCHAR)pvImagData);
    dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 5, &ucBit);
    pcPack += dwLen;
    ucLastBit = ucBit;

    for (i = 0 ; i < 3; i++)
    {
        szFrame[0] = 0xFF;    //address field
        szFrame[1] = 0xC0;//C8;   //Control field
        szFrame[2] = 0x61;//06;   //FCF
        psz = szFrame;
        reserve(psz, 3);
        wFCS = GetCrc16(psz, 3);
        psz  = szFrame + 3;
        memcpy(psz, &wFCS, 2);
        ucRet = EcmBitHandle(szFrame, 5, szHDLC, &dwDataLen, &ucBit);
        dwLeftSize = dwSize - (pcPack - (PUCHAR)pvImagData);
        dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, dwDataLen, &ucBit);
        pcPack += dwLen;
        ucLastBit = ucBit;

        memset(szHDLC, 0x7E, 5);
        ucBit = 8;
        dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 5, &ucBit);
        pcPack += dwLen;
        ucLastBit = ucBit;
    }

    memset(szHDLC, 0x7E, 4);

    ucBit = 8;
    dwLeftSize = dwSize - (pcPack - (PUCHAR)pvImagData);
    dwLen = EcmMoveBit(pcPack, dwLeftSize, ucLastBit, szHDLC, 4, &ucBit);
    pcPack += dwLen;

    ucLastBit = ucBit;
    dwByteCnt = pcPack - (PUCHAR)pvImagData;
    pcPack = (PUCHAR)pvImagData;
    pcActivePnt  = pcStripBasePnt;

    pImagTag->dwImagSize = dwByteCnt;
    //+++++++++++++++
    pcActivePnt  = pcStripBasePnt;
    pcStripHeadPnt = (PCHAR)pvImagData;
    pcStripTailPnt  = pcStripHeadPnt;
    dwLen   = 0;
    dwDLECnt  = 0;

    for (j = 0; j < dwByteCnt; j++)
    {
        dwLen++;

        if (*pcStripHeadPnt++ == DLE)
        {
            memcpy(pcActivePnt, pcStripTailPnt, dwLen);
            pcStripTailPnt = pcStripHeadPnt;
            pcActivePnt  += dwLen;
            *pcActivePnt++ = DLE;
            dwDLECnt++;
            dwLen   = 0;
        }
    }

    //put last segment to memory
    memcpy(pcActivePnt, pcStripTailPnt, dwLen);

    pcActivePnt += dwLen;

    pvImagData = GlobalFree((HGLOBAL)pvImagData);

    //free analyzeDirectoryEntry allocate memory //需要增加代码可靠释放
    if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

    if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

    pImagTag->pdwStripOff  = NULL;

    pImagTag->pdwStripByteCnt = NULL;

    //updata imag size add double DLE and put data into a right size buffer
    pImagTag->dwImagSize += dwDLECnt;

    pImagTag->pvImagBuf = (PVOID)pcStripBasePnt;

    pFaxOp->pagelen = pImagTag->dwImagSize;

//	DbgPrint("in Edn Send Data  %d ", pFaxOp->pagelen);

    ///////////////////////////////////////////////////////////////////////////////////////////////////
    //HANDLE hHandle;// = CreateFile("BBAA.bin", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //DWORD dwWrite;
    //hHandle = CreateFile("ECMSendData.tst", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //if(hHandle != INVALID_HANDLE_VALUE){
    // WriteFile(hHandle, pcStripBasePnt, pImagTag->dwImagSize, &dwWrite, NULL);
    // CloseHandle(hHandle);
    //}
    ///////////////////////////////////////////////////////////////////////////////////////////////////
    return 1;
}

int EcmCombine(PFAX_OP pFaxOp)
{
    DWORD  dwByteCnt, dwFrameSize;
    PIMAGTAG pImagTag; //tiff图形结构
    PFAX_ECM pFaxEcm; //Ecm数据结构
    DWORD  i, j, dwDLECnt, dwLen;
    PCHAR  pcActivePnt, pcStripBasePnt;
    PUCHAR pcPack;
    DWORD dwSize;

    UCHAR ucLastBitData, ucLastBit;  //保存上次所处理的bit数

	HANDLE hFile = pFaxOp->fax_handle;
    pImagTag = &pFaxOp->ImagTag; //get page info
    pFaxEcm  = &pFaxOp->EcmTab;  //get ecm info

    ucLastBitData = 0;
    ucLastBit   = 0;
    dwDLECnt   = 0;
    pImagTag->dwImagSize = 0;
    //获取本页数据的总字节数

    for (i = 0; i < pImagTag->dwStripNum; i++)
    {
        if (pImagTag->cStripByteCnttype == 2)  pImagTag->dwImagSize += pImagTag->pwStripByteCnt[i];
        else if (pImagTag->cStripByteCnttype == 4) pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[i];
    }

    //确定2个缓冲，为数据的HDLC处理做准备
    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    dwSize = pImagTag->dwImagSize + 1000;  //2000预防空间过小

    //pvImagData = (PVOID)GlobalAlloc(GMEM_FIXED, dwSize);  //buf 1
    //if(pvImagData == NULL)  return 0; //增加内存分配失败处理

    pcStripBasePnt = (PCHAR)GlobalAlloc(GMEM_FIXED, dwSize); //buf 2

    if (pcStripBasePnt == NULL) return 0;

    pcActivePnt = pcStripBasePnt;

    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    for (i = 0; i < pImagTag->dwStripNum; i++)
    {
        if (pImagTag->cStripByteCnttype == 2)  dwByteCnt = pImagTag->pwStripByteCnt[i];

        if (pImagTag->cStripByteCnttype == 4)  dwByteCnt = pImagTag->pdwStripByteCnt[i];

        if (pImagTag->cStripOfftype == 2)   dwFrameSize = pImagTag->pwStripOff[i];

        if (pImagTag->cStripOfftype == 4)   dwFrameSize = pImagTag->pdwStripOff[i];

        SetFilePointer(hFile, dwFrameSize, NULL, FILE_BEGIN);

        ReadFile(hFile, pcActivePnt, dwByteCnt, &dwLen, NULL); //original data saved in pcStripBasePnt

        dwByteCnt = dwLen;

        if (pImagTag->wFillOrder == 1) reserve((PUCHAR)pcActivePnt, dwByteCnt);

        pcActivePnt += dwByteCnt;
    }  //get original data to pcActivePnt buf

    *pcActivePnt++ = (char)0x00;

    *pcActivePnt++ = (char)0x08;

    *pcActivePnt++ = (char)0x80;

    *pcActivePnt++ = (char)0x00;

    *pcActivePnt++ = (char)0x08;

    *pcActivePnt++ = (char)0x80;

    *pcActivePnt++ = (char)0x00;

    *pcActivePnt++ = (char)0x08;

    *pcActivePnt++ = (char)0x80; //add page end flag

    pImagTag->dwImagSize += 9;


    //把原始数据存放在pcActivePnt---pcStripBasePnt上,其中pcActivePnt是前进的
    if (pFaxEcm->nEcmPackSize == 256)  dwFrameSize = 256; //FrameSize 256 bytes
    else if (pFaxEcm->nEcmPackSize == 64) dwFrameSize = 64; //FrameSize 64 bytes
    else return 0;  //流程出错

    j = dwFrameSize - (pImagTag->dwImagSize % dwFrameSize);   //把未满一帧的数据补满一帧大小

    memset(pcActivePnt, 0, j);

    pcActivePnt += j;

    pImagTag->dwImagSize += j;

    dwLen = pImagTag->dwImagSize / dwFrameSize;      //calculate Frame Size;

    if ((pImagTag->dwImagSize % dwFrameSize) != 0) dwLen++;

    pFaxEcm->nBlockNO   = 0;

    pFaxEcm->nFrameNO = 0;

    pFaxEcm->nRSMaxBlock = dwLen / 256;

    if ((dwLen % 256) != 0) pFaxEcm->nRSMaxBlock++;

    pFaxEcm->nRSMaxFrame = dwLen;

    if (dwLen > 256) pFaxEcm->nFrameNO = 256;
    else   pFaxEcm->nFrameNO = pFaxEcm->nRSMaxFrame;

    pcPack = (PUCHAR)pcStripBasePnt;

    if (pFaxEcm->nRSMaxBlock > 1)
    {
        pFaxEcm->ucPartialFlag = For_Partial;

        for (i = 0; i < (DWORD)pFaxEcm->nRSMaxBlock; i++)
        {
            pFaxEcm->ppSendBuf[i] = pcPack;
            pcPack += dwFrameSize * 256;
        }

        pFaxEcm->ppSendBuf[i] = (PUCHAR)pcActivePnt;
    }
    else
    {
        pFaxEcm->ucPartialFlag = For_Page;
        pFaxEcm->ppSendBuf[0] = (PUCHAR)pcStripBasePnt;
        pFaxEcm->ppSendBuf[1] = (PUCHAR)pcActivePnt;
    }

    pImagTag->dwImagSize = pFaxEcm->ppSendBuf[1] - pFaxEcm->ppSendBuf[0];

    pFaxEcm->nErrFrame  = 0;  //设定错误帧为0

    //if(pFaxEcm->pRSEcm != NULL)
    //ReleaseRSEcm(pFaxEcm, 256);
    //pImagTag->pvImagBuf = (PVOID)pcStripBasePnt;
    return EcmMoveSendData(pFaxOp);	//return //changed by netwolf for 容错,2010.09.09
    //HANDLE hHandle;// = CreateFile("BBAA.bin", GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //DWORD dwWrite;
    //char szName[50];
    //static int nn = 0;
    //sprintf(szName, "EcmAllsendData.tst");
    //hHandle = CreateFile(szName, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //if(hHandle != INVALID_HANDLE_VALUE){
    // WriteFile(hHandle, pFaxEcm->ppSendBuf[0], (PUCHAR)pcActivePnt - pFaxEcm->ppSendBuf[0], &dwWrite, NULL);
    // CloseHandle(hHandle);
    //}
    return 1;
}

//+++end+++ added by xxh for support ECM, 2006.11.23

//+++start+++ added by xxh for 传真成功率问题, 2005.8.23
int combine(PFAX_OP pFaxOp, int nSrcType, int nDstType)
{
    DWORD n, i, j, dwDLECnt, dwLen;
    DWORD dwByteCnt, dwStripOff;

    //PVOID pvImagData;
    PCHAR pcActivePnt;
    PCHAR pcStripBasePnt;
    PCHAR pcStripTailPnt;
    PCHAR pcStripHeadPnt;

    //+++start+++added by xxh for TIFF兼容, 2003.6.19
    UCHAR  ucValue  = 0;
    UCHAR  ucBit  = 0;
    int    nInsertCount = 0;
    UCHAR  ucCount  = 0; //计算0的个数
    UCHAR  ucFind  = 0;
    PCHAR  pcDataBuf, pcDataTrack;  //用来保存转换后的数据
    PCHAR  pcPre;  //前一个eol的指针
    PCHAR  pcNext;  //后一个eol的指针
    DWORD  dwAddCount = 0;//填充的总字节数
    DWORD  dwAddSpace;

    WORD  nMaxNullNumber;

	//+++start+++ added by netwolf for 文件类型自适应，2010.12.09 
	TagMRDATA	mrData;
	HANDLE hFile = pFaxOp->fax_handle;
	PIMAGTAG pImagTag = &pFaxOp->ImagTag;

	if(nDstType != MH_CODE && nDstType != MR_CODE)
		return 0;
	//+++ end +++ added by netwolf for 文件类型自适应，2010.12.09
    switch (pImagTag->nPrintTime)
    {
    case 40:
        nMaxNullNumber = MAX_NULL_NUMBER; //50
        break;
    case 20:
        nMaxNullNumber = 25 + 5;
        break;
    case 10:
        nMaxNullNumber = 13 + 5;
        break;
    case 5:
        nMaxNullNumber = 7 + 4;
        break;
    case 0:
        nMaxNullNumber = 5;  //added by xxh for Super G3 Fax Send, 2006.4.17
        break;
    default:
        nMaxNullNumber = 25 + 5;
        break;
    }

    dwDLECnt    = 0;

    pImagTag->dwImagSize = 0;

    for (n = 0; n < pImagTag->dwStripNum; n++)
    {
        if (pImagTag->cStripByteCnttype == 2)
            pImagTag->dwImagSize += pImagTag->pwStripByteCnt[n];//all len

        if (pImagTag->cStripByteCnttype == 4)
            pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[n];
    }

    pcActivePnt = (PCHAR)GlobalAlloc(GMEM_FIXED, pImagTag->dwImagSize * 2);

    if (pcActivePnt == NULL)
    {
        //加失败报错代码
        return 0;
    }

    pcStripBasePnt = pcActivePnt;

    for (n = 0; n < pImagTag->dwStripNum; n++)
    {
        if (pImagTag->cStripByteCnttype == 2)
            dwByteCnt = pImagTag->pwStripByteCnt[n];

        if (pImagTag->cStripByteCnttype == 4)
            dwByteCnt = pImagTag->pdwStripByteCnt[n];

        if (pImagTag->cStripOfftype == 2)
            dwStripOff = pImagTag->pwStripOff[n];

        if (pImagTag->cStripOfftype == 4)
            dwStripOff = pImagTag->pdwStripOff[n];

        SetFilePointer(hFile, dwStripOff, NULL, FILE_BEGIN);

        //_llseek( hFile, dwStripOff, SEEK_SET);
        ReadFile(hFile, pcStripBasePnt, dwByteCnt, &i, NULL);

        //_lread(hFile, pcStripBasePnt, dwByteCnt);  //所有数据读到pcStripBasePnt---pvImagData
        dwByteCnt = i;

        if (pImagTag->wFillOrder == 1) reserve((PUCHAR)pcStripBasePnt, dwByteCnt);

        pcStripBasePnt += dwByteCnt;
    }

	//+++start+++ added by netwolf for 文件类型自适应，2010.12.09
	nSrcType = GetG3FileType((PUCHAR)pcActivePnt,pImagTag->dwImagSize,nSrcType);
	if(nSrcType != nDstType && nSrcType != UNKNOWN_CODE)
	{
		//需要分配多大的内存还是个大问题
		dwLen = pImagTag->dwImagSize* 4 + 32768;
		mrData.pucBuf	= (PUCHAR)GlobalAlloc(GMEM_FIXED, dwLen);
		if(mrData.pucBuf == NULL)	return 0;	//内存分配失败
		mrData.pucNxt	= mrData.pucBuf;
		mrData.dwSize	= dwLen;
		mrData.dwRow	= 0;
		mrData.ucBit	= 0;
		mrData.pucBuf[0]= 0;	//第一个字节需要清0
		
		ConvertFactory((PUCHAR)pcActivePnt, pImagTag->dwImagSize, &mrData,nSrcType,nDstType,pFaxOp->is_fine, pFaxOp->wB4Flag);

		pcActivePnt	= (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
		pcActivePnt	= (PCHAR)mrData.pucNxt;
		pcStripBasePnt	= (PCHAR)mrData.pucBuf;
		pcStripBasePnt++;

		pImagTag->dwImagSize = pcStripBasePnt - pcActivePnt;
	}
	//+++ end +++ added by netwolf for 文件类型自适应，2010.12.09

    dwAddSpace = pImagTag->dwImagSize + 300000;

    pcDataBuf = (PCHAR)GlobalAlloc(GMEM_FIXED,  dwAddSpace);

    if (pcDataBuf == NULL)
    {
        pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
        //添加失败提示代码
        return 0;
    }

    pcDataTrack  = pcDataBuf;

    pcStripBasePnt = pcActivePnt;
    dwByteCnt  = pImagTag->dwImagSize;
    ucCount   = 0;
    ucFind   = 0;
    dwAddCount  = 0;  //补充0的个数
    nInsertCount = 0;
    pcPre   = pcStripBasePnt;
    pcNext   = pcPre;

    for (i = 0; i < pImagTag->dwImagSize; i++)
    {
        ucValue = (UCHAR) * (pcStripBasePnt + i);
        ucBit = 0x01;

        for (j = 0; j < 8; j++)//读该字节的比特
        {
            if ((ucValue & ucBit) == 0)
                ucCount++;
            else if (ucCount >= 11)
            {
                ucFind++;
                ucCount = 0;
            }
            else ucCount = 0;

            ucBit = ucBit << 1;
        }

        if (ucFind == 1)
        {
            ucFind++;
            pcPre = pcStripBasePnt + i;  //得到一个EOL
        }
        else if (ucFind == 3 || ucFind == 5)
        {
            pcNext = pcStripBasePnt + i; //得到下一个eol

            if (ucFind == 3)    //first insert
            {
                ucFind = 4;

                if (pcNext - pcPre < nMaxNullNumber)
                {
                    nInsertCount = nMaxNullNumber + pcPre - pcNext;
                    dwAddCount  += nInsertCount;
                    memcpy(pcDataTrack, pcStripBasePnt, i);
                    pcDataTrack  += i;
                    memset(pcDataTrack, 0, nInsertCount);
                    pcDataTrack  += nInsertCount;
                }
                else
                {
                    memcpy(pcDataTrack, pcStripBasePnt, i);
                    pcDataTrack += i;
                }
            }
            else if (ucFind == 5)
            {
                ucFind = 4;
                //+++start+++ added by xxh for 杭州康泰克多页传真, 2006.5.22

                if (pcNext - pcPre <= 3 && i + 15 > pImagTag->dwImagSize)
                {
                }

                //+++end+++  added by xxh for 杭州康泰克多页传真, 2006.5.22
                else if (pcNext - pcPre < nMaxNullNumber)
                {
                    nInsertCount = nMaxNullNumber + pcPre - pcNext;
                    nInsertCount = (nInsertCount > 2) ? nInsertCount : nInsertCount + 2;
                    dwAddCount  += nInsertCount;

                    if (dwAddCount >= (dwAddSpace - dwByteCnt)) //空间大小不够
                    {
                        n = pcDataTrack - pcDataBuf;
                        dwAddSpace += 50000;
                        pcStripHeadPnt = (PCHAR)GlobalAlloc(GMEM_FIXED, dwAddSpace);

                        if (pcStripHeadPnt == NULL)
                        {
                            pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
                            pcDataBuf = (PCHAR)GlobalFree((HGLOBAL)pcDataBuf);
                            //给出失败说明
                            return 0;
                        }

                        memcpy(pcStripHeadPnt, pcDataBuf, n);

                        pcDataBuf = (PCHAR)GlobalFree((HGLOBAL)pcDataBuf);
                        pcDataBuf = pcStripHeadPnt;
                        pcDataTrack = pcDataBuf + n;
                    }

                    memcpy(pcDataTrack, pcPre, pcNext - pcPre);

                    pcDataTrack += pcNext - pcPre;
                    memset(pcDataTrack, 0, nInsertCount);
                    pcDataTrack += nInsertCount;
                }
                else
                {
                    if ((WORD)(dwAddCount + pcNext - pcPre) >= (DWORD)(dwAddSpace - dwByteCnt))
                    {
                        n = pcDataTrack - pcDataBuf;
                        dwAddSpace += 50000;
                        pcStripHeadPnt = (PCHAR)GlobalAlloc(GMEM_FIXED, dwAddSpace);

                        if (pcStripHeadPnt == NULL)
                        {
                            pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
                            pcDataBuf = (PCHAR)GlobalFree((HGLOBAL)pcDataBuf);
                            //给出失败说明
                            return 0;
                        }

                        memcpy(pcStripHeadPnt, pcDataBuf, n);

                        pcDataBuf = (PCHAR)GlobalFree((HGLOBAL)pcDataBuf);
                        pcDataBuf = pcStripHeadPnt;
                        pcDataTrack = pcDataBuf + n;
                    }

                    memcpy(pcDataTrack, pcPre, pcNext - pcPre);

                    pcDataTrack += pcNext - pcPre;
                }
            }

            pcPre = pcNext;
        }
    }

    memcpy(pcDataTrack, pcPre, pcStripBasePnt + dwByteCnt - pcPre);

    pcDataTrack += pcStripBasePnt + dwByteCnt - pcPre; //added by now

    if (dwAddCount > 0)
    {
        dwByteCnt = pcDataTrack - pcDataBuf;//added by now
        pImagTag->dwImagSize = dwByteCnt;
        pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
        pcActivePnt = (PCHAR)GlobalAlloc(GMEM_FIXED, 2 * pImagTag->dwImagSize);

        if (pcActivePnt == NULL)
        {
            return 0;
        }
    }

    pcStripBasePnt = pcDataBuf;

    pcStripHeadPnt = pcStripBasePnt;
    pcStripTailPnt = pcStripBasePnt;
    pcDataTrack    = pcActivePnt;
    dwLen     = 0;

    for (j = 0; j < dwByteCnt; j++)
    {
        dwLen++;

        if (*pcStripHeadPnt++ == DLE)
        {
            memcpy(pcActivePnt, pcStripTailPnt, dwLen);
            pcStripTailPnt = pcStripHeadPnt;
            pcActivePnt  += dwLen;
            *pcActivePnt++ = DLE;
            dwDLECnt++;
            dwLen = 0;
        }
    }

    //put last segment to memory
    memcpy(pcActivePnt, pcStripTailPnt, dwLen);

    pcActivePnt += dwLen;

    pcActivePnt = pcDataTrack;

    pcDataBuf = (PCHAR)GlobalFree((HGLOBAL)pcDataBuf);

    pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

    pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

    //updata imag size add double DLE and put data into a right size buffer
    pImagTag->dwImagSize += dwDLECnt; //masked by xxh

    pImagTag->pvImagBuf = (PVOID)GlobalAlloc(GMEM_FIXED,  pImagTag->dwImagSize + 400);

    if (pImagTag->pvImagBuf == NULL)
    {
        return 0;
    }

    memcpy(pImagTag->pvImagBuf, pcActivePnt, pImagTag->dwImagSize);

    //+++start+++ added by xxh for Fax send gain zero, 2005.11.02
    pcDataBuf = (char *)pImagTag->pvImagBuf + pImagTag->dwImagSize;
    memset(pcDataBuf, 0, 400);  //added by xxh for Super G3 Fax Send, 2006.4.17
    pImagTag->dwImagSize += 400;
    //+++end+++  added by xxh for Fax send gain zero, 2005.11.02
    pcActivePnt = (PCHAR)GlobalFree((HGLOBAL)pcActivePnt);
    return 1;
}

//+++end++ added by xxh for 传真成功率问题, 2005.8.23


//功能：传真发送判断下页数据与上页是否相同，如相同，发送MPS，不相同，发送EOM
//Ret: 0---不相同  1---相同
int TifPageMatch(HANDLE h, PFAX_OP pFaxOp)
{
	//不需要过多的保护判断，在发送入口已经有很多保护了。
	WORD wDirEntryNum, ww, i;
	DWORD dw,dwOrig;
    IFDENTRY ifdEntry, *lpDE;;
	PIMAGTAG pImagTag;
	HANDLE hFile; 
#ifdef OS_MSWIN
    unsigned __int64 tmp;
#elif defined(OS_UNIX)
    uint64_t tmp;
#endif

	pImagTag = &(pFaxOp->ImagTag);
	pFaxOp->bNextPageDif = 1;
	//hFile = pFaxOp->fax_handle;
	hFile = h;
	ReadFile(hFile, &wDirEntryNum, sizeof(WORD), &dw, NULL);	//读取Tag Number
	lpDE = &ifdEntry;
	if (pImagTag->bEndian == BIG_ENDIAN)  wDirEntryNum = btol(wDirEntryNum);
	
	for (i = 0; i < wDirEntryNum; i++) //directory entry
	{
		ReadFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dw, NULL);
		ww = lpDE->wVal[0];
		if (pImagTag->bEndian == BIG_ENDIAN)
		{
			lpDE->wTag = btol(lpDE->wTag);
			lpDE->wType = btol(lpDE->wType);
			lpDE->dwCount = btol(lpDE->dwCount);
			ww = btol(lpDE->wVal[0]);
		}
		lpDE = &ifdEntry;
		switch(lpDE->wTag)
		{
		case ImageWidth:	//判断数据页的宽有没有改变
			if(lpDE->wType == 4)
			{
				ww = (WORD)(lpDE->dwValOrOffset);
				if (pImagTag->bEndian == BIG_ENDIAN)
					ww = (WORD)btol(lpDE->dwValOrOffset);
			}
			else
			{
				ww = lpDE->wVal[0];
				if (pImagTag->bEndian == BIG_ENDIAN)
					ww = btol(lpDE->wVal[0]);
			}

			ww = (ww == Max_Fax3_Width) ? 0 : 1;
			if(ww != pFaxOp->wB4Flag)
			{
				pImagTag->wB4Flag = ww;
				pFaxOp->wB4Flag = ww;
				pFaxOp->bNextPageDif = 0;
			}

			break;
		case YRESOLUTION:	//判断精度有没有改变
			if (pImagTag->bEndian == BIG_ENDIAN)
				lpDE->dwValOrOffset = btol(lpDE->dwValOrOffset);
			dwOrig = _TELL(hFile);
			SetFilePointer(hFile, lpDE->dwValOrOffset, NULL, FILE_BEGIN);
			ReadFile(hFile, &tmp, sizeof(tmp), &dw, NULL);
			if (pImagTag->bEndian == BIG_ENDIAN)
			{
				pImagTag->YResolution.fraction = btol((DWORD)tmp);
				pImagTag->YResolution.denominator = btol((DWORD)(tmp >> 32));
			}
			else
			{
				pImagTag->YResolution.fraction = (DWORD)tmp;
				pImagTag->YResolution.denominator = (DWORD)(tmp >> 32);
			}
			if (pImagTag->YResolution.fraction / pImagTag->YResolution.denominator  >= 190)
					pImagTag->bIsFine = 1;
			else	pImagTag->bIsFine = 0;

			SetFilePointer(hFile, dwOrig, NULL, FILE_BEGIN);
			if(pImagTag->bIsFine != pFaxOp->is_fine)
			{
				pFaxOp->bNextPageDif = 0;
				pFaxOp->is_fine = pImagTag->bIsFine;
			}
			break;
		}
	}
	return pFaxOp->bNextPageDif;
}

void InitImagPara(PIMAGTAG pImagTag)
{
    pImagTag->wCompress   = 0xFFFF;
	pImagTag->wT4Option	  = 0xFFFF;
    pImagTag->dwImagSize  = 0;
    pImagTag->pdwStripOff  = NULL;
    pImagTag->pdwStripByteCnt = NULL;
    pImagTag->dwStripNum  = 0;
    pImagTag->YResolution.denominator = 0x0;
    pImagTag->YResolution.fraction  = 0x0;
	pImagTag->wB4Flag	= 0xFFFF;	//缺省 A4
	//pImagTag->wPageNum  = Max_Fax3_Width;
	//pImagTag->wPageWidth = 0xFFFF;
	pImagTag->bIsFine    = 0xFFFF;
}

//RET: 0--pass
//  1--bad tag
//  2--not g3 g4format
//  3--empty file
//  4--file operation fail
int checkTiff(HANDLE hFile, PIMAGTAG pImagTag)
{
    int   nRet;
    WORD  i, wDirEntryNum;
    //DWORD  dwXResul, dwYResul;
    DWORD       dwOldFileOff, dwIfdAddr;
    IFDENTRY ifdEntry;
    DWORD  dw;

    dwOldFileOff = _TELL(hFile);

    if (!ReadFile(hFile, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL))     return 4;

    if (pImagTag->bEndian == BIG_ENDIAN)  pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);

    if (!pImagTag->dwIfdOff)     return 3;

    dwIfdAddr = pImagTag->dwIfdOff;
    InitImagPara(pImagTag); //added by xxh for support ECM
    while (dwIfdAddr) //image file directory
    {
        if (SetFilePointer(hFile, dwIfdAddr, NULL, FILE_BEGIN) == 0xFFFFFFFF) return 4;

        if (!ReadFile(hFile, &wDirEntryNum, sizeof(WORD), &dw, NULL))     return 4;

        if (pImagTag->bEndian == BIG_ENDIAN)  wDirEntryNum = btol(wDirEntryNum);

		if(wDirEntryNum > 100) return 1;	//added by netwolf for SC-5731,2010.12.22

        for (i = 0; i < wDirEntryNum; i++) //directory entry
        {
            // proceed every directory entry
            if (!ReadFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dw, NULL))    return 4;
			//+++start+++ added by netwolf for SC-5731,2010.12.22
			if( i == 0)
			{
				nRet = 1; //需要初始化，虽然不初始化会出现随机值，但是毕竟存在出现0的概率。
				if (pImagTag->bEndian == BIG_ENDIAN)
				{
					if(btol(ifdEntry.wTag) > 0x300) 
						nRet = 0;
				}			
				else if(ifdEntry.wTag > 0x300)
					nRet = 0;


				if (nRet == 0)
				{
					if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

					if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

					return 1;
				}
			}			
			//+++ end +++ added by netwolf for SC-5731,2010.12.22


 			nRet = analyzeDirectoryEntry(hFile, &ifdEntry, pImagTag);

            if (nRet == 0)
            {
                if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

                if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

                return 1;
            }
        }

        //to here ImagTag have all tag in one image file:
        if (pImagTag->wCompress != 3 
			&& pImagTag->wCompress != 2
			&& pImagTag->wCompress != 4) //added by xxh for Fax Support MH, 2006.4.17
        {
            if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

            if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

            return 2;
        }

        if (pImagTag->pdwStripByteCnt == NULL
                || pImagTag->pdwStripOff == NULL
                || pImagTag->dwStripNum == 0
                || pImagTag->XResolution.denominator == 0
                || pImagTag->YResolution.denominator == 0)
        {
            if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

            if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

            return 2;
        }

       // dwXResul = pImagTag->XResolution.fraction\

       //            / pImagTag->XResolution.denominator;
       // dwYResul = pImagTag->YResolution.fraction\
       //            / pImagTag->YResolution.denominator;

		//这些判断代码放到了analyzeDirectoryEntry里判断了，结构好看点
        //if (dwXResul == dwYResul) pImagTag->bIsFine = 1;
        //else      pImagTag->bIsFine = 0;

        //if (pImagTag->YResolution.fraction / pImagTag->YResolution.denominator  >= 190) //根据tif数据的Y坐标来决定精细模式
        //    pImagTag->bIsFine = 1;

        if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

        if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);

        if (!ReadFile(hFile, &dwIfdAddr, sizeof(DWORD), &dw, NULL))  return 4;

        if (pImagTag->bEndian == BIG_ENDIAN) dwIfdAddr = btol(dwIfdAddr);
    }

    if (0xFFFFFFFF == SetFilePointer(hFile, dwOldFileOff, NULL, FILE_BEGIN)) return 4;

    pImagTag->dwnextReadAddr = dwOldFileOff;

    pImagTag->dwProIdfOff = dwOldFileOff; //保留第一页的偏移

    return 0;
}

//+++Start+++	added by xxh for 支持Fax G4
//返回0 和 1
inline UCHAR next_bit(PUCHAR puc, PDATASTRUCT pDt)	//从puc上取出一个Bit
{
	UCHAR value;
	static UCHAR decode_mask[8] = {0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40, 0x80};
	
	if (!pDt->ucBitPos)
	{
		if(pDt->dwDataPos >= pDt->dwDataLen)	return 1;
		pDt->ucData = *(puc + pDt->dwDataPos);
		pDt->dwDataPos++;
		
	}
	if (pDt->ucData & decode_mask [pDt->ucBitPos]) value = 1;
	else value = 0;
	pDt->ucBitPos++;
	if (pDt->ucBitPos > 7) pDt->ucBitPos = 0;

	return (value);
}

inline void next_byte(PUCHAR puc, PDATASTRUCT pDt)
{
	if(pDt->ucBitPos)
		pDt->ucBitPos = 0;
}

UCHAR set_prebit(PUCHAR puc, PDATASTRUCT pDt)	//从puc上取出一个Bit
{
	if (!pDt->ucBitPos)
	{
		if(pDt->dwDataPos)	pDt->dwDataPos --;
		else	return 0;
		pDt->ucBitPos = 7;
		pDt->ucData = *(puc + pDt->dwDataPos);
	}
	else
		pDt->ucBitPos--;

	return 0;
}

short decode_white_run (PUCHAR puc, PDATASTRUCT pDt)
{
	short cumulative = 0, code_value;
	for (;;)
	{
		code_value = decode_white_word (puc, pDt);
		cumulative += code_value;
		if (code_value < 0) return (code_value);
		if (code_value < 64) return (cumulative);
	}
}


short decode_white_word (PUCHAR puc, PDATASTRUCT pDt)
{
	long i;
	if (next_bit(puc, pDt)) /* 1... */
	{
		if (next_bit(puc, pDt)) /* 11... */
		{
			if (next_bit(puc, pDt)) /* 111... */
			{
				if (next_bit(puc, pDt)) /* 1111 */ return (7);
				else /* 1110 */ return (6);
			}
			else /* 110... */
			{
				if (next_bit(puc, pDt)) /* 1101... */
				{
					if (next_bit(puc, pDt)) /* 1101 1 */ return (64);
					else /* 1101 0... */
					{
						if (next_bit(puc, pDt)) /* 1101 01 */ return (15);
						else /* 1101 00 */ return (14);
					}
				}
				else /* 1100 */ return (5);
			}
		}
		else /* 10... */
		{
			if (next_bit(puc, pDt)) /* 101... */
			{
				if (next_bit(puc, pDt)) /* 1011 */ return (4);
				else /* 1010... */
				{
					if (next_bit(puc, pDt)) /* 10101... */
					{
						if (next_bit(puc, pDt)) /* 101011 */ return (17);
						else /* 101010 */ return (16);
					}
					else /* 10100 */ return (9);
				}
			}
			else /* 100... */
			{
				if (next_bit(puc, pDt)) /* 1001... */
				{
					if (next_bit(puc, pDt)) /* 10011 */ return (8);
					else /* 10010 */ return (128);
				}
				else /* 1000 */ return (3);
			}
		}
	}
	else /* 0... */
	{
		if (next_bit(puc, pDt)) /* 01... */
		{
			if (next_bit(puc, pDt)) /* 011... */
			{
				if (next_bit(puc, pDt)) /* 0111 */ return (2);
				else /* 0110... */
				{
					if (next_bit(puc, pDt)) /* 01101... */
					{
						if (next_bit(puc, pDt)) /* 011011... */
						{
							if (next_bit(puc, pDt)) /* 0110111 */ return (256);
							else /* 0110110... */
							{
								if (next_bit(puc, pDt)) /* 01101101... */
								{
									if (next_bit(puc, pDt)) /* 011011011 */ return (1408);
									else /* 011011010 */ return (1344);
								}
								else /* 01101100... */
								{
									if (next_bit(puc, pDt)) /* 011011001 */ return (1280);
									else /* 011011000 */ return (1216);
								}
							}
						}
						else /* 011010... */
						{
							if (next_bit(puc, pDt)) /* 0110101... */
							{
								if (next_bit(puc, pDt)) /* 01101011... */
								{
									if (next_bit(puc, pDt)) /* 011010111 */ return (1152);
									else /* 011010110 */ return (1088);
								}
								else /* 01101010... */
								{
									if (next_bit(puc, pDt)) /* 011010101 */ return (1024);
									else /* 011010100 */ return (960);
								}
							}
							else /* 0110100... */
							{
								if (next_bit(puc, pDt)) /* 01101001... */
								{
									if (next_bit(puc, pDt)) /* 011010011 */ return (896);
									else /* 011010010 */ return (832);
								}
								else /* 01101000 */ return (576);
							}
						}
					}
					else /* 01100... */
					{
						if (next_bit(puc, pDt)) /* 011001... */
						{
							if (next_bit(puc, pDt)) /* 0110011... */
							{
								if (next_bit(puc, pDt)) /* 01100111 */ return (640);
								else /* 01100110 */
								{
									if (next_bit(puc, pDt)) /* 011001101 */ return (768);
									else /* 011001100 */ return (704);
								}
							}
							else /* 0110010 */
							{
								if (next_bit(puc, pDt)) /* 01100101 */ return (512);
								else /* 01100100 */ return (448);
							}
						}
						else /* 011000 */ return (1664);
					}
				}
			}
			else /* 010... */
			{
				if (next_bit(puc, pDt)) /* 0101... */
				{
					if (next_bit(puc, pDt)) /* 01011... */
					{
						if (next_bit(puc, pDt)) /* 010111 */ return (192);
						else /* 010110... */
						{
							if (next_bit(puc, pDt)) /* 0101101... */
							{
								if (next_bit(puc, pDt)) /* 01011011 */ return (58);
								else /* 01011010 */ return (57);
							}
							else /* 0101100... */
							{
								if (next_bit(puc, pDt)) /* 01011001 */ return (56);
								else /* 01011000 */ return (55);
							}
						}
					}
					else /* 01010... */
					{
						if (next_bit(puc, pDt)) /* 010101... */
						{
							if (next_bit(puc, pDt)) /* 0101011 */ return (25);
							else /* 0101010... */
							{
								if (next_bit(puc, pDt)) /* 01010101 */ return (52);
								else /* 01010100 */ return (51);
							}
						}
						else /* 010100... */
						{
							if (next_bit(puc, pDt)) /* 0101001... */
							{
								if (next_bit(puc, pDt)) /* 01010011 */ return (50);
								else /* 01010010 */ return (49);
							}
							else /* 0101000 */ return (24);
						}
					}
				}
				else /* 0100... */
				{
					if (next_bit(puc, pDt)) /* 01001... */
					{
						if (next_bit(puc, pDt)) /* 010011... */
						{
							if (next_bit(puc, pDt)) /* 0100111 */ return (18);
							else /* 0100110... */
							{
								if (next_bit(puc, pDt)) /* 01001101... */
								{
									if (next_bit(puc, pDt)) /* 010011011 */ return (1728);
									else /* 010011010 */ return (1600);
								}
								else /* 01001100... */
								{
									if (next_bit(puc, pDt)) /* 010011001 */ return (1536);
									else /* 010011000 */ return (1472);
								}
							}
						}
						else /* 010010... */
						{
							if (next_bit(puc, pDt)) /* 0100101... */
							{
								if (next_bit(puc, pDt)) /* 01001011 */ return (60);
								else /* 01001010 */ return (59);
							}
							else /* 0100100 */ return (27);
						}
					}
					else /* 01000 */ return (11);
				}
			}
    }
    else /* 00... */
    {
		if (next_bit(puc, pDt)) /* 001... */
		{
			if (next_bit(puc, pDt)) /* 0011... */
			{
				if (next_bit(puc, pDt)) /* 00111 */ return (10);
				else /* 00110... */
				{
					if (next_bit(puc, pDt)) /* 001101... */
					{
						if (next_bit(puc, pDt)) /* 0011011... */
						{
							if (next_bit(puc, pDt)) /* 00110111 */ return (384);
							else /* 00110110 */ return (320);
						}
						else /* 0011010... */
						{
							if (next_bit(puc, pDt)) /* 00110101 */ return (0);
							else /* 00110100 */ return (63);
						}
					}
					else /* 001100... */
					{
						if (next_bit(puc, pDt)) /* 0011001... */
						{
							if (next_bit(puc, pDt)) /* 00110011 */ return (62);
							else /* 00110010 */ return (61);
						}
						else /* 0011000 */ return (28);
					}
				}
			}
			else /* 0010... */
			{
				if (next_bit(puc, pDt)) /* 00101... */
				{
					if (next_bit(puc, pDt)) /* 001011... */
					{
						if (next_bit(puc, pDt)) /* 0010111 */ return (21);
						else /* 0010110... */
						{
							if (next_bit(puc, pDt)) /* 00101101 */ return (44);
							else /* 00101100 */ return (43);
						}
					}
					else /* 001010... */
					{
						if (next_bit(puc, pDt)) /* 0010101... */
						{
							if (next_bit(puc, pDt)) /* 00101011 */ return (42);
							else /* 00101010 */ return (41);
						}
						else /* 0010100... */
						{
							if (next_bit(puc, pDt)) /* 00101001 */ return (40);
							else /* 00101000 */ return (39);
						}
					}
				}
				else /* 00100... */
				{
					if (next_bit(puc, pDt)) /* 001001... */
					{
						if (next_bit(puc, pDt)) /* 0010011 */ return (26);
						else /* 0010010... */
						{
							if (next_bit(puc, pDt)) /* 00100101 */ return (54);
							else /* 00100100 */ return (53);
						}
					}
					else /* 001000 */ return (12);
				}
			}
		}
		else /* 000... */
		{
			if (next_bit(puc, pDt)) /* 0001... */
			{
				if (next_bit(puc, pDt)) /* 00011... */
				{
					if (next_bit(puc, pDt)) /* 000111 */ return (1);
					else /* 000110... */
					{
						if (next_bit(puc, pDt)) /* 0001101... */
						{
							if (next_bit(puc, pDt)) /* 00011011 */ return (32);
							else /* 00011010 */ return (31);
						}
						else /* 0001100 */ return (19);
					}
				}
				else /* 00010... */
				{
					if (next_bit(puc, pDt)) /* 000101... */
					{
						if (next_bit(puc, pDt)) /* 0001011... */
						{
							if (next_bit(puc, pDt)) /* 00010111 */ return (38);
							else /* 00010110 */ return (37);
						}
						else /* 0001010... */
						{
							if (next_bit(puc, pDt)) /* 00010101 */ return (36);
							else /* 00010100 */ return (35);
						}
					}
					else /* 000100... */
					{
						if (next_bit(puc, pDt)) /* 0001001... */
						{
							if (next_bit(puc, pDt)) /* 00010011 */ return (34);
							else /* 00010010 */ return (33);
						}
						else /* 0001000 */ return (20);
					}
				}
			}
			else /* 0000... */
			{
				if (next_bit(puc, pDt)) /* 00001... */
				{
					if (next_bit(puc, pDt)) /* 000011 */ return (13);
					else /* 000010... */
					{
						if (next_bit(puc, pDt)) /* 0000101... */
						{
							if (next_bit(puc, pDt)) /* 00001011 */ return (48);
							else /* 00001010 */ return (47);
						}
						else /* 0000100 */ return (23);
					}
				}
				else /* 00000... */
				{
					if (next_bit(puc, pDt)) /* 000001... */
					{
						if (next_bit(puc, pDt)) /* 0000011 */ return (22);
						else /* 0000010... */
						{
							if (next_bit(puc, pDt)) /* 00000101 */ return (46);
							else /* 00000100 */ return (45);
						}
					}
					else /* 000000... */
					{
						if (next_bit(puc, pDt)) /* 0000001... */
						{
							if (next_bit(puc, pDt)) /* 00000011 */ return (30);
							else /* 00000010 */ return (29);
						}
						else /* 0000 000... */
						{
							if (next_bit(puc, pDt)) /* 0000 0001... */
							{
								if (next_bit(puc, pDt)) /* 0000 0001 1... */
								{
									if (next_bit(puc, pDt)) /* 0000 0001 11... */
									{
										if (next_bit(puc, pDt)) /* 0000 0001 111... */
										{
											if (next_bit(puc, pDt)) /* 0000 0001 1111 */ return (2560);
											else /* 0000 0001 1110 */ return (2496);
										}
										else /* 0000 0001 110... */
										{
											if (next_bit(puc, pDt)) /* 0000 0001 1101 */ return (2432);
											else /* 0000 0001 1100 */ return (2368);
										}
									}
									else /* 0000 0001 10... */
									{
										if (next_bit(puc, pDt)) /* 0000 0001 101 */ return (1920);
										else /* 0000 0001 100 */ return (1856);
									}
								}
								else /* 0000 0001 0... */
								{
									if (next_bit(puc, pDt)) /* 0000 0001 01... */
									{
										if (next_bit(puc, pDt)) /* 0000 0001 011... */
										{
											if (next_bit(puc, pDt)) /* 0000 0001 0111 */ return (2304);
											else /* 0000 0001 0110 */ return (2240);
										}
										else /* 0000 0001 010... */
										{
											if (next_bit(puc, pDt)) /* 0000 0001 0101 */ return (2176);
											else /* 0000 0001 0100 */ return (2112);
										}
									}
									else /* 0000 0001 00... */
									{
										if (next_bit(puc, pDt)) /* 0000 0001 001... */
										{
											if (next_bit(puc, pDt)) /* 0000 0001 0011 */ return (2048);
											else /* 0000 0001 0010 */ return (1984);
										}
										else /* 0000 0001 000 */ return (1792);
									}
								}
							}
							else /* 0000 0000... */
							{
								if (next_bit(puc, pDt)) /* 0000 0000 1 */ return (INVALID_CODE);
								else /* 0000 0000 0... */
								{
									if (next_bit(puc, pDt)) /* 0000 0000 01 */ return (INVALID_CODE);
									else /* 0000 0000 00... */
									{
										if (next_bit(puc, pDt)) /* 0000 0000 001 */
											return (INVALID_CODE);
										else /* 0000 0000 000... */
										{
											if (next_bit(puc, pDt)) /* 0000 0000 0001 */ return (EOL_CODE);
											else /* 0000 0000 0000 */ /* return (INVALID_CODE); */
																	  /* normally this is an invalid code, but *if* we
																	  assume the file has no errors, then we can
																	  greatly simplify pad stripping with the
																	  following... */
																	  for (i=0;i<150000;i++)
																	  {
																		  if(pDt->dwDataPos >= pDt->dwDataLen)	return (EOL_CODE);
																		  if (next_bit(puc, pDt)) return (EOL_CODE);
																	  }
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}
  }
  return -1;
}

short decode_black_run (PUCHAR puc, PDATASTRUCT pDt)
{
	short cumulative = 0, code_value;
	for (;;)
	{
		code_value = decode_black_word (puc, pDt);
		cumulative += code_value;
		if (code_value < 0) return (code_value);
		if (code_value < 64) return (cumulative);
	}
}
short decode_black_word (PUCHAR puc, PDATASTRUCT pDt)
{
	long i;
	if (next_bit(puc, pDt)) /* 1... */
	{
		if (next_bit(puc, pDt)) /* 11 */ return (2);
		else /* 10 */ return (3);
	}
	else /* 0... */
	{
		if (next_bit(puc, pDt)) /* 01... */
		{
			if (next_bit(puc, pDt)) /* 011 */ return (4);
			else /* 010 */ return (1);
		}
		else /* 00... */
		{
			if (next_bit(puc, pDt)) /* 001... */
			{
				if (next_bit(puc, pDt)) /* 0011 */ return (5);
				else /* 0010 */ return (6);
			}
			else /* 000... */
			{
				if (next_bit(puc, pDt)) /* 0001... */
				{
					if (next_bit(puc, pDt)) /* 0001 1 */ return (7);
					else /* 0001 0... */
					{
						if (next_bit(puc, pDt)) /* 0001 01 */ return (8);
						else /* 0001 00 */ return (9);
					}
				}
				else /* 0000... */
				{
					if (next_bit(puc, pDt)) /* 0000 1... */
					{
						if (next_bit(puc, pDt)) /* 0000 11... */
						{
							if (next_bit(puc, pDt)) /* 0000 111 */ return (12);
							else /* 0000 110... */
							{
								if (next_bit(puc, pDt)) /* 0000 1101... */
								{
									if (next_bit(puc, pDt)) /* 0000 1101 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 1101 11 */ return (0);
										else /* 0000 1101 10... */
										{
											if (next_bit(puc, pDt)) /* 0000 1101 101... */
											{
												if (next_bit(puc, pDt)) /* 0000 1101 1011 */ return (43);
												else /* 0000 1101 1010 */ return (42);
											}
											else /* 0000 1101 100 */ return (21);
										}
									}
									else /* 0000 1101 0... */
									{
										if (next_bit(puc, pDt)) /* 0000 1101 01... */
										{
											if (next_bit(puc, pDt)) /* 0000 1101 011... */
											{
												if (next_bit(puc, pDt)) /* 0000 1101 0111 */ return (39);
												else /* 0000 1101 0110 */ return (38);
											}
											else /* 0000 1101 010... */
											{
												if (next_bit(puc, pDt)) /* 0000 1101 0101 */ return (37);
												else /* 0000 1101 0100 */ return (36);
											}
										}
										else /* 0000 1101 00... */
										{
											if (next_bit(puc, pDt)) /* 0000 1101 001... */
											{
												if (next_bit(puc, pDt)) /* 0000 1101 0011 */ return (35);
												else /* 0000 1101 0010 */ return (34);
											}
											else /* 0000 1101 000 */ return (20);
										}
									}
								}
								else /* 0000 1100... */
								{
									if (next_bit(puc, pDt)) /* 0000 1100 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 1100 11... */
										{
											if (next_bit(puc, pDt)) /* 0000 1100 111 */ return (19);
											else /* 0000 1100 110... */
											{
												if (next_bit(puc, pDt)) /* 0000 1100 1101 */ return (29);
												else /* 0000 1100 1100 */ return (28);
											}
										}
										else /* 0000 1100 10... */
										{
											if (next_bit(puc, pDt)) /* 0000 1100 101.. */
											{
												if (next_bit(puc, pDt)) /* 0000 1100 1011 */ return (27);
												else /* 0000 1100 1010 */ return (26);
											}
											else /* 0000 1100 100... */
											{
												if (next_bit(puc, pDt)) /* 0000 1100 1001 */ return (192);
												else /* 0000 1100 1000 */ return (128);
											}
										}
									}
									else /* 0000 1100 0 */ return (15);
								}
							}
						}
						else /* 0000 10... */
						{
							if (next_bit(puc, pDt)) /* 0000 101 */ return (11);
							else /* 0000 100 */ return (10);
						}
					}
					else /* 0000 0... */
					{
						if (next_bit(puc, pDt)) /* 0000 01... */
						{
							if (next_bit(puc, pDt)) /* 0000 011... */
							{
								if (next_bit(puc, pDt)) /* 0000 0111 */ return (14);
								else /* 0000 0110... */
								{
									if (next_bit(puc, pDt)) /* 0000 0110 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 0110 11... */
										{
											if (next_bit(puc, pDt)) /* 0000 0110 111 */ return (22);
											else /* 0000 0110 110... */
											{
												if (next_bit(puc, pDt)) /* 0000 0110 1101 */ return (41);
												else /* 0000 0110 1100 */ return (40);
											}
										}
										else /* 0000 0110 10... */
										{
											if (next_bit(puc, pDt)) /* 0000 0110 101... */
											{
												if (next_bit(puc, pDt)) /* 0000 0110 1011 */ return (33);
												else /* 0000 0110 1010 */ return (32);
											}
											else /* 0000 0110 100... */
											{
												if (next_bit(puc, pDt)) /* 0000 0110 1001 */ return (31);
												else /* 0000 0110 1000 */ return (30);
											}
										}
									}
									else /* 0000 0110 0... */
									{
										if (next_bit(puc, pDt)) /* 0000 0110 01... */
										{
											if (next_bit(puc, pDt)) /* 0000 0110 011... */
											{
												if (next_bit(puc, pDt)) /* 0000 0110 0111 */ return (63);
												else /* 0000 0110 0110 */ return (62);
											}
											else /* 0000 0110 010... */
											{
												if (next_bit(puc, pDt)) /* 0000 0110 0101 */ return (49);
												else /* 0000 0110 0100 */ return (48);
											}
										}
										else /* 0000 0110 00 */ return (17);
									}
								}
							}
							else /* 0000 010... */
							{
								if (next_bit(puc, pDt)) /* 0000 0101... */
								{
									if (next_bit(puc, pDt)) /* 0000 0101 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 0101 11 */ return (16);
										else /* 0000 0101 10... */
										{
											if (next_bit(puc, pDt)) /* 0000 0101 101... */
											{
												if (next_bit(puc, pDt)) /* 0000 0101 1011 */ return (256);
												else /* 0000 0101 1010 */ return (61);
											}
											else /* 0000 0101 100... */
											{
												if (next_bit(puc, pDt)) /* 0000 0101 1001 */ return (58);
												else /* 0000 0101 1000 */ return (57);
											}
										}
									}
									else /* 0000 0101 0... */
									{
										if (next_bit(puc, pDt)) /* 0000 0101 01... */
										{
											if (next_bit(puc, pDt)) /* 0000 0101 011... */
											{
												if (next_bit(puc, pDt)) /* 0000 0101 0111 */ return (47);
												else /* 0000 0101 0110 */ return (46);
											}
											else /* 0000 0101 010... */
											{
												if (next_bit(puc, pDt)) /* 0000 0101 0101 */ return (45);
												else /* 0000 0101 0100 */ return (44);
											}
										}
										else /* 0000 0101 00... */
										{
											if (next_bit(puc, pDt)) /* 0000 0101 001... */
											{
												if (next_bit(puc, pDt)) /* 0000 0101 0011 */ return (51);
												else /* 0000 0101 0010 */ return (50);
											}
											else /* 0000 0101 000 */ return (23);
										}
									}
								}
								else /* 0000 0100 */ return (13);
							}
						}
						else /* 0000 00... */
						{
							if (next_bit(puc, pDt)) /* 0000 001... */
							{
								if (next_bit(puc, pDt)) /* 0000 0011... */
								{
									if (next_bit(puc, pDt)) /* 0000 0011 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 0011 11 */ return (64);
										else /* 0000 0011 10... */
										{
											if (next_bit(puc, pDt)) /* 0000 0011 101... */
											{
												if (next_bit(puc, pDt)) /* 0000 0011 1011... */
												{
													if (next_bit(puc, pDt)) /* 0000 0011 1011 1 */ return (1216);
													else /* 0000 0011 1011 0 */ return (1152);
												}
												else /* 0000 0011 1010... */
												{
													if (next_bit(puc, pDt)) /* 0000 0011 1010 1 */ return (1088);
													else /* 0000 0011 1010 0 */ return (1024);
												}
											}
											else /* 0000 0011 100... */
											{
												if (next_bit(puc, pDt)) /* 0000 0011 1001... */
												{
													if (next_bit(puc, pDt)) /* 0000 0011 1001 1 */ return (960);
													else /* 0000 0011 1001 0 */ return (896);
												}
												else /* 0000 0011 1000 */ return (54);
											}
										}
									}
									else /* 0000 0011 0... */
									{
										if (next_bit(puc, pDt)) /* 0000 0011 01... */
										{
											if (next_bit(puc, pDt)) /* 0000 0011 011... */
											{
												if (next_bit(puc, pDt)) /* 0000 0011 0111 */ return (53);
												else /* 0000 0011 0110... */
												{
													if (next_bit(puc, pDt)) /* 0000 0011 0110 1 */ return (576);
													else /* 0000 0011 0110 0 */ return (512);
												}
											}
											else /* 0000 0011 010... */
											{
												if (next_bit(puc, pDt)) /* 0000 0011 0101 */ return (448);
												else /* 0000 0011 0100 */ return (384);
											}
										}
										else /* 0000 0011 00... */
										{
											if (next_bit(puc, pDt)) /* 0000 0011 001... */
											{
												if (next_bit(puc, pDt)) /* 0000 0011 0011 */ return (320);
												else /* 0000 0011 0010... */
												{
													if (next_bit(puc, pDt)) /* 0000 0011 0010 1 */ return (1728);
													else /* 0000 0011 0010 0 */ return (1664);
												}
											}
											else /* 0000 0011 000 */ return (25);
										}
									}
								}
								else /* 0000 0010... */
								{
									if (next_bit(puc, pDt)) /* 0000 0010 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 0010 11... */
										{
											if (next_bit(puc, pDt)) /* 0000 0010 111 */ return (24);
											else /* 0000 0010 110... */
											{
												if (next_bit(puc, pDt)) /* 0000 0010 1101... */
												{
													if (next_bit(puc, pDt)) /* 0000 0010 1101 1 */ return (1600);
													else /* 0000 0010 1101 0 */ return (1536);
												}
												else /* 0000 0010 1100 */ return (60);
											}
										}
										else /* 0000 0010 10... */
										{
											if (next_bit(puc, pDt)) /* 0000 0010 101... */
											{
												if (next_bit(puc, pDt)) /* 0000 0010 1011 */ return (59);
												else /* 0000 0010 1010... */
												{
													if (next_bit(puc, pDt)) /* 0000 0010 1010 1 */ return (1472);
													else /* 0000 0010 1010 0 */ return (1408);
												}
											}
											else /* 0000 0010 100... */
											{
												if (next_bit(puc, pDt)) /* 0000 0010 1001... */
												{
													if (next_bit(puc, pDt)) /* 0000 0010 1001 1 */ return (1344);
													else /* 0000 0010 1001 0 */ return (1280);
												}
												else /* 0000 0010 1000 */ return (56);
											}
										}
									}
									else /* 0000 0010 0... */
									{
										if (next_bit(puc, pDt)) /* 0000 0010 01... */
										{
											if (next_bit(puc, pDt)) /* 0000 0010 011... */
											{
												if (next_bit(puc, pDt)) /* 0000 0010 0111 */ return (55);
												else /* 0000 0010 0110... */
												{
													if (next_bit(puc, pDt)) /* 0000 0010 0110 1 */ return (832);
													else /* 0000 0010 0110 0 */ return (768);
												}
											}
											else /* 0000 0010 010... */
											{
												if (next_bit(puc, pDt)) /* 0000 0010 0101... */
												{
													if (next_bit(puc, pDt)) /* 0000 0010 0101 1 */ return (704);
													else /* 0000 0010 0101 0 */ return (640);
												}
												else /* 0000 0010 0100 */ return (52);
											}
										}
										else /* 0000 0010 00 */ return (18);
									}
								}
		  }
		  else /* 0000 000... */
		  {
			  if (next_bit(puc, pDt)) /* 0000 0001... */
			  {
				  if (next_bit(puc, pDt)) /* 0000 0001 1... */
				  {
					  if (next_bit(puc, pDt)) /* 0000 0001 11... */
					  {
						  if (next_bit(puc, pDt)) /* 0000 0001 111... */
						  {
							  if (next_bit(puc, pDt)) /* 0000 0001 1111 */ return (2560);
							  else /* 0000 0001 1110 */ return (2496);
						  }
						  else /* 0000 0001 110... */
						  {
							  if (next_bit(puc, pDt)) /* 0000 0001 1101 */ return (2432);
							  else /* 0000 0001 1100 */ return (2368);
						  }
					  }
					  else /* 0000 0001 10... */
					  {
						  if (next_bit(puc, pDt)) /* 0000 0001 101 */ return (1920);
						  else /* 0000 0001 100 */ return (1856);
					  }
				  }
				  else /* 0000 0001 0... */
				  {
					  if (next_bit(puc, pDt)) /* 0000 0001 01... */
					  {
						  if (next_bit(puc, pDt)) /* 0000 0001 011... */
						  {
							  if (next_bit(puc, pDt)) /* 0000 0001 0111 */ return (2304);
							  else /* 0000 0001 0110 */ return (2240);
						  }
						  else /* 0000 0001 010... */
						  {
							  if (next_bit(puc, pDt)) /* 0000 0001 0101 */ return (2176);
							  else /* 0000 0001 0100 */ return (2112);
						  }
					  }
					  else /* 0000 0001 00... */
					  {
						  if (next_bit(puc, pDt)) /* 0000 0001 001... */
						  {
							  if (next_bit(puc, pDt)) /* 0000 0001 0011 */ return (2048);
							  else /* 0000 0001 0010 */ return (1984);
						  }
						  else /* 0000 0001 000 */ return (1792);
					  }
				  }
			  }
			  else /* 0000 0000... */
			  {
				  if (next_bit(puc, pDt)) /* 0000 0000 1 */ return (INVALID_CODE);
				  else /* 0000 0000 0... */
				  {
					  if (next_bit(puc, pDt)) /* 0000 0000 01 */ return (INVALID_CODE);
					  else /* 0000 0000 00... */
					  {
						  if (next_bit(puc, pDt)) /* 0000 0000 001 */
							  return (INVALID_CODE);
						  else /* 0000 0000 000... */
						  {
							  if (next_bit(puc, pDt)) /* 0000 0000 0001 */ return (EOL_CODE);
							  else /* 0000 0000 0000 */ /* return (INVALID_CODE); */
														/* normally this is an invalid code, but *if* we
														assume the file has no errors, then we can
														greatly simplify pad stripping with the
														following... */
														for (i=0;i<150000;i++)
														{
															if(pDt->dwDataPos >= pDt->dwDataLen)	return (EOL_CODE);
															if (next_bit(puc, pDt)) return (EOL_CODE);
														}
						  }
					  }
				  }
			  }
		  }
		}
			}
	}
      }
    }

  }
  return -1;
}

//用于MR编码，获取各种相对码
short null_mode(PUCHAR puc, PDATASTRUCT pDt)
{
	long i;
	if (next_bit(puc, pDt)) /* 1 */ return (VERTICAL_V0_MODE);
	else /* 0... */
	{
		if (next_bit(puc, pDt)) /* 01... */
		{
			if (next_bit(puc, pDt)) /* 011 */ return (VERTICAL_VR1_MODE);
			else /* 010 */ return (VERTICAL_VL1_MODE);
		}
		else /* 00... */
		{
			if (next_bit(puc, pDt)) /* 001 */ return (HORIZONTAL_MODE);
			else /* 000... */
			{
				if (next_bit(puc, pDt)) /* 0001 */ return (PASS_MODE);
				else /* 0000... */
				{
					if (next_bit(puc, pDt)) /* 0000 1... */
					{
						if (next_bit(puc, pDt)) /* 0000 11 */ return (VERTICAL_VR2_MODE);
						else /* 0000 10 */ return (VERTICAL_VL2_MODE);
					}
					else /* 0000 0... */
					{
						if (next_bit(puc, pDt)) /* 0000 01... */
						{
							if (next_bit(puc, pDt)) /* 0000 011 */ return (VERTICAL_VR3_MODE);
							else /* 0000 010 */ return (VERTICAL_VL3_MODE);
						}
						else /* 0000 00... */
						{
							if (next_bit(puc, pDt)) /* 0000 001... */
							{
								if (next_bit(puc, pDt)) /* 0000 0011... */
								{
									if (next_bit(puc, pDt)) /* 0000 0011 1... */
									{
										if (next_bit(puc, pDt)) /* 0000 0011 11 */
											return (EXT_MODE_UNCOMPRESSED);
										else /* 0000 0011 10 */ return (ERROR_MODE);
									}
									else /* 0000 0011 0 */ return (ERROR_MODE);
								}
								else /* 0000 0010 */ return (ERROR_MODE);
							}
							else /* 0000 000 */ 
							{
								if(next_bit(puc, pDt))/* 0000 0001 */ return (ERROR_MODE);
								else/* 0000 0000 ... */
								{
									if(next_bit(puc, pDt))/* 0000 0000 1 */ return (ERROR_MODE);
									else/* 0000 0000 0... */
									{
										if(next_bit(puc, pDt))/* 0000 0000 01 */ return (ERROR_MODE);
										else/* 0000 0000 00... */
										{
											if(next_bit(puc, pDt))/* 0000 0000 001 */ return (ERROR_MODE);
											else/* 0000 0000 000... */
											{
												
												if (next_bit(puc, pDt)) /* 0000 0000 0001 */ return (EOL_CODE);
												else /* 0000 0000 0000 */ /* return (INVALID_CODE); */
																		  /* normally this is an invalid code, but *if* we
																		  assume the file has no errors, then we can
																		  greatly simplify pad stripping with the
																		  following... */
												for (i=0;i<15000;i++) if (next_bit(puc, pDt)) return (EOL_CODE);
																		  
											}
										}
									}
								}

							}//return (ERROR_MODE_1);
							/* under the assumption that there are no errors in the file,
							then this bit string can only be the beginning of an
							EOFB (end-of-facsimile-block) code */
						}
					}
				}
			}
		}
	}
	return (-1);
}

//本函数的目的 提取一个MH行
DWORD	GetMHCodeLineInfo(PUCHAR puc,PDATASTRUCT pDt, PMRCODESTRUCT pMR)
{
	short runlen;
	UCHAR ucCurPtr = pMR->ucPrePtr ^ 1;
	pMR->shCurNum	= 0;
	pMR->shWidth	= 0;
	pMR->ucWhite	= COLOR_WHITE;
	
	while(pDt->dwDataPos < pDt->dwDataLen)
	{
		if(pMR->ucWhite)
		{
			runlen			= decode_white_run(puc, pDt);
			pMR->ucWhite	= COLOR_BLACK;
		}
		else
		{
			runlen			= decode_black_run(puc, pDt);
			pMR->ucWhite	= COLOR_WHITE;
		}
		pMR->RLBuf[ucCurPtr][pMR->shCurNum] = runlen;
		pMR->shCurNum++;
		
		if(pMR->wB4Flag == 0)
			if(pMR->shCurNum > 1780) pMR->shCurNum = 1780;
		else
			if(pMR->shCurNum > 2050) pMR->shCurNum = 2050;

		if(runlen == EOL_CODE)//行结束
		{
			if( (pMR->shWidth == Max_Fax3_Width && pMR->wB4Flag == 0) || 
				(pMR->shWidth == Max_Fax3_B4_Width && pMR->wB4Flag == 1))
			{
				pMR->ucBegin = 1;
				pMR->shHeigh ++;
				if(pMR->RLBuf[ucCurPtr][pMR->shCurNum - 1] == EOL_CODE)	pMR->shCurNum--;
				break;
			}
			//MH3编码有Eol，出错影响到行
			pMR->shWidth	= 0;
			pMR->ucWhite	= COLOR_WHITE;
			pMR->shCurNum	= 0;
		}
		else
		{
			pMR->shWidth += runlen;
		}
		if(pMR->ucMRFlag == MH2_CODE || pMR->ucMRFlag == MH0_CODE	//如果此为MH2编码
			|| pMR->ucMRFlag == MR0_CODE)	//如果为MR但无EOL
		{
			//if(pMR->shWidth == Max_Fax3_Width)
			if( (pMR->shWidth == Max_Fax3_Width && pMR->wB4Flag == 0) || 
				(pMR->shWidth == Max_Fax3_B4_Width && pMR->wB4Flag == 1))
			{
				pMR->ucBegin = 1;
				pMR->shHeigh ++;
				if(pMR->RLBuf[ucCurPtr][pMR->shCurNum - 1] == -3)	pMR->shCurNum--;
				if(pMR->ucMRFlag == MH2_CODE)	next_byte(puc, pDt);	//MH2编码会有误玛存在
				break;
			}
			else if((pMR->shWidth > Max_Fax3_Width && pMR->wB4Flag == 0) ||	//A4 标准
				    (pMR->shWidth > Max_Fax3_B4_Width && pMR->wB4Flag == 1))//B4 标准
			{
				//MH2无Eol，一旦出错，整页出错
				pMR->shWidth	= 0;
				pMR->ucWhite	= COLOR_WHITE;
				pMR->shCurNum	= 0;
			}
		}
	}
	pMR->shPreNum = pMR->shCurNum;
	pMR->ucPrePtr ^= 1;
	return pMR->shWidth;
}

//调试函数，先放着，以后如果没用的,delete it
/*short GetMRHZMode(UCHAR *puc, PDATASTRUCT pDt, PMRCODESTRUCT pMR)
{
	UCHAR ucFirst0 = 0;
	UCHAR ucSecond0= 0;
	while(pDt->dwDataPos < pDt->dwDataLen)
	{
		if(!next_bit(puc, pDt))
		{
			if(ucFirst0 == 0)
			{
				ucFirst0 = 1;
			}
			else if(ucSecond0 == 0)
			{
				ucSecond0 = 1;
			}
		}
		else
		{
			if(ucSecond0 ==1)
			{
				return 1;
			}
			//else if(pMR->ucFirstHZ == 0)
			//{
			//	ucFirst0 = 0;
			//	ucSecond0 = 0;
			//}
			else
			{
				return 2;
			}
		}
	}
	return 0;
}*/



DWORD decode_MRfirst(PUCHAR puc, PDATASTRUCT pDt, PMRCODESTRUCT pMR)
{
	short	shRunLen;
	long	i;
	short   sh=0;
	UCHAR	ucCurPtr = pMR->ucPrePtr ^ 1;
	pMR->shCurNum	= 0;
	pMR->ucWhite	= COLOR_WHITE;
	pMR->shWidth	= 0;

	//pMR->RLBuf[pMR->ucPrePtr][pMR->shPreNum] = 1728;
	pMR->RLBuf[pMR->ucPrePtr][pMR->shPreNum] = pMR->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
	pMR->shPreNum = 1;
	pMR->shHeigh  = 0;
	pMR->ucIsFirst = 0;
	return 0;

	while(pDt->dwDataPos < pDt->dwDataLen)
	{
		if(pMR->ucWhite){
			shRunLen		= decode_white_run(puc, pDt);
			pMR->ucWhite	= 0;
		}
		else{
			shRunLen		= decode_black_run(puc, pDt);
			pMR->ucWhite	= 1;
		}
		pMR->RLBuf[ucCurPtr][pMR->shCurNum] = shRunLen;
		pMR->shCurNum++;
		if(!pMR->wB4Flag)
		{
			if(pMR->shCurNum > 1780) pMR->shCurNum = 1780;	//最大1728个点, 1780 enough
		}
		else
		{
			if(pMR->shCurNum > 2050) pMR->shCurNum = 2050;
		}
		if(shRunLen == EOL_CODE)
		{
			if(next_bit(puc, pDt)) pMR->ucIsFirst = 1;	//下一行是第一行，1维码
			else pMR->ucIsFirst = 0;					//下一行不是第一行，2维码

			if( (pMR->shWidth != Max_Fax3_Width && pMR->wB4Flag == 0) ||
				(pMR->shWidth != Max_Fax3_B4_Width && pMR->wB4Flag == 1))//行错误,出错了，灾难降临，此页无法显示了
			{
				if( (pMR->shWidth > Max_Fax3_Width && pMR->wB4Flag == 0) ||
					(pMR->shWidth > Max_Fax3_B4_Width && pMR->wB4Flag ))
				{
					pMR->shWidth = 0;
					for(i = 0; i < pMR->shCurNum; i++)
					{
						pMR->shWidth += pMR->RLBuf[ucCurPtr][i];
						if((pMR->shWidth > Max_Fax3_Width && pMR->wB4Flag == 0) || 
						   (pMR->shWidth > Max_Fax3_B4_Width && pMR->wB4Flag == 1))break;
					}
					shRunLen = -3;
				}
				pMR->shHeigh++;
				break;
			}
			else//行正确
			{
				pMR->ucBegin = 1;
				pMR->shHeigh ++;
				pMR->ucPrePtr ^= 1;
				//PutFax3Run();	//MR->MH用到得
				pMR->shPreNum = pMR->shCurNum;
				pMR->shWidth  = 0;
				break;
			}
			pMR->shWidth = 0;//参数归0，准备解下一行
			pMR->ucWhite = 1;
			pMR->shCurNum= 0;
		}
		else	pMR->shWidth += shRunLen; //width += runlen;//行未结束

		if( (pMR->shWidth == Max_Fax3_Width && pMR->wB4Flag == 0)	||//G4 没有EOL_CODE，judge width 
			(pMR->shWidth == Max_Fax3_B4_Width && pMR->wB4Flag))
		{
			if(next_bit(puc, pDt)) pMR->ucIsFirst = 1;	//下一行是第一行，1维码
			else pMR->ucIsFirst = 0;					//下一行不是第一行，2维码
			
			pMR->ucBegin = 1;
			pMR->shHeigh ++;
			pMR->ucPrePtr ^= 1;	//备份当前行
			//PutFax3Run();	//MR->MH用到得
			pMR->shPreNum = pMR->shCurNum;
			pMR->shWidth  = 0;
			break;
		}

	}
	return 1;

}


short decode_MRnext(PUCHAR puc, PDATASTRUCT pDt, PMRCODESTRUCT pMR)
{
	short	runlen, i;
	WORD	width = 0;
	BYTE	linestart = 1;
	int		n;
	short	mode = 0;
	UCHAR	ucCurPtr = pMR->ucPrePtr ^ 1;
	MRLINPOS mrTemp;
	mrTemp.nLinPos = 0;
	mrTemp.ucColor = COLOR_WHITE;
 	mrTemp.nRunPos = 0;
	pMR->shWidth = 0;	//用于统计长度

	pMR->a0.nLinPos = 0;
	pMR->a0.nRunPos = 0;
	pMR->a0.ucColor = COLOR_WHITE;

	 
	pMR->b1.nLinPos = pMR->RLBuf[pMR->ucPrePtr][0];
	pMR->b1.nRunPos = 1;
	pMR->b1.ucColor = COLOR_BLACK;




	pMR->b2.nRunPos = pMR->b1.nRunPos + 1;
	pMR->b2.nLinPos = pMR->b1.nLinPos + pMR->RLBuf[pMR->ucPrePtr][pMR->b1.nRunPos];
	pMR->b2.ucColor = pMR->b1.ucColor ^ 0x01;

	if(pMR->b1.nRunPos >= pMR->shPreNum)
	{
		if(pMR->wB4Flag)
		{
			pMR->b1.nLinPos = Max_Fax3_B4_Width;
			pMR->b2.nLinPos = Max_Fax3_B4_Width;
		}
		else
		{
			pMR->b1.nLinPos = Max_Fax3_Width;
			pMR->b2.nLinPos = Max_Fax3_Width;
		}
	}

	if(pMR->b1.nLinPos >= Max_Fax3_Width && pMR->wB4Flag == 0) pMR->b2.nLinPos = Max_Fax3_Width;
	if(pMR->b1.nLinPos >= Max_Fax3_B4_Width && pMR->wB4Flag == 1) pMR->b2.nLinPos = Max_Fax3_B4_Width;

	pMR->shCurNum = 0;

	memset(pMR->RLBuf[ucCurPtr], 0, 4100);


	while(pDt->dwDataPos < pDt->dwDataLen)
	//while(pos <= dwLen )
	{
		//处理各个模式
		mode=null_mode(puc, pDt);
		switch (mode)
		{
		case PASS_MODE: //skip (pass) two color changes on the previous row //
			
			runlen = pMR->b2.nLinPos - pMR->a0.nLinPos;
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			
			pMR->a0.nLinPos = pMR->b2.nLinPos;
			

			pMR->shWidth += runlen;
			break;

		case HORIZONTAL_MODE: // revert to 1-dimensional modified Huffman encoding for a pair of runs
			
			if(pMR->a0.ucColor == COLOR_WHITE)
			{
				runlen=decode_white_run(puc, pDt);
				pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			
				pMR->shCurNum++;
			
				pMR->a0.nLinPos += runlen;
			
				pMR->shWidth += runlen;

				runlen=decode_black_run(puc, pDt);
				pMR->RLBuf[ucCurPtr][pMR->shCurNum] = runlen;
			
				pMR->shCurNum++;
			
				pMR->a0.nLinPos += runlen;
				
				pMR->shWidth += runlen;
			}
			else//a0.color == BLACK
			{
				runlen=decode_black_run(puc, pDt);
				pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			
				pMR->shCurNum ++;
			
				pMR->a0.nLinPos += runlen;
			
				pMR->shWidth += runlen;

				runlen=decode_white_run(puc, pDt);
				pMR->RLBuf[ucCurPtr][pMR->shCurNum] = runlen;	
			
				pMR->shCurNum++;
			
				pMR->a0.nLinPos += runlen;
		
				pMR->shWidth += runlen;
			}
			if(pMR->a0.nLinPos >= Max_Fax3_Width && pMR->wB4Flag == 0)	pMR->a0.nLinPos = Max_Fax3_Width;
			if(pMR->a0.nLinPos >= Max_Fax3_B4_Width && pMR->wB4Flag==1) pMR->a0.nLinPos = Max_Fax3_B4_Width;
			break;
			
		case VERTICAL_V0_MODE://the next color change begins at the same location as in the previous row 
			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos;
	
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;

			pMR->shCurNum++;

			pMR->a0.ucColor ^=1;

			pMR->a0.nLinPos = pMR->b1.nLinPos;


			pMR->shWidth += runlen;
			break;

		case VERTICAL_VR1_MODE: // the next color change begins one pixel to the right of its location on the previous row 
			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos + 1;
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			pMR->shCurNum++;
			pMR->a0.ucColor ^=1;
			pMR->a0.nLinPos = pMR->b1.nLinPos + 1;
			if(pMR->a0.nLinPos >= Max_Fax3_Width && pMR->wB4Flag == 0)	pMR->a0.nLinPos = Max_Fax3_Width;
			if(pMR->a0.nLinPos >= Max_Fax3_B4_Width && pMR->wB4Flag==1) pMR->a0.nLinPos = Max_Fax3_B4_Width;
			pMR->shWidth += runlen;
			break;

		case VERTICAL_VR2_MODE: // the next color change begins two pixels to the right of its location on the previous row 
			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos + 2;
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			pMR->shCurNum++;
			pMR->a0.ucColor ^=1;
			pMR->a0.nLinPos = pMR->b1.nLinPos +2;
			if(pMR->a0.nLinPos >= Max_Fax3_Width && pMR->wB4Flag == 0)	pMR->a0.nLinPos = Max_Fax3_Width;
			if(pMR->a0.nLinPos >= Max_Fax3_B4_Width && pMR->wB4Flag==1) pMR->a0.nLinPos = Max_Fax3_B4_Width;

			pMR->shWidth += runlen;
			break;

		case VERTICAL_VR3_MODE: // the next color change begins three pixels to the right of its location on the previous row 
			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos + 3;

			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;

			pMR->shCurNum++;
	
			pMR->a0.ucColor ^=1;

			pMR->a0.nLinPos = pMR->b1.nLinPos +3;

			if(pMR->a0.nLinPos >= Max_Fax3_Width && pMR->wB4Flag == 0)	pMR->a0.nLinPos = Max_Fax3_Width;
			if(pMR->a0.nLinPos >= Max_Fax3_B4_Width && pMR->wB4Flag==1) pMR->a0.nLinPos = Max_Fax3_B4_Width;

			pMR->shWidth += runlen;
			break;
			
		case VERTICAL_VL1_MODE: // the next color change begins one pixel to the left of its location on the previous row 


			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos -1;
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			pMR->shCurNum++;
			pMR->a0.ucColor ^=1;

			pMR->a0.nLinPos = pMR->b1.nLinPos - 1;


			pMR->shWidth += runlen;
			break;
			
		case VERTICAL_VL2_MODE: // the next color change begins two pixels to the left of its location on the previous row 


			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos -2;
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			pMR->shCurNum++;
			pMR->a0.ucColor ^=1;
			pMR->a0.nLinPos = pMR->b1.nLinPos - 2;

			pMR->shWidth += runlen;
			break;
			
		case VERTICAL_VL3_MODE: // the next color change begins three pixels to the left of its location on the previous row 

			runlen = pMR->b1.nLinPos - pMR->a0.nLinPos - 3;
			pMR->RLBuf[ucCurPtr][pMR->shCurNum] += runlen;
			pMR->shCurNum++;
			pMR->a0.ucColor ^=1;
			pMR->a0.nLinPos = pMR->b1.nLinPos - 3;

			pMR->shWidth += runlen;
			break;
		case EXT_MODE_UNCOMPRESSED: 
			// enter extension type 7 ("111"), an uncompressed encoding scheme 
			//return (ERROR_UNSUPPORTED_EXTENSION);
			n =1;
			break;
		case ERROR_MODE: 
			// The bit pattern found corresponds to an unknown or invalid codeword.  
			//This MAY be one of the seven possible extensions not defined by the 
			//specification. 
			//return (ERROR_INVALID_CODEWORD);
			n =1;
			break;
		case ERROR_MODE_1: 
			//assumed in this implementation to be equivalent to EOFB (end-of-facsimile-block)
			//return (RETURN_OK);
			n =1;
			break;
		//default: // we should never get here; if we do, the tables are bad
			//return (ERROR_PROGRAM_LOGIC);
			//break;
		
		
		case EOL_CODE://行结束

			if(pMR->ucMRFlag == MMR_CODE)	return 2;
			if(next_bit(puc, pDt))
			{
				pMR->ucIsFirst = 1;	//下一行是第一行，1维码
				if(!pMR->ucBegin)	return 3;	//用一维的方式解
			}
			else pMR->ucIsFirst = 0;					//下一行不是第一行，2维码
			
			width = pMR->shWidth;
			
			if( (width != Max_Fax3_Width && pMR->wB4Flag == 0) ||
				(width != Max_Fax3_B4_Width && pMR->wB4Flag == 1))//行错误
			{
				if(width == 0)
				{
					pMR->ucIsFirst = 1;
				}
				else
				{
					if(!pMR->ucBegin) return 1;
					if( (width < Max_Fax3_Width && pMR->wB4Flag == 0) ||
						(width < Max_Fax3_B4_Width && pMR->wB4Flag == 1) )
					{
						pMR->RLBuf[ucCurPtr][pMR->shCurNum] = Max_Fax3_Width - width;
						pMR->shCurNum++;
						/*if(!pMR->RLBuf[ucCurPtr][pMR->shCurNum])
						{
							pMR->RLBuf[ucCurPtr][pMR->shCurNum] = -3;
							pMR->shCurNum ++;
						}
						else
						{
							pMR->shCurNum ++;
							pMR->RLBuf[ucCurPtr][pMR->shCurNum] = -3;
							pMR->shCurNum ++;

						}*/
					}
					else
					{
						width=0;
						for(i = 0; i < pMR->shCurNum; i++)
						{
							width += pMR->RLBuf[ucCurPtr][i];
							if((width > Max_Fax3_Width && pMR->wB4Flag == 0) ||
							  (width > Max_Fax3_B4_Width && pMR->wB4Flag == 1))
								break;
						}

					}
					pMR->shHeigh++;
					return 1;
				}	
			}
			else//行正确
			{
				pMR->ucBegin = 1;
				pMR->shHeigh++;
				/*if(!pMR->RLBuf[ucCurPtr][pMR->shCurNum])
				{
					pMR->RLBuf[ucCurPtr][pMR->shCurNum] = -3;
					pMR->shCurNum++;
				}
				else
				{
					pMR->shCurNum++;
					pMR->RLBuf[ucCurPtr][pMR->shCurNum] = -3;
					pMR->shCurNum++;
				}*/
				pMR->ucPrePtr ^= 1;
				pMR->shPreNum = pMR->shCurNum;
				return 0;
			}
			//准备解下一行
			pMR->ucWhite	= 1;
			pMR->shCurNum	= 0;
		}//case
		if(pMR->shWidth > Max_Fax3_Width && pMR->wB4Flag == 0)
		{
			pMR->shWidth = Max_Fax3_Width;

			pMR->RLBuf[ucCurPtr][pMR->shCurNum-1]--;
		}
		else if(pMR->shWidth > Max_Fax3_B4_Width && pMR->wB4Flag == 1)
		{
			pMR->shWidth = Max_Fax3_B4_Width;

			pMR->RLBuf[ucCurPtr][pMR->shCurNum-1]--;
		}
		if(((pMR->shWidth == Max_Fax3_Width && pMR->wB4Flag == 0) || (pMR->shWidth == Max_Fax3_B4_Width && pMR->wB4Flag)) 
			&& (pMR->ucMRFlag == MMR_CODE || pMR->ucMRFlag == MR0_CODE))
		{
			pMR->ucBegin = 1;
			pMR->shHeigh++;
			/*if(!pMR->RLBuf[ucCurPtr][pMR->shCurNum])
			{
				pMR->RLBuf[ucCurPtr][pMR->shCurNum] = -3;
				pMR->shCurNum++;
			}
			else
			{
				pMR->shCurNum++;
				pMR->RLBuf[ucCurPtr][pMR->shCurNum] = -3;
				pMR->shCurNum++;
			}*/
			pMR->ucPrePtr ^= 1;

			pMR->shPreNum = pMR->shCurNum;

			//MR需要读取标志位
			if(pMR->ucMRFlag == MR0_CODE)
				pMR->ucIsFirst = next_bit(puc, pDt);
			return 0;
		}

		//计算b1,b2
		//++start+++ changed by netwolf for 提高MR解码性能，2010.11.30
		if((mrTemp.nLinPos > pMR->a0.nLinPos) && (mrTemp.ucColor != pMR->a0.ucColor))	
		{
		}
		else
		{
			if( mrTemp.nRunPos > 1 
				&& mrTemp.nLinPos > pMR->a0.nLinPos + pMR->RLBuf[pMR->ucPrePtr][mrTemp.nRunPos-1]
				&& mrTemp.ucColor == pMR->a0.ucColor)  ////////问题在这里
			{
				if((mrTemp.nLinPos == Max_Fax3_Width && pMR->wB4Flag == 0)
					||(mrTemp.nLinPos == Max_Fax3_B4_Width && pMR->wB4Flag))
				{
				}
				else
				{
					mrTemp.nLinPos -= pMR->RLBuf[pMR->ucPrePtr][mrTemp.nRunPos-1];
					mrTemp.nRunPos--;
					mrTemp.ucColor ^= 1;
				}
			}
			else
			{
				for(i = mrTemp.nRunPos; i < pMR->shPreNum; i++)
				{
					mrTemp.nLinPos += pMR->RLBuf[pMR->ucPrePtr][i];
					mrTemp.ucColor ^= 1;
					mrTemp.nRunPos++;	
				
					if((mrTemp.nLinPos > pMR->a0.nLinPos) && (mrTemp.ucColor != pMR->a0.ucColor))break;	
				}
			}

		
		}


		pMR->b1.nRunPos = mrTemp.nRunPos;
		pMR->b1.nLinPos = mrTemp.nLinPos;
 		pMR->b1.ucColor = mrTemp.ucColor;
		if(mrTemp.nRunPos >= pMR->shPreNum)
		{
			//mrTemp.nLinPos = Max_Fax3_Width;
			mrTemp.nLinPos = pMR->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
			mrTemp.nRunPos = pMR->shPreNum - 1;
			mrTemp.ucColor = (mrTemp.nRunPos + 1) % 2;
		}
		//++ end +++ changed by netwolf for 提高MR解码性能，2010.11.30
		pMR->b2.nLinPos = pMR->b1.nLinPos + pMR->RLBuf[pMR->ucPrePtr][pMR->b1.nRunPos];

		if(pMR->b1.nRunPos >= pMR->shPreNum)		
		{
			if(pMR->wB4Flag == 0)
			{
				pMR->b1.nLinPos = Max_Fax3_Width;
				pMR->b2.nLinPos = Max_Fax3_Width;
			}
			else
			{
				pMR->b1.nLinPos = Max_Fax3_B4_Width;
				pMR->b2.nLinPos = Max_Fax3_B4_Width;
			}
		}
		if(pMR->b1.nLinPos >= Max_Fax3_Width && pMR->wB4Flag == 0)pMR->b2.nLinPos = Max_Fax3_Width;
		if(pMR->b1.nLinPos >= Max_Fax3_B4_Width && pMR->wB4Flag == 1)pMR->b2.nLinPos = Max_Fax3_B4_Width;		
		if(pMR->shCurNum > 1780 && pMR->wB4Flag == 0) pMR->shCurNum = 1780;
		if(pMR->shCurNum > 2050 && pMR->wB4Flag == 1) pMR->shCurNum = 2050;
	}

	return 1;
}

//从G3文件中读取行结束编码
//000,000,000,001 --G3 可以
//G4 只能通过像素计算长度
DWORD G4CountRowNum(UCHAR *pBuf, PPAGEINFO lpPageInfo)
{
	DWORD			dwLen;
	DATASTRUCT		DtStr;		//是否把这两个结构保存起来，还需要到后面再看
	MRCODESTRUCT	DtMrCode;
	short			sRet=0;
	
	dwLen = lpPageInfo->dwDataLen;
	DtMrCode.shHeigh	= 0;
	DtMrCode.ucBegin	= 0;
	DtMrCode.shCurNum	= 0;
	DtMrCode.shPreNum	= 0;
	DtMrCode.ucWhite	= COLOR_WHITE;
	DtMrCode.shWidth	= 0;
	DtMrCode.ucIsFirst	= 1;
	DtMrCode.ucPrePtr = 0;
	//DtMrCode.RLBuf[DtMrCode.ucPrePtr][DtMrCode.shPreNum] = 1728;	//默认第一行是白行
	DtMrCode.RLBuf[DtMrCode.ucPrePtr][DtMrCode.shPreNum] = lpPageInfo->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
	DtMrCode.shPreNum	= 1;
	DtMrCode.ucMRFlag	= MMR_CODE;
	DebugMsg("wB4   %d",  DtMrCode.wB4Flag);
	DtMrCode.wB4Flag    = lpPageInfo->wB4Flag;
	DebugMsg("wB4 XX   %d",  DtMrCode.wB4Flag);
	DtStr.dwDataLen =  dwLen;
	DtStr.dwDataPos = 0;
	DtStr.ucBitPos  = 0;
	DtStr.ucData	= 0;
	DtStr.dwRowCount= 0;
	
	while(DtStr.dwDataPos < DtStr.dwDataLen)	//dwLen变量有溢出，原因待查。先用DtStr.dwDataLen代替。
	{
		sRet=decode_MRnext(pBuf, &DtStr, &DtMrCode);
		if(sRet == 2) break;		//MR编码解出来
	}
	DtStr.dwRowCount = (DWORD)DtMrCode.shHeigh;
	lpPageInfo->dwDataLen = DtStr.dwDataPos;	//吧后面没用的数据过滤掉
	return DtStr.dwRowCount;
}
//+++end+++		added by xxh for 支持Fax G4



//+++start+++ marsked by netwolf,2010.11.25
//DWORD EncodeMRtoMMR(PUCHAR puc, PDATASTRUCT pDt, PMRCODESTRUCT pMrCode, PTagMRDATA pMr)
//{
//	int	n, j;
//	MRLINPOS C0, C1, C2, R1, R2;
//
//	C0.ucColor = COLOR_BLACK;
//	C0.nLinPos = -1;
//	C0.nRunPos = -1;
//	C1.ucColor = COLOR_WHITE;
//	C1.nLinPos = 0;
//	C1.nRunPos = 0;
//	C2.ucColor = COLOR_WHITE;
//	C2.nLinPos = 0;
//	C2.nRunPos = 0;
//
//	R1.ucColor = COLOR_WHITE;
//	R1.nLinPos = 0;
//	R1.nRunPos = 0;//Max_Fax3_Width;
//	R2.ucColor = COLOR_WHITE;
//	R2.nLinPos = 0;
//	R2.nRunPos = 0;//Max_Fax3_Width;
//	//R1.color  = WHITE;	R1.linPos = 0;	R1.runPos = 0;
//	
//	//pMrCode->shPreNum = 0;
//	pMrCode->shCurNum = 0;
//	//memset(pMrCode->preRLBuf, 0, 3560);
//	memset(pMrCode->curRLBuf, 0, 3560);
//	while(pDt->dwDataPos < pDt->dwDataLen)
//	{
//		GetMHCodeLineInfo(puc, pDt, pMrCode);	//取得一行的信息
//		/*if(nKP == nK)					//此对MR编码有效
//		{
//			memcpy(preRL,curRL,curnum*2);	//此行为MH编码
//			prenum = curnum;				//取得参考行
//
//			PutFax3Code(MH_Flag, 1);
//			PutFax3Run();					//将此行写入内存
//			PutFax3Fill(nNullNum);
//			PutFax3Span(0, EOL_CODE);
//
//			GetCodeLineInfo(puc, dwLen);
//			nKP--;
//		}*/	//写入参考行，对MR编码有效，对MMR编码无效
//		C0.ucColor = COLOR_WHITE;
//		C0.nLinPos = 0;
//		C0.nRunPos = 0;
//		C1.ucColor = COLOR_BLACK;
//		C1.nLinPos = pMrCode->curRLBuf[0];
//		C1.nRunPos = 1;
//
//		if(C1.nRunPos + 1 < pMrCode->shCurNum)
//		{
//			C2.nRunPos = 2;
//			C2.nLinPos = C1.nLinPos + pMrCode->curRLBuf[1];
//			C2.ucColor = COLOR_WHITE;
//		}
//		else{
//			C2.nRunPos = pMrCode->shCurNum;
//			C2.nLinPos = Max_Fax3_Width;
//			C2.ucColor = COLOR_WHITE;
//		}
//		R1.nRunPos = 1;
//		R1.nLinPos = pMrCode->preRLBuf[0];
//		R1.ucColor = COLOR_BLACK;
//		if(R1.nRunPos + 1 < pMrCode->shPreNum)
//		{		
//			R2.nRunPos = 2;
//			R2.nLinPos = R1.nLinPos + pMrCode->preRLBuf[1];
//			R2.ucColor = COLOR_BLACK;
//		}
//		else{
//			R2.nLinPos = Max_Fax3_Width;
//			R2.ucColor = COLOR_WHITE;
//			R2.nRunPos = pMrCode->shPreNum;
//		}
//		
//		//PutFax3Code(MR_Flag, 1);	//Mr需要用到
//		if(pMrCode->shCurNum == 0)	return 1;
//
//		//对curRL进行MR编码
//		while(1)
//		{
//			if(R2.nLinPos >= C1.nLinPos){
//				n = R1.nLinPos - C1.nLinPos;
//				if (-3 <= n  &&  n <= 3){
//					/* Vertical mode */
//					PutFax3Code(pMr, MR_Codes[n+3].code, MR_Codes[n+3].length);
//					C0.nLinPos = C1.nLinPos; 
//					C0.ucColor = C1.ucColor;
//					C0.nRunPos = C1.nRunPos;
//				}
//				else{
//					/* Horizontal mode */
//					PutFax3Code(pMr, MR_Codes[HORIZONTAL_MODE].code, MR_Codes[HORIZONTAL_MODE].length);
//					if(C0.ucColor == COLOR_WHITE){
//						PutFax3Span(pMr, 0, C1.nLinPos - C0.nLinPos);
//						PutFax3Span(pMr, 1, C2.nLinPos - C1.nLinPos);
//					}else{
//						PutFax3Span(pMr, 1, C1.nLinPos - C0.nLinPos);
//						PutFax3Span(pMr, 0, C2.nLinPos - C1.nLinPos);
//					}
//					C0.nLinPos = C2.nLinPos;
//					C0.ucColor = C2.ucColor;
//				}
//			}
//			else{
//				/* Pass mode */
//				PutFax3Code(pMr, MR_Codes[PASS_MODE].code, MR_Codes[PASS_MODE].length);
//				C0.nLinPos = R2.nLinPos;
//			}
//
//			if(C0.nLinPos == Max_Fax3_Width)	break;
//			R1.ucColor = COLOR_WHITE;
//			R1.nLinPos = 0;
//			R1.nLinPos = 0;
//			for(j = 0; j < pMrCode->shPreNum; j++){
//				if(R1.ucColor != C0.ucColor && R1.nLinPos > C0.nLinPos)	break;
//				R1.ucColor ^= 1;
//				R1.nLinPos += pMrCode->preRLBuf[R1.nRunPos];
//				R1.nRunPos++;
//			}
//			if(R1.nRunPos +1 < pMrCode->shPreNum){
//				R2.ucColor = R1.ucColor ^ 1;
//				R2.nRunPos = R1.nRunPos + 1;
//				R2.nLinPos = R1.nLinPos + pMrCode->preRLBuf[R1.nRunPos];
//			}
//			else{
//				R2.nLinPos = Max_Fax3_Width;
//				R2.nRunPos = pMrCode->shPreNum;
//			}
//			
//			C1.ucColor = COLOR_WHITE;
//			C1.nLinPos = 0;
//			C1.nRunPos = 0;
//			for(j = 0; j < pMrCode->shCurNum; j++)
//			{
//				if(C1.ucColor != C0.ucColor && C1.nRunPos > C0.nLinPos) break;
//				C1.ucColor ^= 1;
//				C1.nLinPos += pMrCode->curRLBuf[C1.nRunPos];
//				C1.nRunPos ++;
//			}
//			if(C1.nRunPos + 1 < pMrCode->shCurNum){
//				C2.ucColor = C1.ucColor ^ 1;
//				C2.nRunPos = C1.nRunPos + 1;
//				C2.nLinPos = C1.nLinPos + pMrCode->curRLBuf[C1.nRunPos];
//			}
//			else{
//				C2.nLinPos = Max_Fax3_Width;
//				C2.nRunPos = pMrCode->shCurNum;
//			}
//		}
//		memcpy(pMrCode->preRLBuf, pMrCode->curRLBuf, pMrCode->shCurNum * 2);
//		pMrCode->shPreNum = pMrCode->shCurNum;
//	}
//	return 1;
//}
//DWORD EncodeMHtoMMR(PUCHAR puc, PDATASTRUCT pDt, PMRCODESTRUCT pMrCode, PTagMRDATA pMr)
//{
//	int	n, j;
//	MRLINPOS C0, C1, C2, R1, R2;
//
//    static const T4TABLEENTRY MR_Codes[] =	//R1 - C1 决定 
//    {
//        { 7, 0x03},	//0        /* VR3          0000 011 */	
//        { 6, 0x03}, //1        /* VR2          0000 11 */		
//        { 3, 0x03}, //2        /* VR1          011 */
//        { 1, 0x01}, //3        /* V0           1 */
//        { 3, 0x02}, //4        /* VL1          010 */
//        { 6, 0x02}, //5        /* VL2          0000 10 */
//        { 7, 0x02}, //6        /* VL3          0000 010 */
//        { 3, 0x01}, //7        /* horizontal   001 */
//        { 4, 0x01}  //8        /* pass         0001 */
//
//	};
//	C0.ucColor = COLOR_BLACK;
//	C0.nLinPos = -1;
//	C0.nRunPos = -1;
//	C1.ucColor = COLOR_WHITE;
//	C1.nLinPos = 0;
//	C1.nRunPos = 0;
//	C2.ucColor = COLOR_WHITE;
//	C2.nLinPos = 0;
//	C2.nRunPos = 0;
//
//	R1.ucColor = COLOR_WHITE;
//	R1.nLinPos = 0;
//	R1.nRunPos = 0;//Max_Fax3_Width;
//	R2.ucColor = COLOR_WHITE;
//	R2.nLinPos = 0;
//	R2.nRunPos = 0;//Max_Fax3_Width;
//	//R1.color  = WHITE;	R1.linPos = 0;	R1.runPos = 0;
//	
//	//pMrCode->shPreNum = 0;
//	pMrCode->shCurNum = 0;
//	//memset(pMrCode->preRLBuf, 0, 3560);
//	memset(pMrCode->curRLBuf, 0, 3560);
//	while(pDt->dwDataPos < pDt->dwDataLen)
//	{
//		GetMHCodeLineInfo(puc, pDt, pMrCode);	//取得一行的信息
//		/*if(nKP == nK)					//此对MR编码有效
//		{
//			memcpy(preRL,curRL,curnum*2);	//此行为MH编码
//			prenum = curnum;				//取得参考行
//
//			PutFax3Code(MH_Flag, 1);
//			PutFax3Run();					//将此行写入内存
//			PutFax3Fill(nNullNum);
//			PutFax3Span(0, EOL_CODE);
//
//			GetCodeLineInfo(puc, dwLen);
//			nKP--;
//		}*/	//写入参考行，对MR编码有效，对MMR编码无效
//		C0.ucColor = COLOR_WHITE;
//		C0.nLinPos = 0;
//		C0.nRunPos = 0;
//		C1.ucColor = COLOR_BLACK;
//		C1.nLinPos = pMrCode->curRLBuf[0];
//		C1.nRunPos = 1;
//
//		if(C1.nRunPos + 1 < pMrCode->shCurNum)
//		{
//			C2.nRunPos = 2;
//			C2.nLinPos = C1.nLinPos + pMrCode->curRLBuf[1];
//			C2.ucColor = COLOR_WHITE;
//		}
//		else{
//			C2.nRunPos = pMrCode->shCurNum;
//			C2.nLinPos = Max_Fax3_Width;
//			C2.ucColor = COLOR_WHITE;
//		}
//		R1.nRunPos = 1;
//		R1.nLinPos = pMrCode->preRLBuf[0];
//		R1.ucColor = COLOR_BLACK;
//		if(R1.nRunPos + 1 < pMrCode->shPreNum)
//		{		
//			R2.nRunPos = 2;
//			R2.nLinPos = R1.nLinPos + pMrCode->preRLBuf[1];
//			R2.ucColor = COLOR_BLACK;
//		}
//		else{
//			R2.nLinPos = Max_Fax3_Width;
//			R2.ucColor = COLOR_WHITE;
//			R2.nRunPos = pMrCode->shPreNum;
//		}
//		
//		//PutFax3Code(MR_Flag, 1);	//Mr需要用到
//		if(pMrCode->shCurNum == 0)	return 1;
//
//		//对curRL进行MR编码
//		while(1)
//		{
//			if(R2.nLinPos >= C1.nLinPos){
//				n = R1.nLinPos - C1.nLinPos;
//				if (-3 <= n  &&  n <= 3){
//					/* Vertical mode */
//					PutFax3Code(pMr, MR_Codes[n+3].code, MR_Codes[n+3].length);
//					C0.nLinPos = C1.nLinPos; 
//					C0.ucColor = C1.ucColor;
//					C0.nRunPos = C1.nRunPos;
//				}
//				else{
//					/* Horizontal mode */
//					PutFax3Code(pMr, MR_Codes[HORIZONTAL_MODE].code, MR_Codes[HORIZONTAL_MODE].length);
//					if(C0.ucColor == COLOR_WHITE){
//						PutFax3Span(pMr, 0, C1.nLinPos - C0.nLinPos);
//						PutFax3Span(pMr, 1, C2.nLinPos - C1.nLinPos);
//					}else{
//						PutFax3Span(pMr, 1, C1.nLinPos - C0.nLinPos);
//						PutFax3Span(pMr, 0, C2.nLinPos - C1.nLinPos);
//					}
//					C0.nLinPos = C2.nLinPos;
//					C0.ucColor = C2.ucColor;
//				}
//			}
//			else{
//				/* Pass mode */
//				PutFax3Code(pMr, MR_Codes[PASS_MODE].code, MR_Codes[PASS_MODE].length);
//				C0.nLinPos = R2.nLinPos;
//			}
//
//			if(C0.nLinPos == Max_Fax3_Width)	break;
//			R1.ucColor = COLOR_WHITE;
//			R1.nLinPos = 0;
//			R1.nRunPos = 0;
//			for(j = 0; j < pMrCode->shPreNum; j++){
//				if(R1.ucColor != C0.ucColor && R1.nLinPos > C0.nLinPos)	break;
//				R1.ucColor ^= 1;
//				R1.nLinPos += pMrCode->preRLBuf[R1.nRunPos];
//				R1.nRunPos++;
//			}
//			if(R1.nRunPos +1 < pMrCode->shPreNum){
//				R2.ucColor = R1.ucColor ^ 1;
//				R2.nRunPos = R1.nRunPos + 1;
//				R2.nLinPos = R1.nLinPos + pMrCode->preRLBuf[R1.nRunPos];
//			}
//			else{
//				R2.nLinPos = Max_Fax3_Width;
//				R2.nRunPos = pMrCode->shPreNum;
//			}
//			
//			C1.ucColor = COLOR_WHITE;
//			C1.nLinPos = 0;
//			C1.nRunPos = 0;
//			for(j = 0; j < pMrCode->shCurNum; j++)
//			{
//				if(C1.ucColor != C0.ucColor && C1.nLinPos > C0.nLinPos) break;
//				C1.ucColor ^= 1;
//				C1.nLinPos += pMrCode->curRLBuf[C1.nRunPos];
//				C1.nRunPos ++;
//			}
//			if(C1.nRunPos + 1 < pMrCode->shCurNum){
//				C2.ucColor = C1.ucColor ^ 1;
//				C2.nRunPos = C1.nRunPos + 1;
//				C2.nLinPos = C1.nLinPos + pMrCode->curRLBuf[C1.nRunPos];
//			}
//			else{
//				C2.nLinPos = Max_Fax3_Width;
//				C2.nRunPos = pMrCode->shCurNum;
//			}
//		}
//		memcpy(pMrCode->preRLBuf, pMrCode->curRLBuf, pMrCode->shCurNum * 2);
//		pMrCode->shPreNum = pMrCode->shCurNum;
//	}
//	return 1;
//}
//
////pBuf-原始数据指针 dwBufLen-数据长度  nFlag--0:MH3  1:MH2
//DWORD ConvertMHToMMR(PUCHAR pBuf, DWORD dwBufLen, PTagMRDATA pMr, int nFlag)
//{
//	DATASTRUCT		DtStr;
//	MRCODESTRUCT	DtMrCode;
//	DWORD			dw;
//	//static n = 0;
//	
//	DtStr.dwDataLen	= dwBufLen;
//	DtStr.dwDataPos = 0;
//	DtStr.dwRowCount= 0;
//	DtStr.ucBitPos  = 0;
//	DtStr.ucData	= 0;
//
//	DtMrCode.shHeigh	= 0;
//	DtMrCode.ucBegin	= 0;
//	DtMrCode.shCurNum	= 0;
//	DtMrCode.shPreNum	= 0;
//	DtMrCode.ucWhite	= COLOR_WHITE;
//	DtMrCode.shWidth	= 0;
//	DtMrCode.ucIsFirst	= 1;
//	DtMrCode.preRLBuf[DtMrCode.shPreNum] = 1728;	//默认第一行是白行
//	DtMrCode.shPreNum	= 1;
//	DtMrCode.ucMRFlag	= nFlag; //G4解码中1--MMR编码 0--MR编码 MH解码中1--MH2 0--MH3 
//
//	EncodeMHtoMMR(pBuf, &DtStr, &DtMrCode, pMr);	//把以后的MR编码解出来
//	dw = pMr->pucBuf - pMr->pucNxt + 1;
//	//dw = MRData.pucBuf - MRData.pucNxt + 1;
//	//////////////////////////////////////////////////////////////////////////////////////////
//	DWORD dwWrite;
//	char sz[50];
//	sprintf(sz, "EncodeMRR.MR");
//	HANDLE hFile = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,0,NULL);	
//	WriteFile(hFile, pMr->pucNxt, dw, &dwWrite, NULL);
//	CloseHandle(hFile);
//	/////////////////////////////////////////////////////////////////////////////////////////
//	return	dw;
//}
//
//DWORD ConvertMRToMMR(PUCHAR pBuf, DWORD dwBufLen, PTagMRDATA pMr)
//{
//	DATASTRUCT		DtStr;
//	MRCODESTRUCT	DtMrCode;
//	DWORD			dw;
//	
//	DtStr.dwDataLen	= dwBufLen;
//	DtStr.dwDataPos = 0;
//	DtStr.dwRowCount= 0;
//	DtStr.ucBitPos  = 0;
//	DtStr.ucData	= 0;
//
//	DtMrCode.shHeigh	= 0;
//	DtMrCode.ucBegin	= 0;
//	DtMrCode.shCurNum	= 0;
//	DtMrCode.shPreNum	= 0;
//	DtMrCode.ucWhite	= COLOR_WHITE;
//	DtMrCode.shWidth	= 0;
//	DtMrCode.ucIsFirst	= 1;
//	DtMrCode.preRLBuf[DtMrCode.shPreNum] = 1728;	//默认第一行是白行
//	DtMrCode.shPreNum	= 1;
//
//	EncodeMRtoMMR(pBuf, &DtStr, &DtMrCode, pMr);	//把以后的MR编码解出来
//	dw = pMr->pucBuf - pMr->pucNxt + 1;
//	//dw = MRData.pucBuf - MRData.pucNxt + 1;
//	//////////////////////////////////////////////////////////////////////////////////////////
//	//DWORD dwWrite;
//	//char sz[50];
//	//sprintf(sz, "EncodeMR%d.MR", ++n);
//	//HANDLE hFile = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,0,NULL);	
//	//WriteFile(hFile, pT, dw, &dwWrite, NULL);
//	//CloseHandle(hFile);
//	/////////////////////////////////////////////////////////////////////////////////////////
//	return	dw;
//}
//
//int EcmMRToMMR(PFAX_OP pFaxOp)
//{
//	DWORD		dwFrameSize;
//    PIMAGTAG	pImagTag;	//tiff图形结构
//    PFAX_ECM	pFaxEcm;	//Ecm数据结构
//    DWORD		i, j, dwLen;
//    PUCHAR		pcActivePnt, pcStripBasePnt;
//    PUCHAR		pcPack;
//    DWORD		dwSize, dwByteCnt;
//	HANDLE		hFile;
//	TagMRDATA	mrData;
//
//	hFile		= pFaxOp->fax_handle;
//    pImagTag	= &pFaxOp->ImagTag; //get page info
//    pFaxEcm		= &pFaxOp->EcmTab;  //get ecm info
//
//    pImagTag->dwImagSize = 0;
//    //获取本页数据的总字节数
//    for (i = 0; i < pImagTag->dwStripNum; i++)
//    {
//        if (pImagTag->cStripByteCnttype == 2)		pImagTag->dwImagSize += pImagTag->pwStripByteCnt[i];
//        else if (pImagTag->cStripByteCnttype == 4)	pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[i];
//    }
//    //确定2个缓冲，为数据的HDLC处理做准备
//    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//    dwSize = pImagTag->dwImagSize + 1;  //加保护1字节
//    pcStripBasePnt = (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize); //buf 2
//    if (pcStripBasePnt == NULL) return 0;
//    pcActivePnt = pcStripBasePnt;
//    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//    for (i = 0; i < pImagTag->dwStripNum; i++)
//    {
//        if (pImagTag->cStripByteCnttype == 2)  dwByteCnt = pImagTag->pwStripByteCnt[i];
//        if (pImagTag->cStripByteCnttype == 4)  dwByteCnt = pImagTag->pdwStripByteCnt[i];
//        if (pImagTag->cStripOfftype == 2)   dwFrameSize = pImagTag->pwStripOff[i];
//        if (pImagTag->cStripOfftype == 4)   dwFrameSize = pImagTag->pdwStripOff[i];
//        SetFilePointer(hFile, dwFrameSize, NULL, FILE_BEGIN);
//        ReadFile(hFile, pcActivePnt, dwByteCnt, &dwLen, NULL); //original data saved in pcStripBasePnt
//        dwByteCnt = dwLen;
//        if (pImagTag->wFillOrder == 1) reserve((PUCHAR)pcActivePnt, dwByteCnt);
//        pcActivePnt += dwByteCnt;
//    }  //get original data to pcActivePnt buf
//	////以上代码实现了从tiff里把MH数据读到pcActivePnt缓冲，下面进行MMR的转换
//	mrData.pucBuf	= (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize+2048);
//	if(mrData.pucBuf == NULL)	return 0;	//内存分配失败
//	mrData.pucNxt	= mrData.pucBuf;
//	mrData.dwSize	= dwSize + 2048;
//	mrData.dwRow	= 0;
//	mrData.ucBit	= 0;
//	mrData.pucBuf[0]= 0;	//第一个字节需要清0
//	
//	ConvertMRToMMR(pcStripBasePnt, pImagTag->dwImagSize, &mrData);	//将原数据进行编码转换1--MH2
//
//	pcStripBasePnt	= (PUCHAR)GlobalFree((HGLOBAL)pcStripBasePnt);
//	pcStripBasePnt	= mrData.pucNxt;
//	pcActivePnt		= mrData.pucBuf;
//	pcActivePnt++;
//    *pcActivePnt++ = (char)0x00;
//    *pcActivePnt++ = (char)0x08;
//    *pcActivePnt++ = (char)0x80;	//MMR编码只需要2个eol
//    pImagTag->dwImagSize = pcActivePnt - pcStripBasePnt + 3;
//
//
//    //把原始数据存放在pcActivePnt---pcStripBasePnt上,其中pcActivePnt是前进的
//    if (pFaxEcm->nEcmPackSize == 256)  dwFrameSize = 256; //FrameSize 256 bytes
//    else if (pFaxEcm->nEcmPackSize == 64) dwFrameSize = 64; //FrameSize 64 bytes
//    else return 0;  //流程出错
//
//    j = dwFrameSize - (pImagTag->dwImagSize % dwFrameSize);   //把未满一帧的数据补满一帧大小
//
//    memset(pcActivePnt, 0, j);
//
//    pcActivePnt += j;
//
//    pImagTag->dwImagSize += j;
//
//    dwLen = pImagTag->dwImagSize / dwFrameSize;      //calculate Frame Size;
//
//    if ((pImagTag->dwImagSize % dwFrameSize) != 0) dwLen++;
//
//    pFaxEcm->nBlockNO   = 0;
//
//    pFaxEcm->nFrameNO = 0;
//
//    pFaxEcm->nRSMaxBlock = dwLen / 256;
//
//    if ((dwLen % 256) != 0) pFaxEcm->nRSMaxBlock++;
//
//    pFaxEcm->nRSMaxFrame = dwLen;
//
//    if (dwLen > 256) pFaxEcm->nFrameNO = 256;
//    else   pFaxEcm->nFrameNO = pFaxEcm->nRSMaxFrame;
//
//    pcPack = (PUCHAR)pcStripBasePnt;
//
//    if (pFaxEcm->nRSMaxBlock > 1)
//    {
//        pFaxEcm->ucPartialFlag = For_Partial;
//
//        for (i = 0; i < (DWORD)pFaxEcm->nRSMaxBlock; i++)
//        {
//            pFaxEcm->ppSendBuf[i] = pcPack;
//            pcPack += dwFrameSize * 256;
//        }
//
//        pFaxEcm->ppSendBuf[i] = (PUCHAR)pcActivePnt;
//    }
//    else
//    {
//        pFaxEcm->ucPartialFlag = For_Page;
//        pFaxEcm->ppSendBuf[0] = (PUCHAR)pcStripBasePnt;
//        pFaxEcm->ppSendBuf[1] = (PUCHAR)pcActivePnt;
//    }
//
//    pImagTag->dwImagSize = pFaxEcm->ppSendBuf[1] - pFaxEcm->ppSendBuf[0];
//
//    pFaxEcm->nErrFrame  = 0;  //设定错误帧为0
//
//    EcmMoveSendData(pFaxOp);
//	return 1;
//}
//
////MH原始数据-->MMR编码，并进行发布处理//nFlag = 0:Mh3 =1:Mh2
//int EcmMHToMMR(PFAX_OP pFaxOp)
//{
//    DWORD		dwFrameSize;
//    PIMAGTAG	pImagTag;	//tiff图形结构
//    PFAX_ECM	pFaxEcm;	//Ecm数据结构
//    DWORD		i, j, dwLen;
//    PUCHAR		pcActivePnt, pcStripBasePnt;
//    PUCHAR		pcPack;
//    DWORD		dwSize, dwByteCnt;
//	HANDLE		hFile;
//	TagMRDATA	mrData;
//
//	hFile		= pFaxOp->fax_handle;
//    pImagTag	= &pFaxOp->ImagTag; //get page info
//    pFaxEcm		= &pFaxOp->EcmTab;  //get ecm info
//
//    pImagTag->dwImagSize = 0;
//    //获取本页数据的总字节数
//    for (i = 0; i < pImagTag->dwStripNum; i++)
//    {
//        if (pImagTag->cStripByteCnttype == 2)		pImagTag->dwImagSize += pImagTag->pwStripByteCnt[i];
//        else if (pImagTag->cStripByteCnttype == 4)	pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[i];
//    }
//    //确定2个缓冲，为数据的HDLC处理做准备
//    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//    dwSize = pImagTag->dwImagSize + 1;  //加保护1字节
//    pcStripBasePnt = (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize); //buf 2
//    if (pcStripBasePnt == NULL) return 0;
//    pcActivePnt = pcStripBasePnt;
//    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//    for (i = 0; i < pImagTag->dwStripNum; i++)
//    {
//        if (pImagTag->cStripByteCnttype == 2)  dwByteCnt = pImagTag->pwStripByteCnt[i];
//        if (pImagTag->cStripByteCnttype == 4)  dwByteCnt = pImagTag->pdwStripByteCnt[i];
//        if (pImagTag->cStripOfftype == 2)   dwFrameSize = pImagTag->pwStripOff[i];
//        if (pImagTag->cStripOfftype == 4)   dwFrameSize = pImagTag->pdwStripOff[i];
//        SetFilePointer(hFile, dwFrameSize, NULL, FILE_BEGIN);
//        ReadFile(hFile, pcActivePnt, dwByteCnt, &dwLen, NULL); //original data saved in pcStripBasePnt
//        dwByteCnt = dwLen;
//        if (pImagTag->wFillOrder == 1) reserve((PUCHAR)pcActivePnt, dwByteCnt);
//        pcActivePnt += dwByteCnt;
//    }  //get original data to pcActivePnt buf
//	////以上代码实现了从tiff里把MH数据读到pcActivePnt缓冲，下面进行MMR的转换
//	mrData.pucBuf	= (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize+2048);
//	if(mrData.pucBuf == NULL)	return 0;	//内存分配失败
//	mrData.pucNxt	= mrData.pucBuf;
//	mrData.dwSize	= dwSize + 2048;
//	mrData.dwRow	= 0;
//	mrData.ucBit	= 0;
//	mrData.pucBuf[0]= 0;	//第一个字节需要清0
//	if(pFaxOp->ImagTag.wCompress == 2)
//		ConvertMHToMMR(pcStripBasePnt, pImagTag->dwImagSize, &mrData, 1);	//将原数据进行编码转换1--MH2
//	else 
//		ConvertMHToMMR(pcStripBasePnt, pImagTag->dwImagSize, &mrData, 0);	//将原数据进行编码转换0--MH3
//	pcStripBasePnt	= (PUCHAR)GlobalFree((HGLOBAL)pcStripBasePnt);
//	pcStripBasePnt	= mrData.pucNxt;
//	pcActivePnt		= mrData.pucBuf;
//	pcActivePnt++;
//    *pcActivePnt++ = (char)0x00;
//    *pcActivePnt++ = (char)0x08;
//    *pcActivePnt++ = (char)0x80;	//MMR编码只需要2个eol
//    pImagTag->dwImagSize = pcActivePnt - pcStripBasePnt + 3;
//
//
//    //把原始数据存放在pcActivePnt---pcStripBasePnt上,其中pcActivePnt是前进的
//    if (pFaxEcm->nEcmPackSize == 256)  dwFrameSize = 256; //FrameSize 256 bytes
//    else if (pFaxEcm->nEcmPackSize == 64) dwFrameSize = 64; //FrameSize 64 bytes
//    else return 0;  //流程出错
//
//    j = dwFrameSize - (pImagTag->dwImagSize % dwFrameSize);   //把未满一帧的数据补满一帧大小
//
//    memset(pcActivePnt, 0, j);
//
//    pcActivePnt += j;
//
//    pImagTag->dwImagSize += j;
//
//    dwLen = pImagTag->dwImagSize / dwFrameSize;      //calculate Frame Size;
//
//    if ((pImagTag->dwImagSize % dwFrameSize) != 0) dwLen++;
//
//    pFaxEcm->nBlockNO   = 0;
//
//    pFaxEcm->nFrameNO = 0;
//
//    pFaxEcm->nRSMaxBlock = dwLen / 256;
//
//    if ((dwLen % 256) != 0) pFaxEcm->nRSMaxBlock++;
//
//    pFaxEcm->nRSMaxFrame = dwLen;
//
//    if (dwLen > 256) pFaxEcm->nFrameNO = 256;
//    else   pFaxEcm->nFrameNO = pFaxEcm->nRSMaxFrame;
//
//    pcPack = (PUCHAR)pcStripBasePnt;
//
//    if (pFaxEcm->nRSMaxBlock > 1)
//    {
//        pFaxEcm->ucPartialFlag = For_Partial;
//
//        for (i = 0; i < (DWORD)pFaxEcm->nRSMaxBlock; i++)
//        {
//            pFaxEcm->ppSendBuf[i] = pcPack;
//            pcPack += dwFrameSize * 256;
//        }
//
//        pFaxEcm->ppSendBuf[i] = (PUCHAR)pcActivePnt;
//    }
//    else
//    {
//        pFaxEcm->ucPartialFlag = For_Page;
//        pFaxEcm->ppSendBuf[0] = (PUCHAR)pcStripBasePnt;
//        pFaxEcm->ppSendBuf[1] = (PUCHAR)pcActivePnt;
//    }
//
//    pImagTag->dwImagSize = pFaxEcm->ppSendBuf[1] - pFaxEcm->ppSendBuf[0];
//
//    pFaxEcm->nErrFrame  = 0;  //设定错误帧为0
//
//    EcmMoveSendData(pFaxOp);
//	return 1;
//}

//+++start+++ added by netwolf for 剩余的编码转换,2010.11.23
//从文件数据获取真正的文件类型
int	GetG3FileType(PUCHAR puc,DWORD dwDataLen,int nType)
{
	short runlen;
	UCHAR ucCurPtr = 1;
	MRCODESTRUCT MrCode;
	PMRCODESTRUCT pMR = &MrCode;
	DATASTRUCT DtCode;
	PDATASTRUCT pDt = &DtCode;

	//非G3，不需分辨
	if(nType != MH_CODE && nType != MH0_CODE		//G3 1D
		&& nType != MR_CODE && nType != MR0_CODE)	//G3 2D
		return nType;

	pMR->shCurNum	= 0;
	pMR->shWidth	= 0;
	pMR->ucWhite	= COLOR_WHITE;
	pMR->ucPrePtr = 0;
	DtCode.dwDataLen	= dwDataLen;
	DtCode.dwDataPos = 0;
	DtCode.dwRowCount= 0;
	DtCode.ucBitPos  = 0;
	DtCode.ucData	= 0;
	while(pDt->dwDataPos < pDt->dwDataLen)
	{
		if(pMR->ucWhite)
		{
			runlen			= decode_white_run(puc, pDt);
			pMR->ucWhite	= COLOR_BLACK;
		}
		else
		{
			runlen			= decode_black_run(puc, pDt);
			pMR->ucWhite	= COLOR_WHITE;
		}
		pMR->RLBuf[ucCurPtr][pMR->shCurNum] = runlen;
		pMR->shCurNum++;
		if(pMR->shCurNum > 1780) pMR->shCurNum = 1780;

		if(runlen == EOL_CODE)//行结束
		{
			if(nType == MH_CODE || nType == MH0_CODE) return MH_CODE;
			if(nType == MR_CODE || nType == MR0_CODE) return MR_CODE;
		}
		else
		{
			pMR->shWidth += runlen;
		}
		if((pMR->shWidth > Max_Fax3_Width && pMR->wB4Flag == 0) || 
			(pMR->shWidth > Max_Fax3_B4_Width && pMR->wB4Flag == 1))
		{
			if(nType == MH_CODE || nType == MH0_CODE) return MH0_CODE;
			if(nType == MR_CODE || nType == MR0_CODE) return MR0_CODE;
		}
	}
	return UNKNOWN_CODE;
}
DWORD EncodeScanLinetoMR(PMRCODESTRUCT pMrCode, PTagMRDATA pMr)
{
	int	n, j;
	MRLINPOS C0, C1, C2, R1, R2;
	MRLINPOS X0,X1;
	UCHAR ucCurPtr = pMrCode->ucPrePtr ^ 1;
	X0.nLinPos = 0;
	X0.nRunPos = 0;
	X0.ucColor = COLOR_WHITE;

	X1.nLinPos = 0;
	X1.nRunPos = 0;
	X1.ucColor = COLOR_WHITE;
	
	C0.ucColor = COLOR_BLACK;
	C0.nLinPos = -1;
	C0.nRunPos = -1;
	C1.ucColor = COLOR_WHITE;
	C1.nLinPos = 0;
	C1.nRunPos = 0;
	C2.ucColor = COLOR_WHITE;
	C2.nLinPos = 0;
	C2.nRunPos = 0;

	R1.ucColor = COLOR_WHITE;
	R1.nLinPos = 0;
	R1.nRunPos = 0;
	R2.ucColor = COLOR_WHITE;
	R2.nLinPos = 0;
	R2.nRunPos = 0;
	//R1.color  = WHITE;	R1.linPos = 0;	R1.runPos = 0;

	C0.ucColor = COLOR_WHITE;
	C0.nLinPos = 0;
	C0.nRunPos = 0;
	C1.ucColor = COLOR_BLACK;
	C1.nLinPos = pMrCode->RLBuf[ucCurPtr][0];
	C1.nRunPos = 1;

	if(C1.nRunPos + 1 < pMrCode->shCurNum)
	{
		C2.nRunPos = 2;
		C2.nLinPos = C1.nLinPos + pMrCode->RLBuf[ucCurPtr][1];
		C2.ucColor = COLOR_WHITE;
	}
	else{
		C2.nRunPos = pMrCode->shCurNum;
		//C2.nLinPos = Max_Fax3_Width;
		C2.nLinPos = pMrCode->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
		C2.ucColor = COLOR_WHITE;
	}
	R1.nRunPos = 1;
	R1.nLinPos = pMrCode->RLBuf[pMrCode->ucPrePtr][0];
	R1.ucColor = COLOR_BLACK;
	if(pMrCode->shPreNum == 0)
	{
		R1.nLinPos = pMrCode->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
	}

	if(R1.nRunPos + 1 < pMrCode->shPreNum)
	{		
		R2.nRunPos = 2;
		R2.nLinPos = R1.nLinPos + pMrCode->RLBuf[pMrCode->ucPrePtr][1];
		R2.ucColor = COLOR_BLACK;
	}
	else{
		//R2.nLinPos = Max_Fax3_Width;
		R2.nLinPos = pMrCode->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
		R2.ucColor = COLOR_WHITE;
		R2.nRunPos = pMrCode->shPreNum;
	}
		
	if(pMrCode->shCurNum == 0)	return 1;

	//对curRL进行MR编码
	while(1)
	{
		if(R2.nLinPos >= C1.nLinPos){
			n = R1.nLinPos - C1.nLinPos;
			if (-3 <= n  &&  n <= 3){
				/* Vertical mode */
				PutFax3Code(pMr, MR_Codes[n+3].code, MR_Codes[n+3].length);
				C0.nLinPos = C1.nLinPos; 
				C0.ucColor = C1.ucColor;
				C0.nRunPos = C1.nRunPos;
			}
			else{
				/* Horizontal mode */
				PutFax3Code(pMr, MR_Codes[HORIZONTAL_MODE].code, MR_Codes[HORIZONTAL_MODE].length);
				if(C0.ucColor == COLOR_WHITE){
					PutFax3Span(pMr, 0, C1.nLinPos - C0.nLinPos);
					PutFax3Span(pMr, 1, C2.nLinPos - C1.nLinPos);
				}else{
					PutFax3Span(pMr, 1, C1.nLinPos - C0.nLinPos);
					PutFax3Span(pMr, 0, C2.nLinPos - C1.nLinPos);
				}
				C0.nLinPos = C2.nLinPos;
				C0.ucColor = C2.ucColor;
			}
		}
		else{
			/* Pass mode */
			PutFax3Code(pMr, MR_Codes[PASS_MODE].code, MR_Codes[PASS_MODE].length);
			C0.nLinPos = R2.nLinPos;			
		}

		if((C0.nLinPos == Max_Fax3_Width && pMrCode->wB4Flag==0) || (C0.nLinPos == Max_Fax3_B4_Width && pMrCode->wB4Flag))	break;

		//+++start+++ changed by netwolf for 提高MR编码效率，2010.11.30
		if((X0.nLinPos > C0.nLinPos) && (X0.ucColor != C0.ucColor))
		{
		}
		else
		{
			if( X0.nRunPos > 1 
				&& X0.nLinPos > C0.nLinPos + pMrCode->RLBuf[pMrCode->ucPrePtr][X0.nRunPos-1]
				&& X0.ucColor == C0.ucColor)
			{
				X0.nLinPos -= pMrCode->RLBuf[pMrCode->ucPrePtr][X0.nRunPos-1];
				X0.nRunPos--;
				X0.ucColor ^= 1;
			}
 			else 
			{
				for(j = X0.nRunPos; j < pMrCode->shPreNum; j++){
					if(X0.ucColor != C0.ucColor && X0.nLinPos > C0.nLinPos)	break;
					X0.ucColor ^= 1;
					X0.nLinPos += pMrCode->RLBuf[pMrCode->ucPrePtr][X0.nRunPos];
					X0.nRunPos++;
				}				
			}
 		}
		R1.nLinPos = X0.nLinPos;
		R1.nRunPos = X0.nRunPos;
		R1.ucColor = X0.ucColor;

//		R1.ucColor = COLOR_WHITE;
//		R1.nLinPos = 0;
// 		R1.nRunPos = 0;
//		for(j = 0; j < pMrCode->shPreNum; j++){
//			if(R1.ucColor != C0.ucColor && R1.nLinPos > C0.nLinPos)	break;
//			R1.ucColor ^= 1;
//			R1.nLinPos += pMrCode->RLBuf[pMrCode->ucPrePtr][R1.nRunPos];
//			R1.nRunPos++;
// 		}
		//+++ end +++ changed by netwolf for 提高MR编码效率，2010.11.30

		if(R1.nRunPos +1 < pMrCode->shPreNum){
			R2.ucColor = R1.ucColor ^ 1;
			R2.nRunPos = R1.nRunPos + 1;
			R2.nLinPos = R1.nLinPos + pMrCode->RLBuf[pMrCode->ucPrePtr][R1.nRunPos];
		}
		else{
			//R2.nLinPos = Max_Fax3_Width;
			R2.nLinPos = pMrCode->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
			R2.nRunPos = pMrCode->shPreNum;
		}
		
		//+++start+++ changed by netwolf for 提高MR编码效率，2010.11.30		
		if((X1.nLinPos > C0.nLinPos) && (X1.ucColor != C0.ucColor))
		{
		}
		else
		{
			if( X1.nRunPos > 1 
				&& X1.nLinPos > X1.nLinPos + pMrCode->RLBuf[ucCurPtr][X1.nRunPos-1]
				&& X1.ucColor == X1.ucColor)
			{
				X1.nLinPos -= pMrCode->RLBuf[ucCurPtr][X1.nRunPos - 1];
				X1.nRunPos--;
				X1.ucColor ^= 1;
			}
 			else 
			{
				for(j = X1.nRunPos; j < pMrCode->shCurNum; j++){
					if(X1.ucColor != C0.ucColor && X1.nLinPos > C0.nLinPos)	break;
					X1.ucColor ^= 1;
					X1.nLinPos += pMrCode->RLBuf[ucCurPtr][X1.nRunPos];
					X1.nRunPos++;
				}				
			}
 		}	
		C1.nLinPos = X1.nLinPos;
		C1.nRunPos = X1.nRunPos;
 		C1.ucColor = X1.ucColor;
		
//		C1.ucColor = COLOR_WHITE;
//		C1.nLinPos = 0;
//		C1.nRunPos = 0;
//		for(j = 0; j < pMrCode->shCurNum; j++)
//		{
//			if(C1.ucColor != C0.ucColor && C1.nLinPos > C0.nLinPos) break;
//			C1.ucColor ^= 1;
//			C1.nLinPos += pMrCode->RLBuf[ucCurPtr][C1.nRunPos];
//			C1.nRunPos ++;
// 		}

		//+++ end +++ changed by netwolf for 提高MR编码效率，2010.11.30
		
		if(C1.nRunPos + 1 < pMrCode->shCurNum){
			C2.ucColor = C1.ucColor ^ 1;
			C2.nRunPos = C1.nRunPos + 1;
			C2.nLinPos = C1.nLinPos + pMrCode->RLBuf[ucCurPtr][C1.nRunPos];
		}
		else{
			//C2.nLinPos = Max_Fax3_Width;
			C2.nLinPos = pMrCode->wB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;
			C2.nRunPos = pMrCode->shCurNum;
		}
	}

	return 1;
}
DWORD EncodeScanLinetoMH(PMRCODESTRUCT pMrCode, PTagMRDATA pMr,BOOL bWithEol)
{
	UCHAR ucColor = 0;
	UCHAR ucCurPtr = pMrCode->ucPrePtr ^ 1;
	int i;
	for(i = 0; i < pMrCode->shCurNum; i++)
	{
		//不插EOL,MH2
		if(!bWithEol && pMrCode->RLBuf[ucCurPtr][i] == EOL_CODE) return 1;
		if(i != 0 && pMrCode->RLBuf[ucCurPtr][i] == 0) continue ;
		PutFax3Span(pMr, ucColor, pMrCode->RLBuf[ucCurPtr][i]);
		ucColor ^= 1;
	}

	if(bWithEol && pMrCode->RLBuf[ucCurPtr][pMrCode->shCurNum -1] != EOL_CODE)
		PutFax3Span(pMr,0,EOL_CODE);

	return 1;
}

//本函数只实现tiff数据的各种转换，转换完成后，数据依然保存在源数据缓存内，返回目标数据长度
//参数：源数据缓存的指针，源数据长度，源数据类型，目标数据类型，精细，规格
//返回：转换完成后的缓冲长度，0表示转换失败
DWORD TiffConvert(PUCHAR * puBuf, DWORD dwSrcLen, int nSrcType, int nDstType, BOOL bIsFile, WORD bB4Flag)
{
	DWORD		dwLen, dw;
	TagMRDATA	mrData;
	PUCHAR		puPnt;
	PUCHAR      puSrcBuf;
	
	puSrcBuf = *puBuf;
	dwLen = dwSrcLen * 4 + 32768;
	mrData.pucBuf	= (PUCHAR)GlobalAlloc(GMEM_FIXED, dwLen);
	if(mrData.pucBuf == NULL)	return 0;	//内存分配失败
	mrData.pucNxt	= mrData.pucBuf;
	mrData.dwSize	= dwLen;
	mrData.dwRow	= 0;
	mrData.ucBit	= 0;
	mrData.pucBuf[0]= 0;	//第一个字节需要清0
		
	dw = ConvertFactory(puSrcBuf, dwSrcLen, &mrData,nSrcType,nDstType,bIsFile, bB4Flag);
	if(dw == 0)
	{
		puPnt = (PUCHAR)GlobalFree((HGLOBAL) mrData.pucNxt);
		return 0; //转化失败，数据不做变动
	}
	puSrcBuf	= (PUCHAR)GlobalFree((HGLOBAL)puSrcBuf);
	puSrcBuf	= mrData.pucNxt;
	puPnt		= mrData.pucBuf;
	puPnt++;
	dw = puPnt - puSrcBuf;
	*puBuf = puSrcBuf;
	return dw;
}


//转换文件数据
//pBuf-原始数据指针 dwBufLen-数据长度  nSrcType-源数据类型 nDstType-目的数据类型
//nSrcType/nDstType: 0:MH3 1:MR 2:MMR 3:MH2
//bIsFine: 是否精细模式
DWORD ConvertFactory(PUCHAR pBuf, DWORD dwBufLen, PTagMRDATA pMr, int nSrcType, int nDstType, BOOL bIsFine, WORD bB4Flag)
{
	DATASTRUCT		DtStr;
	MRCODESTRUCT	DtMrCode;	//用来存放解码出来的扫描线
	MRCODESTRUCT	DtDstMr;	//用来存放用于编码的扫描线
	DWORD			dw;
	UCHAR			ucColor = 0;
	UCHAR			ucKFactor = 0;
	int				nRtn;

	//两个文件类型是一样的就没什么好转换的了
	if(nSrcType == nDstType) 
	{
		memcpy(pMr->pucBuf,pBuf,dwBufLen);
		pMr->pucBuf += dwBufLen;
		return 1;
	}
	
	
	pMr->nLen = 0;
	
	DtStr.dwDataLen	= dwBufLen;
	DtStr.dwDataPos = 0;
	DtStr.dwRowCount= 0;
	DtStr.ucBitPos  = 0;
	DtStr.ucData	= 0;

	DtMrCode.wB4Flag    = bB4Flag;
	DtMrCode.shHeigh	= 0;
	DtMrCode.ucBegin	= 0;
	DtMrCode.shCurNum	= 0;
	DtMrCode.shPreNum	= 0;
	DtMrCode.ucWhite	= COLOR_WHITE;
	DtMrCode.shWidth	= 0;
	DtMrCode.ucIsFirst	= 0;
	//DtMrCode.RLBuf[0][0] = 1728;	//默认第一行是白行
	DtMrCode.RLBuf[0][0] = bB4Flag ? Max_Fax3_B4_Width : Max_Fax3_Width;	//默认第一行是白行
	DtMrCode.shPreNum	= 1;
	
	DtMrCode.ucMRFlag	= nSrcType;
	DtMrCode.shCurNum = 0;
	DtMrCode.ucIsFirst = 0;
	DtMrCode.ucPrePtr = 0;
	memset(&DtMrCode.RLBuf[1], 0, 3560);
	
	memcpy(&DtDstMr,&DtMrCode,sizeof(DtDstMr));
	DtDstMr.ucMRFlag = nDstType;
	DtDstMr.wB4Flag  = bB4Flag;
	//如果是MR编码，则先写入一个标记位
	if(nDstType == MR_CODE)
	{
		//按照《串行通信》p299 11.12.4.2,EOL也可以理解成BOL，一行的开始
		//这样来标记MR文件的下面一行是1D还是2D就更合逻辑了
		PutFax3Span(pMr,0,EOL_CODE);
 		PutFax3Code(pMr,1,1);
		DtDstMr.ucIsFirst = 1;
		if(!bIsFine)
			DtDstMr.ucKFactor = 4;	//初始化K因子
		else
			DtDstMr.ucKFactor = 8;	//初始化K因子
	}

	while(DtStr.dwDataPos < DtStr.dwDataLen)
	{
		pMr->nLen++;

		if(pMr->nLen == 108)
			pMr->nLen = 108;
		//////////////////////////////////////////////////////////////////////////
		//获取一条扫描线
		//////////////////////////////////////////////////////////////////////////		
		if(nSrcType == MH_CODE || nSrcType == MH2_CODE || nSrcType == MH0_CODE)
		{//MH
			GetMHCodeLineInfo(pBuf,&DtStr,&DtMrCode);
		}
		else if(nSrcType == MR_CODE || nSrcType == MR0_CODE)
		{//MR
			if(DtMrCode.ucIsFirst)
			{
				nRtn = GetMHCodeLineInfo(pBuf,&DtStr,&DtMrCode);
				DtMrCode.ucIsFirst = next_bit(pBuf,&DtStr);
			}
			else
			{
				nRtn = decode_MRnext(pBuf,&DtStr,&DtMrCode);
			}

			if(nRtn == 4)	//表示之前解码的数据不正确，会影响到后续的编码，需要重新定位MH编码
			{
//				GetNextMHLine(pBuf,&DtStr,&DtMrCode);
				if(DtMrCode.ucIsFirst)
				{
				//	nRtn = GetMHCodeLineInfo(pBuf,&DtStr,&DtMrCode);
				//	DtMrCode.ucIsFirst = next_bit(pBuf,&DtStr);
				}			  
			}
		}
		else if(nSrcType == MMR_CODE)
		{//MMR
			decode_MRnext(pBuf,&DtStr,&DtMrCode);
		}
		else
		{//是不是还有其他，如BMP这些

		}
		
		memcpy(DtDstMr.RLBuf[DtDstMr.ucPrePtr ^ 1],DtMrCode.RLBuf[DtMrCode.ucPrePtr],DtMrCode.shCurNum * 2);
		DtDstMr.shCurNum = DtMrCode.shCurNum;

		//////////////////////////////////////////////////////////////////////////
		//将扫描线按要求编码
		//////////////////////////////////////////////////////////////////////////
		if(nDstType == MH2_CODE)
		{//MH2:不插入EOL，这个在发送阶段应该是用不到的
		 //可能在文件转换时会有需要
			EncodeScanLinetoMH(&DtDstMr,pMr,FALSE);
		}
		else if(nDstType == MH_CODE)
		{//MH3
			EncodeScanLinetoMH(&DtDstMr,pMr,TRUE);
		}
		else if(nDstType == MR_CODE)
		{//如果是MR，则需要考虑EOL、标志位 and K 因子
			while(DtDstMr.shCurNum > 0 && DtDstMr.RLBuf[DtDstMr.ucPrePtr^1][DtDstMr.shCurNum - 1] == EOL_CODE)
				DtDstMr.shCurNum--;			
			if(DtDstMr.ucIsFirst == 1)
			{
				EncodeScanLinetoMH(&DtDstMr,pMr,TRUE);
				ucKFactor = 0;
				DtDstMr.ucIsFirst = 0;
				//下一行是2D的
				PutFax3Code(pMr,0,1);
			}
			else
			{
				//while(DtDstMr.shCurNum > 0 && DtDstMr.RLBuf[DtDstMr.ucPrePtr^1][DtDstMr.shCurNum - 1] == EOL_CODE)
				//	DtDstMr.shCurNum--;
				EncodeScanLinetoMR(&DtDstMr, pMr);	//将MH压缩成MR
			
				ucKFactor++;
				if(ucKFactor >= DtDstMr.ucKFactor)
				{
					DtDstMr.ucIsFirst = 1;
					PutFax3Span(pMr,0,EOL_CODE);
					//下一行是1D的
					PutFax3Code(pMr,1,1);
				}
				else
				{
					PutFax3Span(pMr,0,EOL_CODE);
					//下一行是2D的
					PutFax3Code(pMr,0,1);
				}			
			}
		}
		else if(nDstType == MMR_CODE)
		{//MMR
			while(DtDstMr.shCurNum > 0 && DtDstMr.RLBuf[DtDstMr.ucPrePtr^1][DtDstMr.shCurNum - 1] == EOL_CODE)
				DtDstMr.shCurNum--;

			EncodeScanLinetoMR(&DtDstMr, pMr);	//将MH压缩成MR
		}
		else
		{//比如BMP? 不会用于发送的
		}

		DtDstMr.ucPrePtr ^= 1;
		DtDstMr.shPreNum = DtDstMr.shCurNum;
	
	}
	
	dw = pMr->pucBuf - pMr->pucNxt + 1;

	//////////////////////////////////////////////////////////////////////////////////////////
	/*DWORD dwWrite;
	char sz[50];
	sprintf(sz, "Encode%dTo%d.data",nSrcType,nDstType);
	HANDLE hFile = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,0,NULL);	
	WriteFile(hFile, pMr->pucNxt, dw, &dwWrite, NULL);
 	CloseHandle(hFile);
	*/////////////////////////////////////////////////////////////////////////////////////////
	return	dw;
}

int EcmConvertTif(PFAX_OP pFaxOp,int nSrcType,int nDstType)
{
	DWORD		dwFrameSize;
    PIMAGTAG	pImagTag;	//tiff图形结构
    PFAX_ECM	pFaxEcm;	//Ecm数据结构
    DWORD		i, j, dwLen;
    PUCHAR		pcActivePnt, pcStripBasePnt;
    PUCHAR		pcPack;
    DWORD		dwSize, dwByteCnt;
	HANDLE		hFile;
	TagMRDATA	mrData;

	DWORD dwCurTime = GetTickCount();

	hFile		= pFaxOp->fax_handle;
    pImagTag	= &pFaxOp->ImagTag; //get page info
    pFaxEcm		= &pFaxOp->EcmTab;  //get ecm info

    pImagTag->dwImagSize = 0;
    //获取本页数据的总字节数
    for (i = 0; i < pImagTag->dwStripNum; i++)
    {
        if (pImagTag->cStripByteCnttype == 2)		pImagTag->dwImagSize += pImagTag->pwStripByteCnt[i];
        else if (pImagTag->cStripByteCnttype == 4)	pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[i];
    }
    //确定2个缓冲，为数据的HDLC处理做准备
    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    dwSize = pImagTag->dwImagSize + 1024;  //加保护1字节
    pcStripBasePnt = (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize); //buf 2
    if (pcStripBasePnt == NULL) return 0;
    pcActivePnt = pcStripBasePnt;
    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    for (i = 0; i < pImagTag->dwStripNum; i++)
    {
        if (pImagTag->cStripByteCnttype == 2)  dwByteCnt = pImagTag->pwStripByteCnt[i];
        if (pImagTag->cStripByteCnttype == 4)  dwByteCnt = pImagTag->pdwStripByteCnt[i];
        if (pImagTag->cStripOfftype == 2)   dwFrameSize = pImagTag->pwStripOff[i];
        if (pImagTag->cStripOfftype == 4)   dwFrameSize = pImagTag->pdwStripOff[i];
        SetFilePointer(hFile, dwFrameSize, NULL, FILE_BEGIN);
        ReadFile(hFile, pcActivePnt, dwByteCnt, &dwLen, NULL); //original data saved in pcStripBasePnt
        dwByteCnt = dwLen;
        if (pImagTag->wFillOrder == 1) reserve((PUCHAR)pcActivePnt, dwByteCnt);
        pcActivePnt += dwByteCnt;
    }  //get original data to pcActivePnt buf

	//从文件数据判断文件类型
	nSrcType = GetG3FileType(pcStripBasePnt,pImagTag->dwImagSize,nSrcType);
	if(nSrcType != nDstType && nSrcType != UNKNOWN_CODE)
	{
		//需要分配多大的内存还是个大问题
//		if(nSrcType == MMR_CODE)
//			dwSize = dwSize * 4 + 32768;
//		else if(nSrcType == MR_CODE && (nDstType == MH_CODE || nDstType == MH2_CODE))
//			dwSize = dwSize* 4 + 32768;
//		else
// 			dwSize += 10240;
		dwSize = dwSize* 4 + 32768;
		mrData.pucBuf	= (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize);
		if(mrData.pucBuf == NULL)	return 0;	//内存分配失败
		mrData.pucNxt	= mrData.pucBuf;
		mrData.dwSize	= dwSize;
		mrData.dwRow	= 0;
		mrData.ucBit	= 0;
		mrData.pucBuf[0]= 0;	//第一个字节需要清0
		
		ConvertFactory(pcStripBasePnt, pImagTag->dwImagSize, &mrData,nSrcType,nDstType,pFaxOp->is_fine,pFaxOp->wB4Flag);

		pcStripBasePnt	= (PUCHAR)GlobalFree((HGLOBAL)pcStripBasePnt);
		pcStripBasePnt	= mrData.pucNxt;
		pcActivePnt		= mrData.pucBuf;
		pcActivePnt++;
	}

	if(nDstType == MMR_CODE)
	{//MMR编码只需要2个eol
		*pcActivePnt++ = (char)0x00;
		*pcActivePnt++ = (char)0x08;
		*pcActivePnt++ = (char)0x80;
		pImagTag->dwImagSize = pcActivePnt - pcStripBasePnt + 3;
	}
	else
	{
		*pcActivePnt++ = (char)0x00;

		*pcActivePnt++ = (char)0x08;

		*pcActivePnt++ = (char)0x80;

		*pcActivePnt++ = (char)0x00;

		*pcActivePnt++ = (char)0x08;

		*pcActivePnt++ = (char)0x80;

		*pcActivePnt++ = (char)0x00;

		*pcActivePnt++ = (char)0x08;

		*pcActivePnt++ = (char)0x80; //add page end flag

		pImagTag->dwImagSize = pcActivePnt - pcStripBasePnt + 9;
	}

	DebugMsg("EcmConvertTif %d to %d ImgSize = %d,cost time = %d",nSrcType,nDstType,pImagTag->dwImagSize,GetTickCount() - dwCurTime);

    //把原始数据存放在pcActivePnt---pcStripBasePnt上,其中pcActivePnt是前进的
    if (pFaxEcm->nEcmPackSize == 256)  dwFrameSize = 256; //FrameSize 256 bytes
    else if (pFaxEcm->nEcmPackSize == 64) dwFrameSize = 64; //FrameSize 64 bytes
    else return 0;  //流程出错

    j = dwFrameSize - (pImagTag->dwImagSize % dwFrameSize);   //把未满一帧的数据补满一帧大小

    memset(pcActivePnt, 0, j);

    pcActivePnt += j;

    pImagTag->dwImagSize += j;
	
    dwLen = pImagTag->dwImagSize / dwFrameSize;      //calculate Frame Size;

    if ((pImagTag->dwImagSize % dwFrameSize) != 0) dwLen++;

    pFaxEcm->nBlockNO   = 0;

    pFaxEcm->nFrameNO = 0;

    pFaxEcm->nRSMaxBlock = dwLen / 256;

    if ((dwLen % 256) != 0) pFaxEcm->nRSMaxBlock++;

    pFaxEcm->nRSMaxFrame = dwLen;

    if (dwLen > 256) pFaxEcm->nFrameNO = 256;
    else   pFaxEcm->nFrameNO = pFaxEcm->nRSMaxFrame;

    pcPack = (PUCHAR)pcStripBasePnt;

    if (pFaxEcm->nRSMaxBlock > 1)
    {
        pFaxEcm->ucPartialFlag = For_Partial;

        for (i = 0; i < (DWORD)pFaxEcm->nRSMaxBlock; i++)
        {
            pFaxEcm->ppSendBuf[i] = pcPack;
            pcPack += dwFrameSize * 256;
        }

        pFaxEcm->ppSendBuf[i] = (PUCHAR)pcActivePnt;
    }
    else
    {
        pFaxEcm->ucPartialFlag = For_Page;
        pFaxEcm->ppSendBuf[0] = (PUCHAR)pcStripBasePnt;
        pFaxEcm->ppSendBuf[1] = (PUCHAR)pcActivePnt;
    }

    pImagTag->dwImagSize = pFaxEcm->ppSendBuf[1] - pFaxEcm->ppSendBuf[0];
//	DbgPrint("Now Send %d", pImagTag->dwImagSize); 
    pFaxEcm->nErrFrame  = 0;  //设定错误帧为0

    EcmMoveSendData(pFaxOp);
	DebugMsg("EcmConvertTif cost time %d",GetTickCount() - dwCurTime);
	return 1;
}
//+++ end +++ added by netwolf for 剩余的编码转换,2010.11.23

//+++start+++ added by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
DWORD EcmStuffSendData(PFAX_OP pFaxOp)
{
	PFAX_ECM		pFaxEcm		= &pFaxOp->EcmTab;
	PTagMRDATA		pMrData		= &pFaxEcm->MrData;
	PIMAGTAG		pImagTag	= &pFaxOp->ImagTag;
	DWORD			dwTemp;
	//如果数据大于一个块，则先把当前块发完再说
	if(pMrData->dwSize >= pFaxEcm->wTBMaxSize)
	{
		pFaxEcm->nFrameNO = 256;
		pFaxEcm->ucPartialFlag = For_Partial;
		pFaxEcm->nRSMaxBlock++;
		pImagTag->dwImagSize = pFaxEcm->wTBMaxSize;
		EcmMoveSendData(pFaxOp);
		pMrData->dwSize -= pFaxEcm->wTBMaxSize;
		if(pMrData->dwSize > 0)
			memcpy(pMrData->pucNxt,pMrData->pucNxt + pFaxEcm->wTBMaxSize,pMrData->dwSize);
		pMrData->pucBuf -= pFaxEcm->wTBMaxSize;
		return pFaxEcm->wTBMaxSize;
	}

	//如果数据小于一个块，则进行收尾处理
	if(!pFaxEcm->ucSendEnd)
	{
		//加上尾巴后可能使数据量又超过了一个块，则分两部分发送
		if(pFaxEcm->DtDstMr.ucMRFlag == MMR_CODE)
		{//MMR编码只需要2个eol
			*pMrData->pucBuf++ = (char)0x00;
			*pMrData->pucBuf++ = (char)0x08;
			*pMrData->pucBuf++ = (char)0x80;
		}
		else
		{
			*pMrData->pucBuf++ = (char)0x00;

			*pMrData->pucBuf++ = (char)0x08;

			*pMrData->pucBuf++ = (char)0x80;

			*pMrData->pucBuf++ = (char)0x00;

			*pMrData->pucBuf++ = (char)0x08;

			*pMrData->pucBuf++ = (char)0x80;

			*pMrData->pucBuf++ = (char)0x00;

			*pMrData->pucBuf++ = (char)0x08;

			*pMrData->pucBuf++ = (char)0x80; //add page end flag
		}
		pFaxEcm->ucSendEnd = 1;			
		pMrData->dwSize = pMrData->pucBuf - pMrData->pucNxt;
			
		if(pMrData->dwSize > pFaxEcm->wTBMaxSize)
		{
			pFaxEcm->nFrameNO = 256;
			pFaxEcm->ucPartialFlag = For_Partial;
			pFaxEcm->nRSMaxBlock++;
			pImagTag->dwImagSize = pFaxEcm->wTBMaxSize;
			EcmMoveSendData(pFaxOp);
			pMrData->pucBuf -= pFaxEcm->wTBMaxSize;
			pMrData->dwSize -= pFaxEcm->wTBMaxSize;
			memcpy(pMrData->pucNxt,pMrData->pucNxt + pFaxEcm->wTBMaxSize,pMrData->dwSize);
			return pFaxEcm->wTBMaxSize;
		}
			
	}		

	//将不满帧的数据填满，进行最后的发送
	dwTemp = pFaxEcm->nEcmPackSize - pMrData->dwSize % pFaxEcm->nEcmPackSize;
	if(dwTemp != 0)
		memset(pMrData->pucBuf,0,dwTemp);

	pMrData->dwSize += dwTemp;
	pFaxEcm->nFrameNO = pMrData->dwSize / pFaxEcm->nEcmPackSize;
	pFaxEcm->ucPartialFlag = For_Page;
	pImagTag->dwImagSize = pMrData->dwSize;
	EcmMoveSendData(pFaxOp);
	return pMrData->dwSize;	
}
DWORD ConvertFactory2(PFAX_OP pFaxOp)
{
	DWORD			dw;
	UCHAR			ucColor		= 0;
	UCHAR			ucKFactor	= 0;
	PFAX_ECM		pFaxEcm		= &pFaxOp->EcmTab;  //get ecm info
	PDATASTRUCT		pDtStr		= &pFaxEcm->DtSrcStr;
	PMRCODESTRUCT	pDtSrcMr	= &pFaxEcm->DtSrcMr;	//用来存放解码出来的扫描线
	PMRCODESTRUCT	pDtDstMr	= &pFaxEcm->DtDstMr;	//用来存放用于编码的扫描线
	PTagMRDATA		pMrData		= &pFaxEcm->MrData;
	int				nSrcType	= pDtSrcMr->ucMRFlag;
	int				nDstType	= pDtDstMr->ucMRFlag;
	DWORD			dwBufLen	= (pFaxEcm->dwTOrgSize - pDtStr->dwDataPos);

	dwBufLen = dwBufLen >  pFaxEcm->wTBMaxSize ? pFaxEcm->wTBMaxSize : dwBufLen;
	pDtSrcMr->wB4Flag = pFaxOp->wB4Flag;

	//两个文件类型是一样的就没什么好转换的了
	if(pDtSrcMr->ucMRFlag == pDtDstMr->ucMRFlag) 
	{
		memcpy(pMrData->pucNxt,pFaxEcm->pucTOrgBuf+pDtStr->dwDataPos,dwBufLen);
		pMrData->pucBuf = pMrData->pucNxt + dwBufLen;
		pDtStr->dwDataPos += dwBufLen;
		pMrData->dwSize = dwBufLen;
		return EcmStuffSendData(pFaxOp);
	}


	while(pDtStr->dwDataPos < pDtStr->dwDataLen)
	{
		//////////////////////////////////////////////////////////////////////////
		//获取一条扫描线
		//////////////////////////////////////////////////////////////////////////		
		if(nSrcType == MH_CODE || nSrcType == MH2_CODE || nSrcType == MH0_CODE)
		{//MH
			GetMHCodeLineInfo(pFaxEcm->pucTOrgBuf,pDtStr,pDtSrcMr);
		}
		else if(nSrcType == MR_CODE || nSrcType == MR0_CODE)
		{//MR
			if(pDtSrcMr->ucIsFirst)
			{
				GetMHCodeLineInfo(pFaxEcm->pucTOrgBuf,pDtStr,pDtSrcMr);
				pDtSrcMr->ucIsFirst = next_bit(pFaxEcm->pucTOrgBuf,pDtStr);
			}
			else
			{
				decode_MRnext(pFaxEcm->pucTOrgBuf,pDtStr,pDtSrcMr);
			}
		}
		else if(nSrcType == MMR_CODE)
		{//MMR
			decode_MRnext(pFaxEcm->pucTOrgBuf,pDtStr,pDtSrcMr);
		}
		else
		{//是不是还有其他，如BMP这些

		}
		
		memcpy(pDtDstMr->RLBuf[pDtDstMr->ucPrePtr ^ 1],pDtSrcMr->RLBuf[pDtSrcMr->ucPrePtr],pDtSrcMr->shCurNum * 2);
		pDtDstMr->shCurNum = pDtSrcMr->shCurNum;

		//////////////////////////////////////////////////////////////////////////
		//将扫描线按要求编码
		//////////////////////////////////////////////////////////////////////////
		if(nDstType == MH2_CODE)
		{//MH2:不插入EOL，这个在发送阶段应该是用不到的
		 //可能在文件转换时会有需要
			EncodeScanLinetoMH(pDtDstMr,pMrData,FALSE);
		}
		else if(nDstType == MH_CODE)
		{//MH3
			EncodeScanLinetoMH(pDtDstMr,pMrData,TRUE);
		}
		else if(nDstType == MR_CODE)
		{//如果是MR，则需要考虑EOL、标志位 and K 因子
			if(pDtDstMr->ucIsFirst == 1)
			{
				EncodeScanLinetoMH(pDtDstMr,pMrData,TRUE);
				ucKFactor = 0;
				pDtDstMr->ucIsFirst = 0;
				//下一行是2D的
				PutFax3Code(pMrData,0,1);
			}
			else
			{
				while(pDtDstMr->shCurNum > 0 && pDtDstMr->RLBuf[pDtDstMr->ucPrePtr^1][pDtDstMr->shCurNum - 1] == EOL_CODE)
					pDtDstMr->shCurNum--;
				EncodeScanLinetoMR(pDtDstMr, pMrData);	//将MH压缩成MR
			
				ucKFactor++;
				if(ucKFactor >= pDtDstMr->ucKFactor)
				{
					pDtDstMr->ucIsFirst = 1;
					PutFax3Span(pMrData,0,EOL_CODE);
					//下一行是1D的
					PutFax3Code(pMrData,1,1);
				}
				else
				{
					PutFax3Span(pMrData,0,EOL_CODE);
					//下一行是2D的
					PutFax3Code(pMrData,0,1);
				}			
			}
		}
		else if(nDstType == MMR_CODE)
		{//MMR
			while(pDtDstMr->shCurNum > 0 && pDtDstMr->RLBuf[pDtDstMr->ucPrePtr^1][pDtDstMr->shCurNum - 1] == EOL_CODE)
				pDtDstMr->shCurNum--;

			EncodeScanLinetoMR(pDtDstMr, pMrData);	//将MH压缩成MR
		}
		else
		{//比如BMP? 不会用于发送的
		}

		pDtDstMr->ucPrePtr ^= 1;
		pDtDstMr->shPreNum = pDtDstMr->shCurNum;
		
		dw = pMrData->pucBuf - pMrData->pucNxt;

		if(dw > pFaxEcm->wTBMaxSize)
		{
			pMrData->dwSize = dw + 1;
			return EcmStuffSendData(pFaxOp);
		}

	}
	pMrData->pucBuf++;
	pMrData->dwSize = pMrData->pucBuf - pMrData->pucNxt;
	return EcmStuffSendData(pFaxOp);
	//dw = MRData.pucBuf - MRData.pucNxt + 1;
	//////////////////////////////////////////////////////////////////////////////////////////
//	DWORD dwWrite;
//	char sz[50];
//	sprintf(sz, "Encode%dTo%d.data",nSrcType,nDstType);
//	HANDLE hFile = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,0,NULL);	
//	WriteFile(hFile, pMr->pucNxt, dw, &dwWrite, NULL);
// 	CloseHandle(hFile);
	/////////////////////////////////////////////////////////////////////////////////////////
//	return	dw;
}
int EcmPreparData(PFAX_OP pFaxOp,int nSrcType,int nDstType)
{
	DWORD		dwFrameSize;
    PIMAGTAG	pImagTag;	//tiff图形结构
    PFAX_ECM	pFaxEcm;	//Ecm数据结构
    DWORD		i, dwLen;
    PUCHAR		pcActivePnt, pcStripBasePnt;
    DWORD		dwSize, dwByteCnt;
	HANDLE		hFile;

	DWORD dwCurTime = GetTickCount();

	hFile		= pFaxOp->fax_handle;
    pImagTag	= &pFaxOp->ImagTag; //get page info
    pFaxEcm		= &pFaxOp->EcmTab;  //get ecm info

    pImagTag->dwImagSize = 0;
    //获取本页数据的总字节数
    for (i = 0; i < pImagTag->dwStripNum; i++)
    {
        if (pImagTag->cStripByteCnttype == 2)		pImagTag->dwImagSize += pImagTag->pwStripByteCnt[i];
        else if (pImagTag->cStripByteCnttype == 4)	pImagTag->dwImagSize += pImagTag->pdwStripByteCnt[i];
    }
    //确定2个缓冲，为数据的HDLC处理做准备
    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    dwSize = pImagTag->dwImagSize + 1024;  //加保护1字节
    pcStripBasePnt = (PUCHAR)GlobalAlloc(GMEM_FIXED, dwSize); //buf 2
    if (pcStripBasePnt == NULL) return 0;
    pcActivePnt = pcStripBasePnt;
    //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
    for (i = 0; i < pImagTag->dwStripNum; i++)
    {
        if (pImagTag->cStripByteCnttype == 2)  dwByteCnt = pImagTag->pwStripByteCnt[i];
        if (pImagTag->cStripByteCnttype == 4)  dwByteCnt = pImagTag->pdwStripByteCnt[i];
        if (pImagTag->cStripOfftype == 2)   dwFrameSize = pImagTag->pwStripOff[i];
        if (pImagTag->cStripOfftype == 4)   dwFrameSize = pImagTag->pdwStripOff[i];
        SetFilePointer(hFile, dwFrameSize, NULL, FILE_BEGIN);
        ReadFile(hFile, pcActivePnt, dwByteCnt, &dwLen, NULL); //original data saved in pcStripBasePnt
        dwByteCnt = dwLen;
        if (pImagTag->wFillOrder == 1) reserve((PUCHAR)pcActivePnt, dwByteCnt);
        pcActivePnt += dwByteCnt;
    }  //get original data to pcActivePnt buf

	pFaxEcm->ucSendEnd = 0;
	pFaxEcm->nBlockNO = 0;
	pFaxEcm->nRSMaxBlock = 1;
	pFaxEcm->pucTOrgBuf = pcStripBasePnt;
	pFaxEcm->MrData.pucBuf = pFaxEcm->MrData.pucNxt;
	pFaxEcm->dwTOrgSize = pcActivePnt - pcStripBasePnt;

	pFaxEcm->DtSrcStr.dwDataLen = pFaxEcm->dwTOrgSize;
	pFaxEcm->DtSrcStr.dwDataPos = 0;
	pFaxEcm->DtSrcStr.ucBitPos  = 0;
	pFaxEcm->DtSrcStr.ucData	= 0;
	pFaxEcm->DtSrcStr.dwRowCount= 0;

	pFaxEcm->MrData.dwSize = 0;
	pFaxEcm->MrData.ucBit = 0;
	pFaxEcm->MrData.dwRow = 0;
	pFaxEcm->MrData.pucBuf[0] = 0;

	pFaxEcm->wTBMaxSize = 0;
	pFaxEcm->DtSrcMr.ucMRFlag = GetG3FileType(pcStripBasePnt,pImagTag->dwImagSize,nSrcType);

	pFaxEcm->DtSrcMr.shHeigh	= 0;
	pFaxEcm->DtSrcMr.ucBegin	= 0;
	pFaxEcm->DtSrcMr.shCurNum	= 0;
	pFaxEcm->DtSrcMr.shPreNum	= 0;
	pFaxEcm->DtSrcMr.ucWhite	= COLOR_WHITE;
	pFaxEcm->DtSrcMr.shWidth	= 0;
	pFaxEcm->DtSrcMr.ucIsFirst	= 0;
	pFaxEcm->DtSrcMr.RLBuf[0][0] = 1728;	//默认第一行是白行
	pFaxEcm->DtSrcMr.shPreNum	= 1;
	
	pFaxEcm->DtSrcMr.shCurNum = 0;
	pFaxEcm->DtSrcMr.ucIsFirst = 0;
	pFaxEcm->DtSrcMr.ucPrePtr = 0;

	memset(&pFaxEcm->DtSrcMr.RLBuf[1], 0, 3560);

	memcpy(&pFaxEcm->DtDstMr,&pFaxEcm->DtSrcMr,sizeof(pFaxEcm->DtSrcMr));
	pFaxEcm->DtDstMr.ucMRFlag = nDstType;

	//如果是MR编码，则先写入一个标记位
	if(nDstType == MR_CODE)
	{
		//按照《串行通信》p299 11.12.4.2,EOL也可以理解成BOL，一行的开始
		//这样来标记MR文件的下面一行是1D还是2D就更合逻辑了
		PutFax3Span(&pFaxEcm->MrData,0,EOL_CODE);
 		PutFax3Code(&pFaxEcm->MrData,1,1);
		pFaxEcm->DtDstMr.ucIsFirst = 1;
		if(!pFaxOp->is_fine)
			pFaxEcm->DtDstMr.ucKFactor = 4;	//初始化K因子
		else
			pFaxEcm->DtDstMr.ucKFactor = 8;	//初始化K因子
	}
	
    if (pFaxEcm->nEcmPackSize == 256)  pFaxEcm->wTBMaxSize = 256 * pFaxEcm->nEcmPackSize;
    else if (pFaxEcm->nEcmPackSize == 64)  pFaxEcm->wTBMaxSize = 256 * pFaxEcm->nEcmPackSize;
    else return 0;  //流程出错

	ConvertFactory2(pFaxOp);

	DebugMsg("EcmPreparData cost time = %d",GetTickCount() - dwCurTime);
	return 1;

}
#endif
//+++ end +++ added by netwolf for 统一内存大小,2010.12.02

//以下函数设计到MR编码
unsigned short ReserveCode(unsigned short sh)
{	
	int j;
	unsigned short shTmp = 0;
	for(j = 0; j < 16; j++ )
		shTmp |= ((sh & (1<<j))>>j)<<(15-j);
	return shTmp;
}

int PutFax3Fill(PTagMRDATA pMr, int nNullNum)
{
	if(nNullNum){
		if(pMr->pucBuf - pMr->pucNxt + nNullNum >= (int)pMr->dwSize)
		{	//长度过长，问题产生
			DebugMsg("Fax Queue %d Out of range %d", pMr->pucBuf - pMr->pucNxt + nNullNum, pMr->dwSize);
			return -1;
		}
		if(pMr->ucBit != 0)	pMr->pucBuf++;
		memset(pMr->pucBuf, 0, nNullNum);
		pMr->pucBuf += nNullNum;
		pMr->ucBit = 0;
	}
	return 1;
}

inline int PutFax3Code(PTagMRDATA pMr, WORD shCode, UCHAR nBit)
{
	UCHAR	ucBit;
	UCHAR	ucData, ucMask;
	
	ucBit = 8 - pMr->ucBit;			//计算当前字节可移入的bit数
	ucMask = 0xFF >> pMr->ucBit;

	shCode = ReserveCode(shCode);	//需要翻转
	shCode = shCode >> (16 - nBit);	//有效bit移到低位

	ucData = shCode & ucMask;		//获取当前字节需要的bit数据
	shCode >>= ucBit;				//将剩余的bit移到低位
	*(pMr->pucBuf) += (ucData << pMr->ucBit);
	if(ucBit > nBit)	
	{
		pMr->ucBit += nBit;
		return 1;	//ok
	}

	nBit = nBit - ucBit;
	pMr->pucBuf++;
	pMr->ucBit = 0;
	if(nBit == 0)
	{
		*(pMr->pucBuf) = 0;	//set 0
		return 1;	//正好相等
	}
	ucData = (UCHAR)shCode;
	if(nBit >= 8)	//剩余的Bit大于一个字节
	{
		*(pMr->pucBuf) = ucData;
		pMr->pucBuf++;
		ucData = shCode >> 8;
		nBit -= 8;
	}
	
	*(pMr->pucBuf) = ucData;
	pMr->ucBit = nBit;
	return 1;
}

inline int PutFax3Span(PTagMRDATA pMr, int nColor, int nLen)
{	//nColor ====  0 -- white	1 -- black 
	short	nCode;
	UCHAR	nBit;
	int		i, j ;
	
	if(nLen == EOL_CODE)		
	{
		if(pMr->ucBit != 0)		pMr->pucBuf++;
		*pMr->pucBuf++	= 0;
		*pMr->pucBuf++	= 0x80;
		pMr->ucBit		= 0;
		*pMr->pucBuf	= 0;
		return 2;
	}
	i = nLen / 64;		//获取64的倍数
	if(i)	j = i + 64 - 1;
	else	j = 0;
	i = nLen % 64;
	if(j && j < 96)//表最大是96，不能超
	{
		nCode	= encode_table[j][nColor].code;
		nBit	= encode_table[j][nColor].bits;
		PutFax3Code(pMr, nCode, nBit);
	}
	
	nCode	= encode_table[i][nColor].code;
	nBit	= encode_table[i][nColor].bits;
	PutFax3Code(pMr, nCode, nBit);	
	
	return 1;
}

int PutFax3Run(PTagMRDATA pMr, PMRCODESTRUCT pMrCode)
{
	int nColor, nLen, i;
	UCHAR ucCurPtr = pMrCode->ucPrePtr ^ 1;
	nColor = 0;

	for(i = 0; i < pMrCode->shCurNum; i++)
	{
		//if(MRData.pucBuf - MRData.pucNxt > MRData.dwSize - 100)	return;
		nLen = pMrCode->RLBuf[ucCurPtr][i];	//看看代码里会不会curRlBuf里出现-3
		PutFax3Span(pMr, nColor, nLen);
		nColor = nColor ? 0 : 1;
	}
	//MRData.dwRow++;
	return 1;
}

/*******************************************************************************
//修改记录：
//1、 标记为by xxh for 增加指定页发送传真, 2003.4.15
//  函数SsmFaxStartSendex(int ch, char *filename, int nStartPage, int nEndPage)
//  基本功能与SsmFaxStartSend相同，但可以从指定其始页开始发送，到指定结束页结束
//
//2、 标记为by xxh for 复位Bug, 2003.4.17
//  修改传真卡在复位时一直无法复位的问题

//3、 标记为by xxh for 扩展名辨别, 2003.4.18
//  修改传真文件在扩展名辨别上的Bug
//
//4、 标记by xxh for FAX格式在4800下只发一页, 2003.4.18
//  修改了在4800速率下，软传真无法换页和追加的问题.

//5、 标记by xxh for Debug_Fax, 2003.6.23
//  修改了在debug编译模式下连续测试传真会出错的bug
//
//6、 标记by xxh for 文件句柄, 2003.7.17
//  修改传真文件句柄被重复关闭而出错的问题。

//7、 标记added by xxh for add_tif, 2003.7.23
//  修改追加文件时，压缩格式不支持要崩溃的错误。

//8、 标记by xxh for phone_fax, 2003.7.23
//  修改了对电话发传真返回成功的bug.

//9、 标记为by xxh for 接收限制为4800, 2003.8.1
//  软传真9600接收效果不好，暂时限制为4800

//10、 标记 by xxh for 解锁, 2003.8.11
//  在追加传真中，有些地方return时，没有解锁

//11、 标记by xxh for 软传真支持4路, 2004.2.9
//  改进软传真性能

//12、 标记by xxh for 软传真收DCN, 2004.3.4
//  重复收HDLC包中，如果包数据是DCN，那么就不重复收

//13、 标记by xxh for Fax Page 清零, 2004.3.8
//  传真的page数在传真结束后自动清零
/*++ BUILD Version: 2.2

Module Name:


    comfax.cpp

Abstract:

    Fax function control flow for Shssm.

--*/
#ifndef COMFAX_CPP
#define COMFAX_CPP
#endif

#include "platform/compat.h"

#if defined(OS_MSWIN)
#include <windows.h>
#include <stdio.h>
// #define dprintf(fmt, arg...)
#endif

#include "hwdll.h" // include fax HwXXXXXX() function
#include "shssm.h" // include ShSsm global vars


#define BUF_SIZE 1024 //support ECM

#define TRUE        1                       // true value
#define FALSE       0                       // false value

#define ETX         3                       // end of text
#define DLE         16                      // data link escape
#define XOFF        19                      // flow control X-OFF
#define NOT         !                       // shorthand logical

//+++start+++ added by netwolf for v.34,2010.05.20
#define T31_SUB			26
#define T31_DC1			17
#define T31_DC2			18
#define T31_DC3			19
#define T31_FERR		7
#define T31_EOT			4
#define T31_MARK		104
#define T31_RTNC		105
#define T31_RTN			106
#define T31_PRI			107
#define T31_PPH			108
#define T31_CTRL		109
#define T31_C12			110
#define T31_C24			111
#define T31_P24			112
#define T31_P48			113
#define T31_P72			114
#define T31_P96			115
#define T31_P120		116
#define T31_P144		117
#define T31_P168		118
#define T31_P192		119
#define T31_P216		120
#define T31_P240		121
#define T31_P264		122
#define T31_P288		123
#define T31_P312		124
#define T31_P336		125
//+++ end +++ added by netwolf for v.34,2010.05.20

#define UINT        unsigned int            // unsigned integer
#define UCHAR       unsigned char           // ..and unsigned character
#define ULONG       unsigned long           // ..and unsigned long


#define O_SIZE      2048
#define I_SIZE      512

#define FAX_CLASS1  "AT+FCLASS=1\r"        // enter FAX class 1 mode

//soft-fax mjb 2002.08.21
#define FAX_ATD    ((pCh->nHwChType==SOFTFAX_CH)?"B":"ATD\r")
#define FAX_ATA    ((pCh->nHwChType==SOFTFAX_CH)?"A":"ATA\r")
#define FAX_TX_HDLC   ((pCh->nHwChType==SOFTFAX_CH)?"D":"AT+FTH=3\r")
#define FAX_RX_HDLC   ((pCh->nHwChType==SOFTFAX_CH)?"C":"AT+FRH=3\r")
#define FAX_TX_DATA_24   ((pCh->nHwChType==SOFTFAX_CH)?"I":"AT+FTM=24\r")
#define FAX_TX_DATA_48   ((pCh->nHwChType==SOFTFAX_CH)?"J":"AT+FTM=48\r")
#define FAX_TX_DATA_72   ((pCh->nHwChType==SOFTFAX_CH)?"K":"AT+FTM=72\r")
#define FAX_TX_DATA_96   ((pCh->nHwChType==SOFTFAX_CH)?"L":"AT+FTM=96\r")
#define FAX_RX_DATA_24   ((pCh->nHwChType==SOFTFAX_CH)?"E":"AT+FRM=24\r")
#define FAX_RX_DATA_48   ((pCh->nHwChType==SOFTFAX_CH)?"F":"AT+FRM=48\r")
#define FAX_RX_DATA_72   ((pCh->nHwChType==SOFTFAX_CH)?"G":"AT+FRM=72\r")
#define FAX_RX_DATA_96   ((pCh->nHwChType==SOFTFAX_CH)?"H":"AT+FRM=96\r")
#define FAX_TX_DATA_144S ((pCh->nHwChType==SOFTFAX_CH)?"Q":"AT+FTM=14\r") //added by xxh for send 14400, 2004.12.20
#define FAX_TX_DATA_144L ((pCh->nHwChType==SOFTFAX_CH)?"R":"AT+FTM=15\r") //added by xxh for send 14400, 2004.12.20
#define FAX_SILENT    ((pCh->nHwChType==SOFTFAX_CH)?"M":"AT+FRS=3\r") // 80 ms of silence
#define FAX_SILENT1    ((pCh->nHwChType==SOFTFAX_CH)?"P":"AT+FTS=16\r") // 80 ms of silence
#define FAX_PAUSE   ((pCh->nHwChType==SOFTFAX_CH)?"Z":"AT+FRS=Z\r")

#define FAX_RX_DATA_120S ((pCh->nHwChType==SOFTFAX_CH)?"d":"AT+FRM=12\r")//added by lgr for 14400 receive, 2006.10.9
#define FAX_RX_DATA_120L ((pCh->nHwChType==SOFTFAX_CH)?"c":"AT+FRM=13\r")//added by lgr for 14400 receive, 2006.10.9
#define FAX_RX_DATA_144S ((pCh->nHwChType==SOFTFAX_CH)?"b":"AT+FRM=14\r")//added by lgr for 14400 receive, 2006.10.9
#define FAX_RX_DATA_144L ((pCh->nHwChType==SOFTFAX_CH)?"a":"AT+FRM=15\r")//added by lgr for 14400 receive, 2006.10.9
#define FAX_TX_DATA_120S ((pCh->nHwChType==SOFTFAX_CH)?"T":"AT+FTM=12\r")//added by lgr for 14400 receive, 2006.10.9
#define FAX_TX_DATA_120L ((pCh->nHwChType==SOFTFAX_CH)?"S":"AT+FTM=13\r")//added by lgr for 14400 receive, 2006.10.9

#define FAX_TX_DATA_72S ((pCh->nHwChType==SOFTFAX_CH)?"X":"AT+FTM=73\r")
#define FAX_TX_DATA_72L ((pCh->nHwChType==SOFTFAX_CH)?"W":"AT+FTM=74\r")
#define FAX_TX_DATA_96S ((pCh->nHwChType==SOFTFAX_CH)?"V":"AT+FTM=97\r")
#define FAX_TX_DATA_96L ((pCh->nHwChType==SOFTFAX_CH)?"U":"AT+FTM=98\r")
/////
#define FAX_RX_DATA_96S ((pCh->nHwChType==SOFTFAX_CH)?"f":"AT+FRM=97\r")
#define FAX_RX_DATA_96L ((pCh->nHwChType==SOFTFAX_CH)?"e":"AT+FRM=98\r")
#define FAX_RX_DATA_72S ((pCh->nHwChType==SOFTFAX_CH)?"h":"AT+FRM=73\r")
#define FAX_RX_DATA_72L ((pCh->nHwChType==SOFTFAX_CH)?"g":"AT+FRM=74\r")


#define FAX_OK      "\r\nOK\r\n"            // OK response
#define FAX_ERR     "\r\nERROR\r\n"         // ERROR response
#define FAX_NO_CARR "\r\nNO CARRIER\r\n"    // NO CARRIER response
#define FAX_CONN    "\r\nCONNECT\r\n"       // CONNECT response
#define FAX_RING    "\r\nRING\r\n"          // RING message
//added by xxh for sandi fax, 2005.9.25
#define FAX_RESET   "\r\nRESET OK\r\n"  //reset ok

#define FAX_SETMDM  "ATE0Q0V1X0\r"         // set modem parameters
#define FAX_RSTMDM  "ATZ\r"                // reset modem

#define FAX_ADDR    0xff                    // value for address byte
#define FAX_CTL     0xC0                    // value for control field
#define FAX_CTL_FF  0xC8                    // control field + final frame

#define FAX_FCF_DIS 0x01                    // digital ID signal
#define FAX_FCF_CSI 0x02                    // called subscriber ID
#define FAX_FCF_NSF 0x04                    // non-standard facilities
#define FAX_FCF_DCS 0x41                    // digital command signal
#define FAX_FCF_TSI 0x42                    // transmitting subscriber ID
#define FAX_FCF_CFR 0x21                    // confirmation to receive
#define FAX_FCF_FTT 0x22                    // failure to train
#define FAX_FCF_EOM 0x71                    // end of message
#define FAX_FCF_PRI_EOM 0x79
#define FAX_FCF_MPS 0x72                    // multipage signal
#define FAX_FCF_PRI_MPS 0x7a    // pri MPS
#define FAX_FCF_EOP 0x74                    // end of procedure
#define FAX_FCF_PRI_EOP 0x7c    // pri Eop
#define FAX_FCF_MCF 0x31                    // message confirmation
#define FAX_FCF_RNR 0x37     // RNR: not ready to receive
#define FAX_FCF_RR 0x76     // RR: ask for ready to receive
#define FAX_FCF_DCN 0x5F                    // disconnect

//+++start+++ added by xxh for support ECM, 2006.11.29
#define FAX_FCF_RTN 0x32     //RTN
#define FAX_FCF_RTP 0x33     //RTP
#define FAX_FCF_PIN 0x34     //PIN
#define FAX_FCF_PIP 0x35     //PIP

#define FAX_FCF_PPS 0x7D     // Partial Page Signal 后跟 MPS或EOP
#define FAX_FCF_PPR 0x3D     // ppr 与PPs配合使用

#define FAX_FCF_CTC 0x48     //ctc -->指示继续重发
#define FAX_FCF_CTR 0x23     //ctr与ctc配合使用

#define FAX_FCF_EOR 0x73     //eor -->指示Ecm包不再重发E, 后跟 MPS或EOP
#define FAX_FCF_ERR 0x38     //收到EOR后，做出反映

#define FAX_FCF_CRP 0x58    //added by xxh for Fax Fail Reason, 2008.1.4
//+++end++++ added by xxh for support ECM, 2006.11.29

#define FINAL       8                       // final frame
#define NON_FINAL   0                       // non-final frame

#define FAX_T9600   0x80                    // 9600 transmit
#define FAX_T7200   0x40                    // 7200 transmit
#define FAX_T4800   0x20                    // 4800 transmit
#define FAX_T2400   0x10                    // 2400 transmit

//+++start+++ added by xxh for 40ms传真改为24ms, 2005.12.6
#define FAX_TimeOut60000  (1500 * 5 / FAX_IntTime)//60s time out //added by xxh for 240D for Fax, 2008.2.28
#define FAX_TimeOut32000  (800 * 5 / FAX_IntTime) //32s time out
#define FAX_TimeOut12000  (300 * 5 / FAX_IntTime) //12s time out
#define FAX_TimeOut9000   (225 * 5 / FAX_IntTime) //9s time out //added by xxh for Fax Fail Reason, 2008.1.4
#define FAX_TimeOut8000   (200 * 5 / FAX_IntTime) //8s time out
#define FAX_TimeOut7000   (175 * 5 / FAX_IntTime) //7s time out //added by xxh for more dis receive, 2006.9.4
#define FAX_TimeOut6500   (162 * 5 / FAX_IntTime) //6.5s time out
#define FAX_TimeOut6000   (150 * 5 / FAX_IntTime) //6s time out
#define FAX_TimeOut5000   (125 * 5 / FAX_IntTime) //5s time out
#define FAX_TimeOut4000   (100 * 5 / FAX_IntTime) //4s time out
#define FAX_TimeOut3600   (90  * 5 / FAX_IntTime) //3.6s time out
#define FAX_TimeOut3400   (85  * 5 / FAX_IntTime) //3.4s time out
#define FAX_TimeOut3000   (75  * 5 / FAX_IntTime) //3s time out  
#define FAX_TimeOut3200   (80  * 5 / FAX_IntTime) //3.2s time out
#define FAX_TimeOut2400   (60  * 5 / FAX_IntTime) //2.4s time out
#define FAX_TimeOut2000   (50  * 5 / FAX_IntTime) //2s time out
#define FAX_TimeOut1200   (30  * 5 / FAX_IntTime) //1.2s time out
#define FAX_TimeOut1000   (25  * 5 / FAX_IntTime) //1s time out
#define FAX_TimeOut800   (20  * 5 / FAX_IntTime) //0.8s time out
#define FAX_TimeOut600   (15  * 5 / FAX_IntTime) //0.6s time out
#define FAX_TimeOut500   (12  * 5 / FAX_IntTime) //0.5s time out
#define FAX_TimeOut400   (10  * 5 / FAX_IntTime) //0.4s time out
#define FAX_TimeOut300   (8  * 5 / FAX_IntTime) //0.3S time out
#define FAX_TimeOut280   (7   * 5 / FAX_IntTime) //0.28s time out
#define FAX_TimeOut72   3
#define FAX_TimeOut24	1
//+++end+++  added by xxh for 40ms传真改为24ms, 2005.12.6
#define FAX_TRAIN_DATA  ((pFaxOp->speed / 2) * 30) //added by xxh for Ganada Fax Ok, 2008.2.28

//global variables
char    *fax_msgs[]  = { "%s Fax file %s",        // 0
                         "Initializing modem",                    // 1
                         "Idle",                                  // 2
                         "Answering call",                        // 3
                         "Sending our station ID",                // 4
                         "Sending DIS",                           // 5
                         "TSI received",                          // 6
                         "DCS received",                          // 7
                         "NSF received",                          // 8
                         "Receiving TCF",                         // 9
                         "Confirming TCF",                        // 10
                         "Receiving Fax page...",                 // 11
                         "Page received",                         // 12
                         "Multipage signal (MPS) received",       // 13
                         "End of message (EOM) received",         // 14
                         "End of procedure (EOP) received",       // 15
                         "Disconnect received",                   // 16
                         "Error!!\07\07",                         // 17
                         "User cancelled FAX procedure",          // 18
                         "Retrying TCF receive",                  // 19
                         "Timeout awaiting response",             // 20
                         "Unexpected response",                   // 21
                         "Connectting remote FAX ...",            // 22
                         "CSI received",                          // 23
                         "DIS received",                          // 24
                         "Sending TSI",                           // 25
                         "Sending DCS",                           // 26
                         "Sending TCF",                           // 27
                         "TCF confirmed",                         // 28
                         "Sending page",                          // 29
                         "TCF failed ..",                         // 30
                         "Page sent",                             // 31
                         "Sending multipage signal (MPS)",        // 32
                         "Sending end of procedure (EOP)",        // 33
                         "Sending disconnect (DCN)",              // 34
                         "*** XOFF received ***",                 // 35
                         "                     ",                 // 36
                         "Modem did not respond to reset",        // 37
                         "Modem reset",                           // 38
                         "Modem reset error",                     // 39
                         "Send Ecm PPS...",        // 40  //added by xxh for support ECM, 2006.11.29
                         "Ecm Resend page...",        // 41  //added by xxh for support ECM, 2006.11.29
                         "Rcv Ecm PPS...",         // 42  //added by xxh for support ECM, 2006.12.29
                         "Send Ecm CTC..",        // 43
                         "Send Ecm EOR...",       //44
                         "Rcv Ecm EOR...",       //45
                         "Send Ecm ERR...",       //46
                         "Rcv Ecm CTC...",       //47
                         "Send Ecm CTR...",       //48
						 //+++start+++ added by netwolf for phase v.8,2011.01.14
						 //send start
						 "Detect ANSam...",		//49
						 "Detect JM...",		//50
						 "Send CJ...",			//51
						 //send end
						 "negotiate V.34 connection",//52
						 //rcv start
						 "Send ANSam...",		//53
						 "Detect CM...",		//54
						 "Send JM...",			//55
						 "Detect CJ...",		//56
						 "negotiate Rec. V.34",	//57
						 //rcv end
						 "Shaking hands in V.8...",	//58
						 //+++ end +++ added by netwolf for phase v.8,2011.01.14
						 "Send EOM..."	//59
                       };

//+++start+++ added by xxh for xp fax, 2004.5.31

struct  code_entry                          // codeword translation entries
{
    unsigned char code;                     // codeword (right justified)
    short int  value;                             // value of codeword
} code_bl2[] =                          // 2 bit black codewords

{
    {    2,    3 },                         // 10
    {    3,    2 },                         // 11
    {    0,    0 }
},
code_bl3[] =                            // 3 bit black codewords
{
    {    2,    1 },                         // 010
    {    3,    4 },                         // 011
    {    0,    0 }
},
code_wh4[] =                            // 4 bit white codewords
{
    {    7,    2 },                         // 0111
    {    8,    3 },                         // 1000
    {   11,    4 },                         // 1011
    {   12,    5 },                         // 1100
    {   14,    6 },                         // 1110
    {   15,    7 },                         // 1111
    {    0,    0 }
},
code_bl4[] =                            // 4 bit black codewords
{
    {    2,    6 },                         // 0010
    {    3,    5 },                         // 0011
    {    0,    0 }
},
code_wh5[] =                            // 5 bit white codewords
{
    {    7,   10 },                         // 00111
    {    8,   11 },                         // 01000
    {   18,  128 },                         // 10010
    {   19,    8 },                         // 10011
    {   20,    9 },                         // 10100
    {   27,   64 },                         // 11011
    {    0,    0 }
},
code_bl5[] =                            // 5 bit black codewords
{
    {    3,    7 },                         // 00011
    {    0,    0 }
},
code_wh6[] =                            // 6 bit white codewords
{
    {    3,   13 },                         // 000011
    {    7,    1 },                         // 000111
    {    8,   12 },                         // 001000
    {   23,  192 },                         // 010111
    {   24, 1664 },                         // 011000
    {   42,   16 },                         // 101010
    {   43,   17 },                         // 101011
    {   52,   14 },                         // 110100
    {   53,   15 },                         // 110101
    {    0,    0 }
},
code_bl6[] =                            // 6 bit black codewords
{
    {    4,    9 },                         // 000100
    {    5,    8 },                         // 000101
    {    0,    0 }
},
code_wh7[] =                            // 7 bit white codewords
{
    {    3,   22 },                         // 0000011
    {    4,   23 },                         // 0000100
    {    8,   20 },                         // 0001000
    {   12,   19 },                         // 0001100
    {   19,   26 },                         // 0010011
    {   23,   21 },                         // 0010111
    {   24,   28 },                         // 0011000
    {   36,   27 },                         // 0100100
    {   39,   18 },                         // 0100111
    {   40,   24 },                         // 0101000
    {   43,   25 },                         // 0101011
    {   55,  256 },                         // 0110111
    {    0,    0 }
},
code_bl7[] =                            // 7 bit black codewords
{
    {    4,   10 },                         // 0000100
    {    5,   11 },                         // 0000101
    {    7,   12 },                         // 0000111
    {    0,    0 }
},
code_wh8[] =                            // 8 bit white codewords
{
    {    2,   29 },                         // 00000010
    {    3,   30 },                         // 00000011
    {    4,   45 },                         // 00000100
    {    5,   46 },                         // 00000101
    {   10,   47 },                         // 00001010
    {   11,   48 },                         // 00001011
    {   18,   33 },                         // 00010010
    {   19,   34 },                         // 00010011
    {   20,   35 },                         // 00010100
    {   21,   36 },                         // 00010101
    {   22,   37 },                         // 00010110
    {   23,   38 },                         // 00010111
    {   26,   31 },                         // 00011010
    {   27,   32 },                         // 00011011
    {   36,   53 },                         // 00100100
    {   37,   54 },                         // 00100101
    {   40,   39 },                         // 00101000
    {   41,   40 },                         // 00101001
    {   42,   41 },                         // 00101010
    {   43,   42 },                         // 00101011
    {   44,   43 },                         // 00101100
    {   45,   44 },                         // 00101101
    {   50,   61 },                         // 00110010
    {   51,   62 },                         // 00110011
    {   52,   63 },                         // 00110100
    {   53,    0 },                         // 00110101
    {   54,  320 },                         // 00110110
    {   55,  384 },                         // 00110111
    {   74,   59 },                         // 01001010
    {   75,   60 },                         // 01001011
    {   82,   49 },                         // 01010010
    {   83,   50 },                         // 01010011
    {   84,   51 },                         // 01010100
    {   85,   52 },                         // 01010101
    {   88,   55 },                         // 01011000
    {   89,   56 },                         // 01011001
    {   90,   57 },                         // 01011010
    {   91,   58 },                         // 01011011
    {  100,  448 },                         // 01100100
    {  101,  512 },                         // 01100101
    {  103,  640 },                         // 01100111
    {  104,  576 },                         // 01101000
    {    0,    0 }
},
code_bl8[] =                            // 8 bit black codewords
{
    {    4,   13 },                         // 00000100
    {    7,   14 },                         // 00000111
    {    0,    0 }
},
code_wh9[] =                            // 9 bit white codewords
{
    {  152, 1472 },                         // 010011000
    {  153, 1536 },                         // 010011001
    {  154, 1600 },                         // 010011010
    {  155, 1728 },                         // 010011011
    {  204,  704 },                         // 011001100
    {  205,  768 },                         // 011001101
    {  210,  832 },                         // 011010010
    {  211,  896 },                         // 011010011
    {  212,  960 },                         // 011010100
    {  213, 1024 },                         // 011010101
    {  214, 1088 },                         // 011010110
    {  215, 1152 },                         // 011010111
    {  216, 1216 },                         // 011011000
    {  217, 1280 },                         // 011011001
    {  218, 1344 },                         // 011011010
    {  219, 1408 },                         // 011011011
    {    0,    0 }
},
code_bl9[] =                            // 9 bit black codewords
{
    {   24,   15 },                         // 000011000
    {    0,    0 }
},
code_bl10[] =                           // 10 bit black codewords
{
    {    8,   18 },                         // 0000001000
    {   15,   64 },                         // 0000001111
    {   23,   16 },                         // 0000010111
    {   24,   17 },                         // 0000011000
    {   55,    0 },                         // 0000110111
    {    0,    0 }
},
code_bl11[] =                           // 11 bit black codewords
{
    {   23,   24 },                         // 00000010111
    {   24,   25 },                         // 00000011000
    {   40,   23 },                         // 00000101000
    {   55,   22 },                         // 00000110111
    {  103,   19 },                         // 00001100111
    {  104,   20 },                         // 00001101000
    {  108,   21 },                         // 00001101100
    {    0,    0 }
},
code_bl12[] =                           // 12 bit black codewords
{
    {   36,   52 },                         // 000000100100
    {   39,   55 },                         // 000000100111
    {   40,   56 },                         // 000000101000
    {   43,   59 },                         // 000000101011
    {   44,   60 },                         // 000000101100
    {   51,  320 },                         // 000000110011
    {   52,  384 },                         // 000000110100
    {   53,  448 },                         // 000000110101
    {   55,   53 },                         // 000000110111
    {   56,   54 },                         // 000000111000
    {   82,   50 },                         // 000001010010
    {   83,   51 },                         // 000001010011
    {   84,   44 },                         // 000001010100
    {   85,   45 },                         // 000001010101
    {   86,   46 },                         // 000001010110
    {   87,   47 },                         // 000001010111
    {   88,   57 },                         // 000001011000
    {   89,   58 },                         // 000001011001
    {   90,   61 },                         // 000001011010
    {   91,  256 },                         // 000001011011
    {  100,   48 },                         // 000001100100
    {  101,   49 },                         // 000001100101
    {  102,   62 },                         // 000001100110
    {  103,   63 },                         // 000001100111
    {  104,   30 },                         // 000001101000
    {  105,   31 },                         // 000001101001
    {  106,   32 },                         // 000001101010
    {  107,   33 },                         // 000001101011
    {  108,   40 },                         // 000001101100
    {  109,   41 },                         // 000001101101
    {  200,  128 },                         // 000011001000
    {  201,  192 },                         // 000011001001
    {  202,   26 },                         // 000011001010
    {  203,   27 },                         // 000011001011
    {  204,   28 },                         // 000011001100
    {  205,   29 },                         // 000011001101
    {  210,   34 },                         // 000011010010
    {  211,   35 },                         // 000011010011
    {  212,   36 },                         // 000011010100
    {  213,   37 },                         // 000011010101
    {  214,   38 },                         // 000011010110
    {  215,   39 },                         // 000011010111
    {  218,   42 },                         // 000011011010
    {  219,   43 },                         // 000011011011
    {    0,    0 }
},
code_bl13[] =                           // 13 bit black codewords
{
    {   74,  640 },                         // 0000001001010
    {   75,  704 },                         // 0000001001011
    {   76,  768 },                         // 0000001001100
    {   77,  832 },                         // 0000001001101
    {   82, 1280 },                         // 0000001010010
    {   83, 1344 },                         // 0000001010011
    {   84, 1408 },                         // 0000001010100
    {   85, 1472 },                         // 0000001010101
    {   90, 1536 },                         // 0000001011010
    {   91, 1600 },                         // 0000001011011
    {  100, 1664 },                         // 0000001100100
    {  101, 1728 },                         // 0000001100101
    {  108,  512 },                         // 0000001101100
    {  109,  576 },                         // 0000001101101
    {  114,  896 },                         // 0000001110010
    {  115,  960 },                         // 0000001110011
    {  116, 1024 },                         // 0000001110100
    {  117, 1088 },                         // 0000001110101
    {  118, 1152 },                         // 0000001110110
    {  119, 1216 },                         // 0000001110111
    {    0,    0 }
},

*code_table[13][2] =                     // codeword table pointer
{
    {        0,        0  },                // 1 bit entry
    {        0, code_bl2  },                // 2 bit entries
    {        0, code_bl3  },                // 3 bits entries
    { code_wh4, code_bl4  },                // 4 bits entries
    { code_wh5, code_bl5  },                // 5 bits entries
    { code_wh6, code_bl6  },                // 6 bits entries
    { code_wh7, code_bl7  },                // 7 bits entries
    { code_wh8, code_bl8  },                // 8 bits entries
    { code_wh9, code_bl9  },                // 9 bits entries
    {        0, code_bl10 },                // 10 bits entries
    {        0, code_bl11 },                // 11 bits entries
    {        0, code_bl12 },                // 12 bits entries
    {        0, code_bl13 },                // 13 bits entries
};

enum	//added by xxh for T6
{
	Page_Rcv_Idle	= 0,	//default
	Page_Rcv_Error	= 1,
	Page_Rcv_Ok		= 2,
};

//+++start+++ added by xxh for support ECM, 2007.1.29
enum
{
    Fax_Page_Init		= 0, //page处理初始化
    Fax_Page_Start		= 1, //page开始处理
    Fax_Page_DoI		= 2, //page处理状态1
    Fax_Page_PlusPage	= 3, //Page处理状态2
    Fax_Page_LoadPage	= 4, //page处理状态3
    Fax_Page_Done		= 5, //page处理完成
    Fax_Page_End		= 6, //page结束处理，转入下页处理或者结束
    Fax_Page_Reset		= 7, //Page处理复位
    Fax_Page_RePage		= 8, //page重收处理
    Fax_Page_HaveNextPage = 9, //判断发送时候是否有下页数据
    Fax_Page_SubPage	= 10, //页数减少  //added by xxh for RTN
	Fax_Page_Idle		= 11,	//页面处理空闲 //added by xxh for T6
#ifdef CODEC_WITH_BLOCKS
	Fax_Page_LoadBlock	= 12,	//获取数据块，ECM模式下有用 //added by netwolf for 统一内存大小,2010.12.03
#endif
};
enum
{
    Fax_Step_0  = 0,
    Fax_Step_1  = 1,
    Fax_Step_2  = 2,
    Fax_Step_3  = 3,
    Fax_Step_4  = 4,
    Fax_Step_5  = 5,
    Fax_Step_6  = 6,
    Fax_Step_7  = 7,
	Fax_Step_8	= 8,
	Fax_Step_9	= 9,
};

//+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
enum
{
    Fax_End_Send_Dis = 0,  //RecFax//发送Dis失败，属于故障，如持续出现此故障，请与结束支持联系
    Fax_End_No_Dcs  = 1,  //RcvFax//没收到dcs信息，对方不是传真机或者传真机没按开始键，或者传真卡没有检测到Dcs信息
    Fax_End_Rcv_Dis  = 2,  //RcvFax//接收过程中收到dis，对方也是接收传真，属于对方误操作
    Fax_End_No_Train = 3,  //RcvFax//接收过程中没有检测到训练包
    Fax_End_Train_Fail = 4,  //RcvFax-SndFax//传真过程中，训练一直通不过
    Fax_End_Ftt_Fail = 5,  //RcvFax//发送FTT信息失败
    Fax_End_Cfr_Fail = 6,  //RcvFax//发送cfr失败
    Fax_End_No_Carrier = 7,  //RcvFax//未检测到载波
    Fax_End_No_Frame = 8,  //RcvFax//接收载波结束后，未检测到后续帧
    Fax_End_MCF_Fail = 9,  //RcvFax//发送MCF失败
    Fax_End_PPR_Fail = 10,  //RcvFax//发送PPR失败
    Fax_End_CTR_Fail = 11,  //RcvFax//发送CTR失败
    Fax_End_RTN_Fail = 12,  //RcvFax//发送RTN失败
    Fax_End_ERR_Fail = 13,  //RcvFax//发送ERR失败
    Fax_End_Unknown_Frame = 14, //RcvFax-SndFax//接收到不可识别的Frame
    Fax_End_Bad_Page  = 15, //RcvFax//接收到的页面数据不好
    Fax_End_No_CarrierData = 16,   //RcvFax//接收不到数据
    Fax_End_Page_Error  = 17, //RcvFax//发送方发送的页面数据错误

    Fax_End_No_Dis  = 20,  //SndFax//发送方没有收到Dis信息，对方不是传真机或者传真机没按开始键，或者传真卡没有检测到Dis信息
    Fax_End_Send_Train = 21,  //SndFax//没有收到接收方对train的回应
    Fax_End_Send_Data = 22,  //SndFax//发送传真数据失败
    Fax_End_Send_Frame = 23,  //sndFax//发送传真数据后，发送Frame失败
    Fax_End_Rcv_Frame = 24,  //sndFax//发送一页数据后，没有检测到接收方的响应
    Fax_End_Dsp_Fail = 25,  //Dsp跑飞
    Fax_Write_File_Error = 26, //写文件失败
    Fax_End_DCN_CTC  = 27,       //对方拒绝重发
    Fax_End_App_Stop = 28,  //应用层停止传真
    Fax_End_Send_RR  = 29,  //发送RR连续失败
    Fax_End_RR_T5  = 30,  //RR t5超时
	Fax_End_Rcv_Wrong_Carrier=31, //接收传真开始阶段受干扰
	Fax_End_Wrong_DCS = 32,	//接收到错误的DCS
	Fax_End_Wrong_DIS = 33,	//接收到错误的DIS
	Fax_CHANNEL_LINK_ERROR = 34,	//语音通道链接错误或提前调用了SsmStopTalkWith
	Fax_End_SendB4_NoMatch = 35,	//板卡发送B4文件，接收方不具备B4接收能力
	Fax_End_Rcv_DCN		   = 36,	//传真过程中未完成的情况下收到对方的DCN，结束
};
//+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
//+++End+++  added by xxh for support ECM, 2007.1.29

unsigned int faxtimer, pagetimer;
//int  ClockCount=0L;
int     rc = 0;                             // return code
int  nTotalFaxCh = 0;

int  xxx = 0;

// function prototypes
void Reverse_Bytes(UCHAR *, int);// reverse bits in char array
void Display_Msg(PFAX_OP pFaxOp, int msgno);           // display a fax_msgs message
UCHAR Reverse_Byte(UCHAR value);  // reverse bits in a byte
char wait_send(void);
char wait_for(PCH_INFO pCh, char *command, char *s1,                  // response string #1
              char *s2, int wait);                 // ..and response string #2

void fax_loop(void);
void start_wait(PFAX_OP pFaxOp, DWORD dwTimeStart, DWORD dwTicks);
char Read_Hmsg(PCH_INFO pCh);
void next_substat(PFAX_OP);
void SendFax(PCH_INFO pCh);
void ReceiveFax(PCH_INFO pCh);

void FaxAuxProcess(HANDLE hFile);
void HaltTxFaxProcess(PFAX_OP pFaxOp);
int PrepareTifTxPage(PFAX_OP pFaxOp);
void PrepareTxFaxPage(PFAX_OP pFaxOp);//added by xxh for SC-1435
//void RxPageEndProcess(PFAX_OP pFaxOp);
//int RxPageEndProcess(PFAX_OP pFaxOp);  //modified by xxh for RTN
//int EcmRxRePageProcess(PFAX_OP pFaxOp); //added by xxh for support Ecm
//int EcmRxPageProcess(PFAX_OP pFaxOp);  //added by xxh for support ECM

int RxG31DPage(PFAX_OP pFaxOp);		//数据流模式 1D
int RxG32DPage(PFAX_OP pFaxOp);		//数据流模式 2D
int EcmRxG3G4Page(PFAX_OP pFaxOp);	//ECM模式

int EcmFinishRxPage(PFAX_OP pFaxOp);  //added by xxh for support ECM //added by xxh for finish flag
//void EcmRxPageProcess(PFAX_OP pFaxOp); //added by xxh for support ECM, 2007.1.29
void RxFaxEndProcess(PFAX_OP pFaxOp);
int PageRcvHandler(PCH_INFO pCh, int nStep);//modify PFAX_OP pFaxOp to PCH_INFO pCh by xxb,for 事件驱动,2004.09.08.
int PageSendHandler(PCH_INFO pCh, int nStep);//modify PFAX_OP pFaxOp to PCH_INFO pCh by xxb,for 事件驱动,2004.09.08.

void EcmAnalyzePPR(PFAX_OP pFaxOp); //added by xxh for support ECM, 2006.11.29
int  EcmMoveRsPack(PFAX_OP pFaxOp); //added by xxh for support ECM, 2006.11.29
//modify PFAX_OP pFaxOp to PCH_INFO pCh by xxb,for 事件驱动,2004.09.08.

char Fax_DisTimes(PFAX_OP pFaxOp, int nReason);//added by xxh for Fax Fail Reason, 2008.1.4

char Fax_DcsTimes(PFAX_OP  pFaxOp); //added by xxh for support ECM
char Fax_WaitTimes(PFAX_OP pFaxOp, int nSubStat, int nReason, char chRet); //added by xxh for support ECM
char Fax_RcvWaitTimes(PCH_INFO pCh, int nSubStat, char chRet); //added by xxh for support ECM
int WriteEcmToFile(PFAX_OP pFaxOp); //added by xxh for support ECM
int Fax_SendHDLCTimes(PFAX_OP pFaxOp, int nSubStat, int nReason); //added by xxh for Fax Fail Reason, 2008.1.4
int Fax_RcvDcsTimes(PFAX_OP pFaxOp);    //added by xxh for Fax Fail Reason, 2008.1.4
void Set_SubStat(PFAX_OP pFaxOp, int nSubStat);  //added by xxh for Fax Fail Reason, 2008.1.4
VOID CALLBACK T6PageHandle(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2);//added by xxh for T6

//+++start+++ added by netwolf for v.34,2010.05.20
#define V34_ATE0		("ATE0\r")
#define	V34_A8E			("AT+A8E=,5\r")
#define	V34_FCLASS		("AT+FCLASS=1.0\r")
#define	V34_F34			("AT+F34=14\r")
#define	V34_ATA			("ATA\r")

static char szRtStr[256] = "";
extern WORD GetCrc16(UCHAR* pData, int nLength);
//+++start+++ for receive v34
void ReceiveFax_V34(PCH_INFO pCh);
int Init_modem_rcv_v34(PCH_INFO pCh);
int Fax_V34_PhaseV8(PCH_INFO pCh);
int Fax_V34_Send_DIS(PCH_INFO pCh);
int Fax_V34_Rcv_DCS(PCH_INFO pCh);
int Fax_V34_SendCfr(PCH_INFO pCh);
int Fax_V34_RcvPage(PCH_INFO pCh);
int Fax_V34_Send_MCF(PCH_INFO pCh);
int Fax_V34_Send_PPR(PCH_INFO pCh);
int Fax_V34_Rcv_MPS_FAX_EOP_DCN(PCH_INFO pCh);
int Fax_V34_Send_ERR(PCH_INFO pCh);
//+++ end +++ for receive v34
//+++start+++ for send v34
void SendFax_V34(PCH_INFO pCh);
int Init_Modem_Send_V34(PCH_INFO pCh);
int Fax_V34_Rcv_DIS(PCH_INFO pCh);
int Fax_V34_Send_DCS(PCH_INFO pCh);
int Fax_V34_PhaseC(PCH_INFO pCh);
int Fax_V34_Send_PPS(PCH_INFO pCh);
int Fax_V34_RepeatData(PCH_INFO pCh);
int Fax_V34_Send_EOR(PCH_INFO pCh);
int Fax_V34_Send_RR(PCH_INFO pCh);
int Fax_V34_Send_MPS_FAX_EOP_DCN(PCH_INFO pCh);
//+++ end +++ for send v34
char read_pair_commond(PCH_INFO pCh,int wait,unsigned char &cCmd);
int wait_for_DCEData(PCH_INFO pCh,char *s1, char *s2, char *pOutBuf,int wait, int nMaxLen = 40);
char* Fax_V34_AnalyzePairSymbols(PCH_INFO pCh,char cSymbol1,char cSymbol2);
int AnalyzeSpeed(char cPairCmd);
int GetNextSpeed_T31(int nSpeed);

void FaxPrintf(char* szMessage,...);
//+++ end +++ added by netwolf for v.34,2010.05.20
void next_stat(PCH_INFO pCh, int stat)
{

    PFAX_OP pFaxOp = &pCh->FaxOp;
	/***********added by tlg for FAX no EventFilter**********/
	if (pFaxOp->FaxStat != stat && NO_EVENT != nEventWorkMode)
	{
		DWORD	dw;
		dw = (DWORD)pFaxOp->FaxStat;
		dw <<= 16;
		dw |= (DWORD)stat;
		EventFilter(E_CHG_ChState, pCh->nAppCh, dw);
	}
	
	/*******End by tlg for FAX no EventFilter,2011,08,11******/

     pFaxOp->FaxStat = stat;
	
    //if(!pFaxOp->nRcvDisTimes) //added by xxh more dis receive, 2006.9.5
    pFaxOp->SubStat = 0;
    pFaxOp->SubSubStat = 0;

    //+++BEGIN+++ added by xxb,for 事件驱动,2004.09.08.

    if (S_FAX_Wait == pFaxOp->FaxStat && NO_EVENT != nEventWorkMode)
    {
        int nResult;
        int PageStat;

        if (pFaxOp->issend) PageStat = pFaxOp->PageSendStat;
        else     PageStat = pFaxOp->PageRcvStat;

        if (0 == PageStat)
        {
            if (pFaxOp->fax_error)
            {
                pFaxOp->fax_error = 0;

                if (pFaxOp->ucFaxEnd) nResult = 1;
                else     nResult = 2;
            }
            else nResult = 1;
        }
        else
        {
            if (pFaxOp->ucFaxEnd) nResult = 3;
            else     nResult = 0;
        }

        if (1 == pFaxOp->bFaxToPhone)
        {
            if (pFaxOp->ucFaxEnd) nResult = 1;
            else     nResult = 2;

            pFaxOp->bFaxToPhone = 0;
        }

        EventFilter(E_PROC_FaxEnd, pCh->nAppCh, nResult);

        //+++start+++ added by xxh for SC-847, 2008.5.6

        if (nResult == 1    &&
                pFaxOp->ucDcnReady == 1  &&
                pFaxOp->issend == 0)
        {
            EventFilter(E_PROC_FaxDcnTag, pCh->nAppCh, pFaxOp->ucDcnReady);
        }

        //+++end+++  added by xxh for SC-847, 2008.5.6
    }//+++END+++ added by xxb,for 事件驱动,2004.09.08.
}

void FaxTimer(PCH_INFO pCh)
{
    PFAX_OP pFaxOp;
    pFaxOp = &pCh->FaxOp;

    if (pFaxOp->UserStop == 1)
    {
        pFaxOp->UserStop = 0;
        next_stat(pCh, S_FAX_Reset);
        pFaxOp->nFaxEndReason = Fax_End_App_Stop;
        //next_stat(pCh ,S_FAX_Stop); //support ECM
    }
	else if(pFaxOp->ucStopLink == 1)
	{
        pFaxOp->ucStopLink = 0;
        next_stat(pCh, S_FAX_Reset);
        pFaxOp->nFaxEndReason = Fax_CHANNEL_LINK_ERROR;
	}
	//+++start+++ added by netwolf for v.34,2010.05.20
	if(pFaxOp->ucFaxType == 1)
	{
		if (pFaxOp->issend)
			SendFax_V34(pCh);
		else
			ReceiveFax_V34(pCh);
	}
	else
	{
	//+++ end +++ added by netwolf for v.34,2010.05.20
		if (pFaxOp->issend) SendFax(pCh);
		else     ReceiveFax(pCh);
	//+++start+++ added by netwolf for v.34,2010.05.20
	}
	//+++ end +++ added by netwolf for v.34,2010.05.20
}

//added by xxh for T6
VOID CALLBACK T6PageHandle(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
	int i, ch;
	PCH_INFO pCh;
	PFAX_OP pFaxOp;
	for (i = 0; i < Cfg.nTotalBoards; i++)
	{
		if (Board[i].nState != BS_USABLE) continue;
		for (ch = 0; ch < Board[i].nMaxBoardCh; ch++)
		{
			pCh = &Board[i].pCh[ch];
			if (!pCh->bEnOpFax)		continue;
			pFaxOp = &pCh->FaxOp;
			if(pFaxOp->nPageStep == Fax_Page_Idle)	continue;
			if(pFaxOp->issend)	PageSendHandler(pCh, pFaxOp->nPageStep);
			else				PageRcvHandler(pCh, pFaxOp->nPageStep);
			pFaxOp->nPageStep = Fax_Page_Idle;		
		}
	}
}


//ret: 0 -- No Next Page; 1 -- ok; -1 -- File Operation fail
int PageRcvHandler(PCH_INFO pCh, int nStep)
{
    PFAX_OP  pFaxOp;
    HANDLE  hFile;
    PPAGEINFO pPageInfo;
    PIMAGTAG pImagTag;
    DWORD  dwWrite;

    pFaxOp  = &pCh->FaxOp;
    hFile  = pFaxOp->fax_handle;
    pPageInfo = pFaxOp->PageInfo;
    pImagTag = &pFaxOp->ImagTag;
    //switch( pFaxOp->Pag1eRcvStat)
    switch (nStep)
    {
    case Fax_Page_Init:   //初始化与传真接收相关的变量
        pFaxOp->go     = 0; //added by xxh for 软传真支持4路, 2004.2.23 //表示传真已经进入处理
        pFaxOp->page_count   = 0;
        pFaxOp->EcmRcv.ucReRcvTimes = 0;
        pFaxOp->ucTagReady   = 0;
        pFaxOp->EcmRcv.pucPageBuf = NULL;
        pFaxOp->EcmRcv.dwDataLen = 0;
        pFaxOp->EcmRcv.ucCurPage = 0xFF;
        pFaxOp->EcmRcv.ucCurBlock = 0;
        break;

    case Fax_Page_Start:   //for receive fax data
        if (pFaxOp->bFlag == FAX)
        {
            SetFilePointer(hFile, 0, NULL, FILE_END);
            if (!WriteFile(hFile, &pFaxOp->pagelen, 4, &dwWrite, NULL)) return -1;
        }
        pFaxOp->pagelen  = 0;
        pFaxOp->page_offset = 0;
        break;

    case Fax_Page_DoI:
        WriteFile(hFile, pFaxOp->page_buf, pFaxOp->page_offset, &dwWrite, NULL);
        pFaxOp->pagelen   +=  dwWrite;
        pFaxOp->page_offset = 0;
        break;

    case Fax_Page_PlusPage:
        pFaxOp->page_count++; //added by xxh for SsmFaxGetPage, 2004.4.5
        if (NO_EVENT != nEventWorkMode)//added by xxb,for 事件驱动,2004.09.08.
        {
            EventFilter(E_CHG_FaxPages, pCh->nAppCh, pFaxOp->page_count);
        }
        break;

    case Fax_Page_Done:
        if (pFaxOp->bFlag == FAX)
        {
            if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
            {
            }
            else
            {
                SetFilePointer(hFile, -(pFaxOp->pagelen + 4), NULL,  FILE_END);
                WriteFile(hFile, &pFaxOp->pagelen, 4, &dwWrite, NULL);
            }
        }

        if (pFaxOp->bFlag == TIFF)
        {
            if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
            {
				
				return EcmRxG3G4Page(pFaxOp); //收到Ecm页面数据处理
            }
            else
            {
				switch(pFaxOp->n2Dimensional)
				{
				case MH_CODE:
					return RxG31DPage(pFaxOp);
				case MR_CODE:
					return RxG32DPage(pFaxOp);
				}
            }
        }
        break;

    case Fax_Page_RePage: //added by xxh for support ECM
        //return EcmRxRePageProcess(pFaxOp); //Ecm重收数据处理
        break;
    case Fax_Page_End:
        //if(pFaxOp->fax_end)
        //{
        //support_tiff 2002.11.06 mjb

        if (pFaxOp->bFlag == FAX)
        {
            SetFilePointer(hFile, 2, NULL, FILE_BEGIN); //added by xxh for support ECM
            WriteFile(hFile, &pFaxOp->page_count, 4, &dwWrite, NULL);
            WriteFile(hFile, &pFaxOp->rcv_fine,  4, &dwWrite, NULL);

            //_llseek(hFile,2,SEEK_SET);  //masked by xxh for support ECM, 2007.3.12
            //_lwrite(hFile,(const char *)&pFaxOp->page_count,4);
            //_lwrite(hFile,(const char *)&pFaxOp->rcv_fine,4);

            //soft-fax 2002.08.14
            FaxAuxProcess(hFile);
            //_lclose( hFile);
            CloseHandle(hFile);
            //pFaxOp->fax_handle = HFILE_ERROR;//added by xxh for 文件句柄, 2003.7.17
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE; //added by xxh for support ECM, 2007.3.12
        }

        if (pFaxOp->bFlag == TIFF)
        {
            RxFaxEndProcess(pFaxOp);
        }

        break;

        //+++start+++ added by xxh for 10f copy tif, 2004.12.8
    case Fax_Page_Reset:
        pFaxOp->pagelen  = 0;
        pFaxOp->PageRcvStat = 0;
        break;
        //+++end+++  added by xxh for 10f copy tif, 2004.12.8
    default :
        break;
    }

    /////////////////////////////////////////////////////////////////////////////////
    ////////////////////////////send fax//////////////////////////////////////////
    return 1;
}

int PageSendHandler(PCH_INFO pCh, int nStep)
{
    PFAX_OP  pFaxOp;
    bool  flag;
    int nRet;
    bool bEndOfFile, bEndPage;
    HANDLE  hFile;
    PPAGEINFO pPageInfo;
    PIMAGTAG pImagTag;
    BOOL  bRet;
    DWORD  dw;
    DWORD  dwOff,dwIfdOff;
	char bEndian;
    
	pFaxOp = &pCh->FaxOp;
    hFile = pFaxOp->fax_handle;

    pPageInfo = pFaxOp->PageInfo;
    pImagTag = &pFaxOp->ImagTag;

    switch (nStep)
    {
    case Fax_Page_Init:    //初始化一些变量
        pFaxOp->page_count  = 0;
        pFaxOp->nPageNumSend = 0;
        pFaxOp->go    = 0;
        pFaxOp->EcmTab.nRSTimes = 0;
        pFaxOp->EcmTab.nEcmCTCTimes = 0;
        pFaxOp->EcmTab.nErrFrame = 0;
        pFaxOp->EcmTab.ppSendBuf[0] = NULL;
        pFaxOp->EcmTab.pucRSBuf = NULL;
        break;

    case Fax_Page_HaveNextPage:

        flag  = false;
        bEndPage = false;

        dwOff = _TELL(hFile);
		bEndian = pImagTag->bEndian;
		dwIfdOff = pImagTag->dwIfdOff;

        if ((pFaxOp->nCountPage != -1) && (pFaxOp->nPageNumSend >= pFaxOp->nCountPage + 1)) //added by xxh for multi fax, 2004.10.13
        {
            bEndPage = true;
        }

        if (pFaxOp->bFlag == FAX)
        {
            bRet = ReadFile(hFile, &pFaxOp->pagelen, 4, &dw, NULL);
            //nRet = _lread(hFile,&pFaxOp->pagelen,4);
            bEndOfFile = (dw != 4);
        }

        if (pFaxOp->bFlag == TIFF)
        {
            bRet = ReadFile(hFile, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

            if (pImagTag->bEndian == BIG_ENDIAN) pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);

            bEndOfFile = (pImagTag->dwIfdOff == 0);
        }

        if (bEndOfFile || bEndPage) //add by xxh for 增加指定页发送传真, 2003.4.15
        {
            if (pFaxOp->opPnt != pFaxOp->addPnt) nRet = 1;
            else nRet = 0;;
        }
        else nRet = 1;

		if(pFaxOp->bFlag == FAX)
			pFaxOp->bNextPageDif = 1;	//此页面绝对是相同的
		else if(nRet)	//只有在还有下页的情况下，判断下页的属性不同点
		{
			if((pFaxOp->opPnt != pFaxOp->addPnt) && bEndOfFile) //说明有下个文件+当前文件没有页
			{
				SetFilePointer(hFile, dwOff, NULL, FILE_BEGIN);
				if (pFaxOp->ucMultiFax)
				{
					hFile = pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle;
				}
				else
					hFile = pFaxOp->faxpool[pFaxOp->opPnt];
				dwOff = _TELL(hFile);
				pImagTag->bEndian = pFaxOp->bEndian[pFaxOp->opPnt];
				ReadFile(hFile, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);
                if (pImagTag->bEndian == BIG_ENDIAN)  pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);
			}
			
			SetFilePointer(hFile, pImagTag->dwIfdOff, NULL, FILE_BEGIN);
			TifPageMatch(hFile, pFaxOp);
		}
		
		//DbgPrint("Send NextPage nextpagedif = %d  nextpage=%d", pFaxOp->bNextPageDif, nRet);
        SetFilePointer(hFile, dwOff, NULL, FILE_BEGIN);
		pImagTag->bEndian  = bEndian;
		pImagTag->dwIfdOff = dwIfdOff;
        return nRet;

    case Fax_Page_Start:   //判断是否还有发送页数据 1--y   0--n
        flag  = false;

        bEndPage = false;

        if ((pFaxOp->nCountPage != -1) && (pFaxOp->nPageNumSend >= pFaxOp->nCountPage + 1)) //added by xxh for multi fax, 2004.10.13
        {
            bEndPage = true;
        }

        if (pFaxOp->bFlag == FAX)
        {
            bRet = ReadFile(hFile, &pFaxOp->pagelen, 4 , &dw, NULL);
            //nRet = _lread(hFile,&pFaxOp->pagelen,4);
            bEndOfFile = (dw != 4);
        }

        if (pFaxOp->bFlag == TIFF)
        {
            bRet = ReadFile(hFile, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

            if (pImagTag->bEndian == BIG_ENDIAN) pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);

            bEndOfFile = (pImagTag->dwIfdOff == 0);
        }

        if (bEndOfFile || bEndPage) //add by xxh for 增加指定页发送传真, 2003.4.15
        {
            flag = true;
            pFaxOp->nCountPage = -1; //added by xxh for 增加指定页发送传真, 2003.4.15

            while (pFaxOp->opPnt != pFaxOp->addPnt)
            {
                CloseHandle(hFile);
                //+++start+++ added by xxh for multi fax, 2004.10.13

                if (pFaxOp->ucMultiFax)
                {
                    pFaxOp->fax_handle = pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle;
                    pFaxOp->nCountPage = pFaxOp->fmPool[pFaxOp->opPnt].nCountPage;
                }
                else
                    //+++end+++  added by xxh for multi fax, 2004.10.13
                    pFaxOp->fax_handle = pFaxOp->faxpool[pFaxOp->opPnt];

                hFile = pFaxOp->fax_handle;

                if (pFaxOp->bFlag == TIFF) //add by mjb 2002.11.13 support_tiff
                    pImagTag->bEndian = pFaxOp->bEndian[pFaxOp->opPnt];

                pFaxOp->opPnt++;

                if (pFaxOp->opPnt == SIZE) pFaxOp->opPnt = 0;

                pFaxOp->curFileNum++;

                pFaxOp->nPageNumSend = 0; //added by xxh for multi fax, 2004.10.13

                //add by mjb 2002.11.11 support_tiff
                if (pFaxOp->bFlag == FAX)
                {
                    bRet = ReadFile(hFile, &pFaxOp->pagelen, 4, &dw, NULL);
                    //nRet = _lread(hFile,&pFaxOp->pagelen,4);
                    bEndOfFile = (dw == 4);
                }

                if (pFaxOp->bFlag == TIFF)
                {
                    bRet = ReadFile(hFile, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

                    if (pImagTag->bEndian == BIG_ENDIAN)  pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);

                    bEndOfFile = (pImagTag->dwIfdOff != 0);
                }

                if (bEndOfFile)
                {
                    flag = false;
                    break;
                }
            }
        }

        if (flag)
        {
            pFaxOp->pagelen   = 0;
            CloseHandle(hFile);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            return 0; //表示没有数据可以发送了
        }
        break;

    case Fax_Page_DoI:
        if (pFaxOp->bFlag == TIFF) //for fax //added by xxh for sC-1435
            SetFilePointer(hFile, pImagTag->dwnextReadAddr, NULL, FILE_BEGIN);
        break;

    case Fax_Page_LoadPage:   //把数据进行打包或者装载
        pFaxOp->nPageNumSend++;

        if (pFaxOp->bFlag == TIFF)
		{
			//需要增加容错处理，added by newolf,2011.07.29
            if(PrepareTifTxPage(pFaxOp) == -1)
			{
				next_stat(pCh,S_FAX_Reset);
			}
		}//需要增加对fax的支持
        else if (pFaxOp->bFlag == FAX) //added by xxh for SC-1435
            PrepareTxFaxPage(pFaxOp);

        pFaxOp->curpagelen = pFaxOp->pagelen;

        break;
	//+++start+++ added by netwolf for 统一内存大小,2010.12.03
#ifdef CODEC_WITH_BLOCKS
	case Fax_Page_LoadBlock:
		if(pFaxOp->bFlag == TIFF)
			PartialPageHandle(pFaxOp);
		break;
#endif
	//+++ end +++ added by netwolf for 统一内存大小,2010.12.03
    case Fax_Page_PlusPage:
        pFaxOp->page_count ++;  //added by xxh for SsmFaxGetPage, 2004.4.5

        if (NO_EVENT != nEventWorkMode)//added by xxb,for 事件驱动,2004.09.08.
        {
            EventFilter(E_CHG_FaxPages, pCh->nAppCh, pFaxOp->page_count);
        }

        break;

        //+++added by xxh for RTN
    case Fax_Page_SubPage:
		{
			pFaxOp->page_count --;
		}
		
		break;
		
	case Fax_Page_End: //page end
        //if(pFaxOp->bFlag ==TIFF) //masked by xxh for SC-1435
		{
			if (pImagTag->pvImagBuf != NULL) //销毁用来发送的数据
			{
				pImagTag->pvImagBuf = (PVOID)GlobalFree((HGLOBAL)pImagTag->pvImagBuf); //added by xxh for 10f Fax, 2005.6.27
				pImagTag->pvImagBuf = NULL;
			}
		} //mjb 2003.01.03
		pFaxOp->PageSendStat = 1; //next page;
		break;

    case Fax_Page_Reset: //file end
        pFaxOp->PageSendStat = 0;
        pFaxOp->curpagelen  = 0;
        pFaxOp->pagelen   = 0;
        HaltTxFaxProcess(pFaxOp);
        break;
    default :
        break;
    }

    return 1;
}



BOOL ReadConfigFaxItem(LPSTR lpFile)
{
    LPCTSTR lpSec;
    lpSec = "Fax";

    Cfg.nFaxTxMode		= GetPrivateProfileInt(lpSec, "SendMode", 0, lpFile);
    Cfg.nFaxMaxSpeed	= GetPrivateProfileInt(lpSec, "MaxSpeed", 9600, lpFile);
    Cfg.nFaxRcvDisTime	= GetPrivateProfileInt(lpSec, "RcvDisTime", 4, lpFile);//added by xxh for more Dis Receive, 2006.9.5
	Cfg.nFaxRcvDCSTime  = GetPrivateProfileInt(lpSec, "RcvDcsTime", 7, lpFile);
    Cfg.nEcmFlag		= GetPrivateProfileInt(lpSec, "FaxEcmMode", 1, lpFile);//added by xxh for Support Ecm, 2006.11.23
	
	//+++start+++ added by netwolf for 支持v.34,2010.12.09
	if(Cfg.nFaxMaxSpeed > 14400)
		Cfg.nFaxType		= 1;
	else
		Cfg.nFaxType		= 2;
	//+++ end +++ added by netwolf for 支持v.34,2010.12.09	

    Cfg.nFlowRsdForRTN	= GetPrivateProfileInt(lpSec, "ResendForRTN", 0, lpFile);   //added by xxh for RTN
    Cfg.nFlowResetForRTN	= GetPrivateProfileInt(lpSec, "ResetRcvForRTN", 0, lpFile);  //added by xxh for RTN
    Cfg.nFlowKpPageForRTN	= GetPrivateProfileInt(lpSec, "KeepPageForRTN", 1, lpFile);  //added by xxh for RTN
    Cfg.nFlowPercentForRTN	= GetPrivateProfileInt(lpSec, "PercentageForRTN", 30, lpFile); //added by xxh for RTN
	Cfg.nFaxChStateFlag		= GetPrivateProfileInt(lpSec, "FaxStateEvn", 0, lpFile);	//代码优化
	Cfg.nFaxCodeMode	= GetPrivateProfileInt(lpSec, "FaxCodeMode", 2, lpFile);//缺省下支持MMR编码	
	
	Cfg.nV34OutputG3    = GetPrivateProfileInt(lpSec, "V34OutputG3", 0, lpFile);
	if(Cfg.nV34OutputG3 > 2 || Cfg.nV34OutputG3 < 0) Cfg.nV34OutputG3 = 0;	//保护一下	
	return TRUE;
}

//+++start+++ added by xxh for support ECm, 2007.2.1
BOOL Fax_TimeOut(PFAX_OP pFaxOp, DWORD dwClockCount)
{
    DWORD dw = dwClockCount - pFaxOp->dwStartTime; //added by xxh for Fax Fail Reason, 2008.1.4

    if (dw >= pFaxOp->dwWaitTime) return TRUE;

    return FALSE;
}

void Fax_SetStartTime(PFAX_OP pFaxOp, DWORD dwStartTime)
{
    pFaxOp->dwStartTime = dwStartTime;
}

//+++End+++  added by xxhf or support ECM, 2007.2.1

int  Fax_Init()
{
    if (nTotalFaxCh) return 0;

    for (int i = 0; i < Cfg.nTotalBoards; i++)
    {
        if (Board[i].nState != BS_USABLE)  continue;

        PCH_INFO pCh;

        PFAX_OP pFaxOp;

        for (int ch = 0; ch < Board[i].nMaxBoardCh; ch++)
        {
            pCh = &Board[i].pCh[ch];
            //soft-fax mjb 2002.08.21
			//+++start+++	added by xxh for 测试专用
			pCh->hFax = INVALID_HANDLE_VALUE;	//added by xxh for read dsp
			pCh->nFaxPoint = 0;
			//+++end+++		added by xxh for 测试专用
			//+++start+++ changed by netwolf for v.34, 2010.11.05
			pCh->FaxOp.bOpFaxV34 = 0;
			if(HwQueryOp(i, ch, HW_QUERY_OpFaxV34) == 1)
			{
				pCh->FaxOp.bOpFaxV34 = 1;
				pCh->FaxOp.ucFaxType = 1;
			}
			else if(pCh->nHwChType == FAX_CH || pCh->nHwChType == SOFTFAX_CH)
				pCh->FaxOp.ucFaxType = 2;
			else
			{
				pCh->FaxOp.ucFaxType = 0;
				continue ;
			}
			//+++ end +++ changed by netwolf for v.34, 2010.11.05
			
			
            pCh->nSsmFaxCheckEnd = -100;

            pFaxOp = &pCh->FaxOp;

            pFaxOp->FaxStat = S_FAX_Wait;

            pFaxOp->SubStat  = 0;

            pFaxOp->SubSubStat = 0;

            pFaxOp->PageRcvStat = 0;

            pFaxOp->PageSendStat = 0;

            pFaxOp->curpagelen = 0;

            pFaxOp->pagelen  = 0;

            pFaxOp->fax_handle = INVALID_HANDLE_VALUE; //added by xxh for support ECM, 2007.3.12

            pFaxOp->issend  = 0;

            pFaxOp->is_fine  = Cfg.nFaxTxMode;
			pFaxOp->wB4Flag  = 0;
			pFaxOp->callid[0] = 0;

            pFaxOp->station[0] = 0;

            pFaxOp->UserStop = 0;
			pFaxOp->ucStopLink = 0;
            pFaxOp->fax_error = 0;

            pFaxOp->mps_received = 0;

            pFaxOp->page_count = 0;

            pFaxOp->page_buf = (char *)LocalAlloc(LMEM_FIXED, BUF_SIZE);

            pFaxOp->addPnt  = 0; //add by mjb 2001.11.14

            pFaxOp->opPnt  = 0; //add by mjb 2001.11.14

            InitializeCriticalSection(&pFaxOp->Sec); //add by mjb 2001.11.14

            pFaxOp->bhangup = TRUE; //add by mjb 2001.11.14

            pFaxOp->ucMultiFax = 0; //added by xxh for multi fax, 2004.10.13

            pFaxOp->nCountPage = -1; //added by xxh for 增加指定页发送传真, 2003.4.15

            pFaxOp->bFaxToPhone = 0; //added by xxh phone_fax, 2003.7.23

            pFaxOp->bGetDis  = 0;  //added by xxh for fax send speed, 2005.6.15

            pFaxOp->EcmTab.bEcmOp = Cfg.nEcmFlag; //added by xxh for support ECM, 2006.11.23

            pFaxOp->EcmTab.bEcmFaxType = Cfg.nEcmFlag;//added by xxh for SC-1435

            //+++start+++ added by xxh for support 16C/Fax, 2007.11.1
            pFaxOp->bOpFax144 = HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_OpFax144);

            pFaxOp->bOpShutEcho = HwQueryOp(pCh->nBId, pCh->nBCh, HW_QUERY_OpFaxShutEcho);

            //+++End+++  added by xxh for support 16C/Fax, 2007.11.1

            //+++start+++ added by xxh for 10f fax
            pFaxOp->nClearInVoiceOnRxDT  = 100;

            //+++end+++  added by xxh for 10f fax
            pFaxOp->ucDcnReady = 0;  //added by xxh for Support 16C/Fax, 2007.11.2

            //用于传真bin跟踪
            //pCh->nFaxPoint = 0;      //added by xxh for support 30C_60C_FAX, 2007.12.18
            //pCh->hFaxDsp = INVALID_HANDLE_VALUE;  //added by xxh for support 30C_60C_FAX, 2007.12.18
            pFaxOp->wFaxDspStatus = 0; //added by xxh for Dsp Status
			pFaxOp->nEchoFlag	= -1;
            nTotalFaxCh++;
			pFaxOp->nPageStep	= Fax_Page_Idle;	//added by xxh for T6	
			pFaxOp->nPageRcvOk	= Page_Rcv_Idle;


			pFaxOp->nFaxEndReason = -1; 


			//该项只对非SHF卡或者说对只支持V.17及以下的板卡有效
			//if(pFaxOp->bOpFaxV34 && Cfg.nFaxType == 1)//masked by xxj for MN-556 通道速度分开设置 2012.09.18
			//if (pFaxOp->bOpFaxV34 && pFaxOp->nFaxTypePerCh == 1) //added by xxj for MN-556 通道速度分开设置 2012.09.18 
			//	pFaxOp->nOpFax_CodeMode = 2;
 			//else
			//通过代码发现，nOpFax_CodeMode对V34没什么影响
			pFaxOp->nOpFax_CodeMode = Cfg.nFaxCodeMode;

			//pFaxOp->ucSetChTypeFlag = 0;



			//+++start+++ added by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
			pFaxOp->EcmTab.MrData.pucBuf = (PUCHAR)GlobalAlloc(GMEM_FIXED, 65536 + 4096);
			if(pFaxOp->EcmTab.MrData.pucBuf == NULL) return -1;
			pFaxOp->EcmTab.MrData.pucNxt = pFaxOp->EcmTab.MrData.pucBuf;
#endif
			//+++ end +++ added by netwolf for 统一内存大小,2010.12.02

        }
    }


    if (nTotalFaxCh)
    {
#ifdef OS_MSWIN
        //faxtimer=timeSetEvent(40,10,FaxTimer,0,TIME_PERIODIC);
        pagetimer = timeSetEvent(500, 300, (LPTIMECALLBACK)T6PageHandle, 0, TIME_PERIODIC);	//added by xxh fr for T6
#elif defined(OS_LINUX)
        //faxtimer=timeSetEvent(40,10,(void*)FaxTimer,0,TIME_PERIODIC);
	    pagetimer=timeSetEvent(500,300,(void*)T6PageHandle,0,TIME_PERIODIC);
#endif
    }

    return 1;
}

void  Fax_Close(void)
{
    if (nTotalFaxCh == 0) return;

    if (nTotalFaxCh)
    {
        timeKillEvent(pagetimer);	//must kill timer! SC-4690
        //timeKillEvent(faxtimer);

        Sleep(100);

        for (int i = 0; i < Cfg.nTotalBoards; i++)
        {
            //soft-fax mjb 2002.08.21
            if (Board[i].nState != BS_USABLE) continue;

            /*   if( Board[i].nState != BS_USABLE
                || (HwGetBoardType( i ) != SHP_8MF
                && HwGetBoardType( i ) != SHF_8A_CT_PCI ))  continue; //modified by wangjiang 11.23
            */

            PCH_INFO pCh;

            PFAX_OP pFaxOp;

            for (int ch = 0; ch < Board[i].nMaxBoardCh; ch++)
            {
                pCh = &Board[i].pCh[ch];

                //soft-fax mjb 2002.08.21

                if (pCh->nHwChType != FAX_CH
                    && pCh->nHwChType != SOFTFAX_CH
					&& HwQueryOp(i, ch, HW_QUERY_OpFaxV34) != 1	//added by netwolf for v.34,2010.05.20
						)
                    continue;

                pFaxOp = &pCh->FaxOp;

                if (pFaxOp->page_buf)
                {
                    LocalFree(pFaxOp->page_buf);
                    pFaxOp->page_buf = NULL;
                }
				
				//+++start+++ added by netwolf for 统一内存大小,2010.12.02
#ifdef CODEC_WITH_BLOCKS
				pFaxOp->EcmTab.MrData.pucNxt = (PUCHAR)GlobalFree((HGLOBAL)	pFaxOp->EcmTab.MrData.pucNxt);
				pFaxOp->EcmTab.MrData.pucBuf = NULL;
#endif
				//+++ end +++ added by netwolf for 统一内存大小,2010.12.02
                //add by mjb 2001.11.14
                DeleteCriticalSection(&pFaxOp->Sec);
            }
        }
    }

    nTotalFaxCh = 0;
}

void Display_Msg(PFAX_OP pFaxOp, int msgno)
{
    strcpy(pFaxOp->MsgBuf, fax_msgs[msgno]);    // set the address
}

UCHAR Reverse_Byte(UCHAR value)   // byte to reverse
{
    int j;
    UCHAR tmp = 0;

    for (j = 0;j < 8;j++)
    {
        if ((value >> j)&1)
            tmp |= (1 << (7 - j));
    }

    return(tmp);                              // .. and return it
}

void Reverse_Bytes(UCHAR *str, int    len)
{
    while (len--)                               // while there are bytes..
    {
        *str = Reverse_Byte(*str);             // .. reverse the bits
        str++;                                 // .. next byte
    }
}

//+++start+++ added by xxh for support ECM, 2007.2.5
void InitFaxPara(PFAX_OP pFaxOp)
{

    int i;
    pFaxOp->dwRRT5   = 0; //added by xxh for 240D for Fax, 2008.2.28
    pFaxOp->nTrainFlag  = 0; //added by xxh Canada Fax Train, 2008.2.8
    pFaxOp->nFaxEndReason  = -1; //added by xxh for Fax Fail Reason, 2008.1.4
    pFaxOp->nRcvDisTimes = 0; //dis接收-发送次数累计器
    pFaxOp->nDcsTimes  = 0; //dcs接收-发送次数累计器
    pFaxOp->ucMCF_Mps  = 0; //rcvPage重新接收的次数
    pFaxOp->nCTCFlag  = 0; //added by xxh for Ganada Fax, 2008.2.18
    pFaxOp->wFaxDspStatus = 0; //added by xxh for Ganada Fax, 2008.2.18//初始化dsp状态量
    pFaxOp->ucDcnReady  = 0; //added by xxh for SC-847, 2008.5.6
	pFaxOp->nPageTime   = 0;
	pFaxOp->n2Dimensional = MH_CODE;
	//+++start+++ added by netwolf for v.34,2010.11.02
	pFaxOp->nHighSpeed = 0;
	pFaxOp->nLowSpeed = 0;
	pFaxOp->chDlePairFlag = 0;
	pFaxOp->speed         = 0;
	//+++ end +++ added by netwolf for v.34,2010.11.02
	pFaxOp->bNextPageDif = 0;
    for (i = 0; i < 256; i++)
    {
        pFaxOp->EcmTab.pRSEcm[i].pReSend  = NULL;
        pFaxOp->EcmTab.pRSEcm[i].nDataLen = 0;
    }

    for (i = 0; i < MAXEcmPartialNum; i++)
        pFaxOp->EcmTab.ppSendBuf[i] = NULL;

    pFaxOp->EcmTab.ucPartialFlag = For_Page;

}

void ResetEcmRcvPara(PFAX_OP pFaxOp, int nFrame)
{
    memset(pFaxOp->EcmRcv.ucCRC, 0xFF, 32);
    memset(pFaxOp->EcmRcv.pCheckFlag, 1, 256); //default : fail
    //if(pFaxOp->EcmTab.pRSEcm != NULL)
    //ReleaseRSEcm(&pFaxOp->EcmTab, nFrame);
    pFaxOp->EcmRcv.ucRcvPage = 0;
    pFaxOp->EcmRcv.ucRcvBlock = 0;
    pFaxOp->EcmRcv.ucRcvFrame = 0;
    pFaxOp->EcmRcv.nStartFrame = 0;
    pFaxOp->EcmRcv.ucReRcvTimes = 0;
}

void ClearEcmRSBuf(PFAX_OP pFaxOp)
{
    if (pFaxOp->EcmTab.pucRSBuf != NULL)
    {
        pFaxOp->EcmTab.pucRSBuf = (PUCHAR)GlobalFree((HGLOBAL)pFaxOp->EcmTab.pucRSBuf);
        pFaxOp->EcmTab.pucRSBuf = NULL;
        pFaxOp->EcmTab.nRSBufLen = 0;
    }
}

void ResetEcmSendPara(PFAX_OP pFaxOp, int nFrame)
{
    //ReleaseRSEcm(&pFaxOp->EcmTab, nFrame);
    //ClearEcmRSBuf(pFaxOp);
    pFaxOp->EcmTab.nErrFrame = 0;
    pFaxOp->EcmTab.nRSTimes  = 0;
    pFaxOp->EcmTab.nEcmCTCTimes = 0;
}

void CheckEcmPartialPage(PFAX_OP pFaxOp, UCHAR rc)
{

    if (!rc) pFaxOp->EcmTab.ucPartialFlag = For_Partial; //一页传真还没有完成
    else pFaxOp->EcmTab.ucPartialFlag = For_Page; //一页传输已经完成
}

//+++end++++ added by xxh for support ECM, 2007.2.5


int Init_Modem(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    char ch;
    DWORD dwReset;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        HwClearTxBuf(pCh->nBId, pCh->nBCh); //清理传真数据传输管道
        HwClearRxBuf(pCh->nBId, pCh->nBCh); //清理传真数据传输管道
        Display_Msg(pFaxOp, 1);    // show message

        pFaxOp->EcmTab.bEcmOp = pFaxOp->EcmTab.bEcmFaxType; //added by xxh for SC-1435

        if (pFaxOp->bFlag == FAX)pFaxOp->EcmTab.bEcmOp = 0; //FAx格式不支持ECM

        InitFaxPara(pFaxOp);
        pFaxOp->nMCFTimes = 0; //added by xxh for song da du
        pFaxOp->ucFaxEnd = 0; //added by xxh for 软传真支持4路, 2004.2.9 //ssmfaxchkend输出3，表示传真数据已经收发完成
        pFaxOp->bGetDis  = 0;
		pFaxOp->nPageStep	= Fax_Page_Idle;		//added by xxh for T6
        pFaxOp->EcmTab.bEcmConnect = FALSE; //added by xxh for support ECM, 2006.11.23
        dwReset = 0x5678;
		//+++start+++ changed by netwolf for SHF卡没有真实的传真通道，需要找到对应的语音通道，2011.04.05
		if(pCh->nBoardModel != SSM_SHF_4D_PCI)
			HwSendMsgToSys(DLLCMD_SetFaxChReset, pCh->nBId, pCh->nBCh,
						   4, (PUCHAR)(&dwReset), &csThreadLock);
		else
		{
			if(pCh->BusOp.nBindCh != -1)
				HwSendMsgToSys(DLLCMD_SetFaxChReset, pCh->nBId, pCh->BusOp.nBindCh,
 						   4, (PUCHAR)(&dwReset), &csThreadLock);
		}
		//+++ end +++ changed by netwolf for SHF卡没有真实的传真通道，需要找到对应的语音通道，2011.04.05
        next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, NULL, FAX_RESET, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 0;
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, "\r");
            start_wait(pFaxOp, ClockCount, FAX_TimeOut400); //added by xxh for 40ms t0 24ms, 2005.12.07
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        return S_FAX_ROUND;

    case Fax_Step_2:

        if (Fax_TimeOut(pFaxOp, ClockCount)) //added by xxh for support ECM, 2007.2.1
        {
            next_substat(pFaxOp);
            return S_FAX_ROUND;     // a. yes .. exit now
        }

        if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &ch) != 0)  // q. any characters?
            Fax_SetStartTime(pFaxOp, ClockCount);//for support ECM //restart timeout

        return S_FAX_ROUND;                         // .. kill any receive messages

    case Fax_Step_3:
        Display_Msg(pFaxOp, 22);

        if (pFaxOp->issend)
        {
            PageSendHandler(pCh, Fax_Page_Init);//added by xxh for support ECM
            return S_FAX_PhaseB;    //added by xxh for support ECM
        }
        else
        {
            PageRcvHandler(pCh, Fax_Page_Init); //added by xxh for support ECM
            strcpy(pFaxOp->msgbuf, FAX_ATA); //转入发F2信号
        }

        next_substat(pFaxOp);     //转入接收流程

        return  S_FAX_ROUND;

    case Fax_Step_4://接收传真
        //Dsp只发送3s的F2，然后进入Send dis  //modified by xxh for Fax Fail Reason, 2008.1.4
        rc = wait_for(pCh, pFaxOp->msgbuf, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000); //发送F2 Tone

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 0; //added by xxh for Fax Fail Reason, 2008.1.4
            pFaxOp->EcmRcv.ucGetCTC = 0;
            pFaxOp->ucEopReceived = 0; //added by xxh for 软传真收DCN, 2004.3.4
            pFaxOp->connected = 1;
            pFaxOp->waittimes = 0;
            pFaxOp->ucMCF_Mps = 0; //added by xxh for 软传真收DCN, 2004.3.4
            pFaxOp->dis_received = 0;
            pFaxOp->ImagTag.nPrintTime = 40;
            return S_FAX_PhaseB;
        }

        return rc;
    }

    return S_FAX_ROUND;
}

int Send_DIS(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    int     i, j;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        memset(pFaxOp->msg.hmsg.data, ' ', 20);

        if (pFaxOp->station != NULL)                        // q. station ID set?
        {             // a. yes ..
            i = strlen(pFaxOp->station);                    // get station ID length
            i = i > 20 ? 20 : i;       // max ID length = 20

            for (j = 0; i--;)  pFaxOp->msg.hmsg.data[j++] =  pFaxOp->station[i];
        }

        pFaxOp->msg.hmsg.addr   = FAX_ADDR;     // set the address field

        pFaxOp->msg.hmsg.ctl_fld  = FAX_CTL | NON_FINAL;      // .. and the control field
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_CSI;    // .. and fax control field
        pFaxOp->msg.hmsg.data[20]  = DLE;      // .. add DLE
        pFaxOp->msg.hmsg.data[21]  = ETX;      // .. and ETX

        Reverse_Bytes(pFaxOp->msg.cmsg, 3);                 // reverse the bits
        next_substat(pFaxOp);

        if (pFaxOp->connected)
        {
            next_substat(pFaxOp);
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_SILENT, FAX_OK, FAX_ERR, FAX_TimeOut600);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 0;
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_DisTimes(pFaxOp, Fax_End_Send_Dis);
        }

        return rc;

    case Fax_Step_3:
        Display_Msg(pFaxOp, 4);                   // update status again
        HwWriteTxBuf(pCh->nBId, pCh->nBCh, 25, (char*)pFaxOp->msg.cmsg);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_4:
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            Display_Msg(pFaxOp, 5);                   // update status again
            pFaxOp->dcs_msg[0] = 0;

            //if (Cfg.nFaxMaxSpeed >= 14400 || Cfg.nFaxMaxSpeed == 12000) //added by xxh for send 14400, 2004.12.22 
			if (pFaxOp->nFaxMaxSpeedPerCh >= 14400 || pFaxOp->nFaxMaxSpeedPerCh == 12000)	//added by xxj for MN-556 通道速度分开设置 2012.09.18
            {
                if (pFaxOp->bOpFax144) //支持14400速率的传真接收
                    pFaxOp->dcs_msg[1] = 0x76; //2400to 14400  modify by lgr; 2006.11.2
                else
                    pFaxOp->dcs_msg[1] = 0x72;
            }
            //else if (Cfg.nFaxMaxSpeed == 9600 || Cfg.nFaxMaxSpeed == 7200)	//masked by xxj for MN-556 通道速度分开设置 2012.09.18
			else if (pFaxOp->nFaxMaxSpeedPerCh == 9600 || pFaxOp->nFaxMaxSpeedPerCh == 7200) //added by xxj for MN-556 通道速度分开设置 2012.09.18
                pFaxOp->dcs_msg[1] = 0x72;
            else
                pFaxOp->dcs_msg[1] = 0x52;  //2400 to 4800

            if (!pFaxOp->EcmTab.bEcmOp)
            {
                //pFaxOp->dcs_msg[2] = 0x26;  //added by xxh for 传真成功率问题, 2005.8.23
				pFaxOp->dcs_msg[2] = 0xae;		//增加B4支持
                for (i = 3; i--; pFaxOp->msg.hmsg.data[i] = pFaxOp->dcs_msg[i]);
            }
            else
            {
                //+++start+++ added by xxh for support ECM, 2006.11.23
                //开启最后一个bit 0--> 1，增加一个8Bit组
                //pFaxOp->dcs_msg[2] = 0x27; //表示后面还有数据，support ECM
				pFaxOp->dcs_msg[2] = 0xaf;	//增加B4接收支持


                //新增8 Bit 组，支持256Bytes 模式的 ECM接收
				pFaxOp->dcs_msg[3] = 0x20;
				if(pFaxOp->nOpFax_CodeMode == MMR_CODE) //去掉MR接收能力
				{
					pFaxOp->dcs_msg[3] |= 0x02;				//T.6能力
					//pFaxOp->dcs_msg[1] |= 0x01;				//二维编码能力
				}
				else if(pFaxOp->nOpFax_CodeMode == MR_CODE)	
				{
					//pFaxOp->dcs_msg[1] |= 0x01;				//二维编码能力
				}
                for (i = 4; i--; pFaxOp->msg.hmsg.data[i] = pFaxOp->dcs_msg[i]);
				//DbgPrint("Send Dis CodeMode=%d msg[3] = 0x%x",
				//	pFaxOp->nOpFax_CodeMode,pFaxOp->msg.hmsg.data[3]);
                //+++end+++  added by xxh for suport ECM, 2006.11.23
            }

            pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field

            pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;      // .. and the control field
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_DIS;                // .. and fax control field

            if (!pFaxOp->EcmTab.bEcmOp)
            {
                pFaxOp->msg.hmsg.data[3] = DLE;
                pFaxOp->msg.hmsg.data[4] = ETX;
                Reverse_Bytes(pFaxOp->msg.cmsg, 6);
                HwWriteTxBuf(pCh->nBId, pCh->nBCh, 8, (char*) pFaxOp->msg.cmsg);
            }
            else  //+++start+++ added by xxh for support ECM, 2006.11.23
            {
                pFaxOp->msg.hmsg.data[4] = DLE;
                pFaxOp->msg.hmsg.data[5] = ETX;
                Reverse_Bytes(pFaxOp->msg.cmsg, 7);
                HwWriteTxBuf(pCh->nBId, pCh->nBCh, 9, (char*) pFaxOp->msg.cmsg);
                //+++end+++  added by xxh for support ECM, 2006.11.23
            }

            next_substat(pFaxOp);

            return S_FAX_ROUND;
        }

        //+++start+++added by xxh for phone_fax, 2003.7.23
        if (rc == S_FAX_Reset)
        {
            return Fax_DisTimes(pFaxOp, Fax_End_Send_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
            //pFaxOp->bFaxToPhone = 1;  //masked by xxh for Fax Fail Reason, 2008.1.4
        }

        //+++end+++added by xxh for phone_fax, 2003.7.23
        return rc;

    case Fax_Step_5:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut4000);

        if (rc == S_FAX_OK)
        {
            pFaxOp->dcs_received = 0;
            return S_FAX_RcvDCS;
        }

        //+++start+++added by xxh for phone_fax, 2003.7.23
        if (rc == S_FAX_Reset)
        {
            return Fax_DisTimes(pFaxOp, Fax_End_Send_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
            //pFaxOp->bFaxToPhone = 1;
        }

        //+++end+++added by xxh for phone_fax, 2003.7.23
        return rc;
    }

    return S_FAX_ROUND;
}

int Rcv_DCS(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;//added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.len = 0;         // initialize length
        pFaxOp->nxtchar  = (char *) pFaxOp->msg.cmsg;   // .. and next receive pointer
        pFaxOp->chDleFlag = FALSE;
        HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);
        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0;//用次多次握手//added by xxh for 软传真支持4路, 2004.2.9
            start_wait(pFaxOp, ClockCount, FAX_TimeOut5000);//added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_RcvDcsTimes(pFaxOp); //added by xxh for Fax Fail Reason, 2008.1.4
        }
        return rc;

	case Fax_Step_2:
		rc= Read_Hmsg( pCh);
		if(rc == -1)
		{
			return Fax_RcvDcsTimes(pFaxOp);					//added by xxh for Fax Fail Reason, 2008.1.4
			//sprintf(pFaxOp->MsgBuf,"Read Hmsg Error");	//added by xxh for Fax Fail Reason, 2008.1.4
			//pFaxOp->bFaxToPhone = 1;	
			//return S_FAX_Reset;
		}
	//	else if(rc == 1)
	//	else
	//		return S_FAX_ROUND;


	//case Fax_Step_3:
	//	rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);
		else if(rc == S_FAX_OK)
		{
			HwClearRxBuf(pCh->nBId, pCh->nBCh);
			rc=Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            if(pFaxOp->msg.hmsg.addr == 0xff 
				|| pFaxOp->msg.hmsg.ctl_fld == 0x03
				|| pFaxOp->msg.hmsg.ctl_fld == 0x13)
			{
			}
			else
			{
				Set_SubStat(pFaxOp, Fax_Step_1);
				return S_FAX_ROUND;
			}

			switch(rc & 0x7f)						// process based on message type
			{
			char dcs;
			//+++start+++	added by xxh for Fax Fail Reason, 2008.1.4
			case FAX_FCF_CRP:
				return Fax_RcvDcsTimes(pFaxOp);
			case FAX_FCF_DIS:
				pFaxOp->nFaxEndReason = Fax_End_Rcv_Dis;
				pFaxOp->bFaxToPhone   = 1;
				return S_FAX_Reset;
			//+++end+++		added by xxh for Fax Fail Reason, 2008.1.4
			case FAX_FCF_TSI:						// called subscriber ID
				Display_Msg(pFaxOp, 6);				// update the status
				char i;
				pFaxOp->msg.hmsg.data[20] = 0;
				for(i = 0; i < 20; i++)
					pFaxOp->callid[i] = pFaxOp->msg.hmsg.data[19-i];
				pFaxOp->callid[20] = 0;
				break;

			case FAX_FCF_NSF:						// Non-standard facilities
				Display_Msg( pFaxOp,8);             // update the status
				break;

			case FAX_FCF_DCS:						// diwital information signal
				Display_Msg( pFaxOp,7);				// update the status
				dcs=Reverse_Byte(pFaxOp->msg.hmsg.data[1]);
				pFaxOp->dcs_received = 1;
				if(dcs&0x02)	pFaxOp->rcv_fine = 1;
				else			pFaxOp->rcv_fine = 0;

				if(dcs & 0x1)	pFaxOp->n2Dimensional = MR_CODE;
				else			pFaxOp->n2Dimensional = MH_CODE;
				//if(pFaxOp->msg.hmsg.data[3] & 0x2) pFaxOp->n2Dimensional = MMR_CODE;				
				//DbgPrint("#%d Rcv DCS 2D %d", pCh->nAppCh, pFaxOp->n2Dimensional);				

				switch ((dcs>>2) & 0xf)             // select initial pFaxOp->speed
				{
				// V.17
				case 0x1: pFaxOp->speed = 144;
					break;
				case 0x2: pFaxOp->speed = 145;     //V.33 a. yes .. set pFaxOp->speed
					break;
				case 0x5:
					pFaxOp->speed = 120;
					break;
				case 0x6:
					pFaxOp->speed = 121;            //V.33 a. yes .. set pFaxOp->speed
					break;
				case 0x8:
					pFaxOp->speed = 96;				//v.29 9600
					break;
				case 0x9:	//added by xxh for support v.17		
					pFaxOp->speed = 97;				//V.17 9600
					break;
				case 0xc:
					pFaxOp->speed = 72;				//V.29 7200
					break;
				case 0xd:	//added by xxh for support v.17
					pFaxOp->speed = 73;				//V.17 7200
					break;
				case 0x4:                     // q. pFaxOp->speed 4800?
					pFaxOp->speed = 48;            // a. yes .. set pFaxOp->speed
					break;
				case 0x0:                     // q. pFaxOp->speed 2400?
					pFaxOp->speed = 24;            // a. yes . set pFaxOp->speed
					break;
				default :
					break;
				}
				//DebugMsg("dcs= %d speed %d",(dcs>>2) & 0xf, pFaxOp->speed);
				//+++start+++	added by xxh for support ECM, 2006.11.23
				if(pFaxOp->EcmTab.bEcmOp){
					dcs = pFaxOp->msg.hmsg.data[3];
					if(dcs & 0x4)	pFaxOp->EcmTab.bEcmConnect	= TRUE;
					else			pFaxOp->EcmTab.bEcmConnect	= FALSE;
					//if(dcs & 0x8)	pFaxOp->EcmTab.nEcmPackSize = 64;
					//else			
					pFaxOp->EcmTab.nEcmPackSize = 256;
					if(pFaxOp->msg.hmsg.data[3] & 0x40) pFaxOp->n2Dimensional = MMR_CODE;
					if(pFaxOp->EcmTab.bEcmConnect)
					{
						if(pFaxOp->n2Dimensional > pFaxOp->nOpFax_CodeMode)
						{
							pFaxOp->bFaxToPhone = 1;
							pFaxOp->nFaxEndReason = Fax_End_Wrong_DCS;
							return S_FAX_Reset;
						}
						AllocMemForRSEcm(&pFaxOp->EcmTab, 256, pFaxOp->EcmTab.nEcmPackSize);
					}
				}
				else{
					pFaxOp->EcmTab.bEcmConnect	= FALSE;
					pFaxOp->EcmTab.nEcmPackSize = -1;
				}
				
				dcs=Reverse_Byte(pFaxOp->msg.hmsg.data[2]);
				if((dcs >> 6) != 0) pFaxOp->wB4Flag = 1;
				else				pFaxOp->wB4Flag = 0;

//				DbgPrint("Rcv B4flag %d", pFaxOp->wB4Flag);
				//DbgPrint("RcvDCS data[3] = 0x%x", pFaxOp->msg.hmsg.data[3]);
				//DbgPrint("#%d Rcv DCS 2D %d", pCh->nAppCh, pFaxOp->n2Dimensional);	
				//+++end+++		added by xxhfor support ECM, 2006.11.23
				break;
			default :
				pFaxOp->bFaxToPhone = 1;	//added by xxh for sandi fax, 2005.9.25
				pFaxOp->nFaxEndReason = Fax_End_Unknown_Frame;
				return S_FAX_Reset;
			}

			rc = Reverse_Byte(pFaxOp->msg.hmsg.ctl_fld);          // reverse the bits
			if(rc==FAX_CTL_FF)    // q. final frame?
			{
				if(!pFaxOp->dcs_received )
				{
					pFaxOp->bFaxToPhone = 1;				//added by xxh for Fax Fail Reason, 2008.1.4
					pFaxOp->nFaxEndReason = Fax_End_No_Dcs;	//added by xxh for Fax Fail Reason, 2008.1.4
					return S_FAX_Reset;
				}
				else
				{
					//soft-fax mjb 2002.08.21
	   				//sprintf(pFaxOp->msgbuf,FAX_RX_DATA,pFaxOp->speed);
					switch( pFaxOp->speed )
					{
					case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24); break;
					case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48); break;
					case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72); break;
					case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96); break;
						//DebugMsg("dcs Write 9600 Order");break;
					case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72L);break;	
					case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96L); break;
					case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L);break;	//support ECM
					case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L);break;	//supoprt ECM
					case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L);break;	//support ECM
					case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L);break;	//supoprt ECM
					}
					//DbgPrint("dcs write tran %d", pFaxOp->speed );
					HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);
 					return S_FAX_Train;
				}
			}
			else
				return S_FAX_RcvDCS;
		}
		else  return S_FAX_ROUND;
		//+++start+++added by xxh for phone_fax, 2003.7.23
		//if(rc == S_FAX_Reset)			
		//{
		//	return Fax_RcvDcsTimes(pFaxOp);		//added by xxh for Fax Fail Reason, 2008.1.4
			//pFaxOp->bFaxToPhone = 1;	
		//}
		//+++end+++added by xxh for phone_fax, 2003.7.23
		//return rc;
	}
	return S_FAX_ROUND;
}

int SendFtt(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for Fax Fail Reason, 2008.1.4

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 30);
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_FTT;
        pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;      // .. and the control field
        pFaxOp->msg.hmsg.data[0]  = DLE;                     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  = ETX;                     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);                 // reverse the bits
        //next_substat( pFaxOp );      //masked by xxh for Fax Fail Reason, 2008.1.4
        Set_SubStat(pFaxOp, Fax_Step_5);    //added by xxh for Fax Fail Reason, 2008.1.4
        start_wait(pFaxOp, ClockCount, FAX_TimeOut280); //added by xxh for Fax Fail Reason, 2008.1.4
        return S_FAX_ROUND;
        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
    case Fax_Step_5:

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            Set_SubStat(pFaxOp, Fax_Step_1);
        }

        return S_FAX_ROUND;

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Ftt_Fail;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_2:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            pFaxOp->dcs_received = 0;

            if (pFaxOp->speed == 24)
            {
                //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_Train_Fail;
                //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
                return S_FAX_Reset;
            }
            else
                return S_FAX_RcvDCS;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Ftt_Fail;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    default :
        return S_FAX_ROUND;
    }
}

int SendCfr(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for Fax Fail Reason, 2008.1.4

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 28);
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_CFR;
        pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;      // .. and the control field
        pFaxOp->msg.hmsg.data[0] =   DLE;                     // .. add DLE
        pFaxOp->msg.hmsg.data[1] =   ETX;                     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);                 // reverse the bits
        //next_substat( pFaxOp );      //masked by xxh for Fax Fail Reason, 2008.1.4
        Set_SubStat(pFaxOp, Fax_Step_5);    //added by xxh for Fax Fail Reason, 2008.1.4
        start_wait(pFaxOp, ClockCount, FAX_TimeOut280); //added by xxh for Fax Fail Reason, 2008.1.4
        return S_FAX_ROUND;
        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
    case Fax_Step_5:

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            Set_SubStat(pFaxOp, Fax_Step_1);
        }

        return S_FAX_ROUND;

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*) pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Cfr_Fail;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_2:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut4000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            //soft-fax mjb 2002.08.21
            //sprintf(pFaxOp->msgbuf,FAX_RX_DATA,pFaxOp->speed);
            switch (pFaxOp->speed)
            {
            case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24);  break;
            case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48);  break;
            case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72);  break;
            case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96);  break;
            case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72S); break;
            case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96S); break;
            case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120S); break;//added by lgr for 14400 receive, 2006.10.9
            case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144S); break;//added by lgr for 14400 receive, 2006.10.9
            case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L); break;//added by xxh for Fax Fail Reason, 2008.1.4
            case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L); break;
            }

            pFaxOp->nTrain = 7777;  //support ECM

            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);
            ResetEcmRcvPara(pFaxOp, 256);
            //PageRcvHandler(pCh, Fax_Page_Start); //support ECM //masked by xxh for SC-1435

            if (InitFaxFileHead(pFaxOp) == 0)
            {
                pFaxOp->nFaxEndReason = Fax_Write_File_Error;
                pFaxOp->bFaxToPhone  = 1; //目前先把bFaxToPhone定为出错标志
                return S_FAX_Reset; // return S_FAX_PhaseE;
            }

            PageRcvHandler(pCh, Fax_Page_Start); //support ECM //added by xxh for SC-1435

            return S_FAX_PhaseC;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Cfr_Fail;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    default :
        return S_FAX_ROUND;
    }
}

//+++start+++ added  by xxh for RTN
int  Send_RTN(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;   //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_RTN;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut72); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }
        else if (rc == S_FAX_Reset)
        {
            /*if(pFaxOp->nMCFTimes++ < 3)
            {
             pFaxOp->SubStat = 0;
             pFaxOp->bFaxToPhone = 0;
             return S_FAX_ROUND;
            }
            pFaxOp->bFaxToPhone = 1;*/ //added by xxh for Fax Fail Reason, 2008.1.4
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_RTN_Fail); //added by xxh for Fax Fail Reason, 2008.1.4
        }

        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            return S_FAX_RcvDCS;
        }
        else if (rc == S_FAX_Reset)
        {
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_RTN_Fail); //added by xxh for Fax Fail Reason, 2008.1.4
            /*if(pFaxOp->nMCFTimes++ < 3)
            {
             pFaxOp->SubStat = 0;
             pFaxOp->bFaxToPhone = 0;
             return S_FAX_ROUND;
            }
            pFaxOp->bFaxToPhone = 1; */ //masked by xxh for Fax Fail Reason, 2008.1.4
        }

        return rc;


    default:
        return S_FAX_ROUND;
    }

}

//+++end+++  added by xxh for RTN


int Send_MCF(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;   //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_MCF;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        //start_wait(pFaxOp, ClockCount, FAX_TimeOut72); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        //if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            //added by xxh for Eicon fax, 2005.10.25
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }
        else if (rc == S_FAX_Reset)
        {
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_MCF_Fail); //added by xxh for Fax Fail Reason, 2008.1.4
        }
        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
			//DbgPrint("#%d mps %d", pCh->nAppCh, pFaxOp->mps_received);
            if (pFaxOp->mps_received == 0)
            {
                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
                return S_FAX_NextPage;
            }
			else if(pFaxOp->mps_received == 2)
			{
				pFaxOp->connected = 0;
				return S_FAX_PhaseB;								
			}
            else
            {
                pFaxOp->mps_received = 0;
                //soft-fax mjb 2002.08.21

                switch (pFaxOp->speed)
                {
                case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24);  break;
                case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48);  break;
                case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72);  break;
                case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96);  break;
                case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96S); break; //added by xxh for support V.17
                case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72S); break;
                case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120S); break; //added by lgr for 14400 receive, 2006.10.9
                case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144S); break; //added by lgr for 14400 receive, 2006.10.9
                case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L); break; //support ECM
                case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L); break; //supoprt ECM
                }

                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);

                return S_FAX_PhaseC;
            }
        }
        else if (rc == S_FAX_Reset)
        {
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_MCF_Fail); //added by xxh for Fax Fail Reason, 2008.1.4
            /*if(pFaxOp->nMCFTimes++ < 3)
            {
             pFaxOp->SubStat = 0;
             pFaxOp->bFaxToPhone = 0;
             return S_FAX_ROUND;
            }
            pFaxOp->bFaxToPhone = 1;*///masked by xxh for Fax Fail Reason, 2008.1.4
        }

        return rc;


    default:
        return S_FAX_ROUND;
    }
}


//+++Start+++ added by xxh for support ECM, 2007.1.29

int ECM_Send_CTR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;   //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 48);
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_CTR;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        pFaxOp->EcmRcv.ucGetCTC  = 1;
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut400); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (Fax_TimeOut(pFaxOp, ClockCount))  next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            //added by xxh for Eicon fax, 2005.10.25
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_CTR_Fail);

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->mps_received = 0;
            pFaxOp->nTrain   = 9999; //support Ecm

            switch (pFaxOp->speed)
            {
            case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24);  break;
            case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48);  break;
            case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72);  break;
            case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96);  break;
                //+++start+++ masked by xxh for Ganada Fax, 2008.2.18
                //case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96S); break; //added by xxh for support v.17
                //case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72S); break;
                //case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120S); break; //added by lgr for 14400 receive, 2006.10.9
                //case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144S); break; //added by lgr for 14400 receive, 2006.10.9
                //+++end+++  masked by xxhfor Ganada Fax, 2008.2.218

                //+++start+++ added by xxh for Ganada Fax, 2008.2.18
            case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96L); break; //added by xxh for support v.17
            case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72L); break;
            case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L); break; //added by lgr for 14400 receive, 2006.10.9
            case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L); break; //added by lgr for 14400 receive, 2006.10.9
                //+++end+++  added by xxh for Ganada Fax, 2008.2.18

            case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L); break;//added by xxh for Fax Fail Reason, 2008.1.4
            case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L); break;
            }

            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);

            return S_FAX_PhaseC;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_CTR_Fail);

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    default:
        return S_FAX_ROUND;
    }
}

int ECM_Send_ERR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;   //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 46);
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_ERR;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut400); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (Fax_TimeOut(pFaxOp, ClockCount))  next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            //added by xxh for Eicon fax, 2005.10.25
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_ERR_Fail);

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            if (pFaxOp->ucEopReceived)
            {
                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
                return S_FAX_NextPage;
            }
            else
            {
                pFaxOp->nTrain   = 1111; //support Ecm
                pFaxOp->mps_received = 0;

                switch (pFaxOp->speed)
                {
                case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24);  break;
                case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48);  break;
                case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72);  break;
                case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96);  break;
                case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96S); break; //added by xxh for support v.17
                case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72S); break;
                case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120S); break; //added by lgr for 14400 receive, 2006.10.9
                case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144S); break; //added by lgr for 14400 receive, 2006.10.9
                case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L); break;//added by xxh for Fax Fail Reason, 2008.1.4
                case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L); break;
                }

                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);

                return S_FAX_PhaseC;
            }
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_ERR_Fail);

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    default:
        return S_FAX_ROUND;
    }
}


int Ecm_Send_PPR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
    int  i;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_PPR;
        pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;   // .. and the control field

		//+++start+++ changed by netwolf 可能会碰到0x10,需要用0x10 0x10替代，2010.11.17
        for (i = 0,pFaxOp->nMsgLen = 0; i < 32; i++)
        {
            pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = pFaxOp->EcmRcv.ucCRC[i];
			if(pFaxOp->EcmRcv.ucCRC[i] == 0x10)
				pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = pFaxOp->EcmRcv.ucCRC[i];
        }

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++]  =   DLE;     // .. add DLE

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++]  =   ETX;     // .. and ETX
		//+++ end +++ changed by netwolf 可能会碰到0x10,需要用0x10 0x10替代，2010.11.17
		
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits

        next_substat(pFaxOp);
        //start_wait(pFaxOp, ClockCount, FAX_TimeOut72); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        //if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
			//changed by netwolf 可能会碰到0x10,需要用0x10 0x10替代，2010.11.17
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 3 + pFaxOp->nMsgLen, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++Start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_PPR_Fail); //addded by xxh for Fax Fail Reason, 20081.1.4
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {

            if (pFaxOp->EcmRcv.ucReRcvTimes % 4 == 0)
            {
                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
                return S_FAX_NextPage;
            }
            else
            {
                pFaxOp->mps_received = 0;
                pFaxOp->nTrain   = 8888; //support Ecm
                //pFaxOp->ucMCF_Mps = 1; //added by xxh for 软传真支持4路, 2004.2.9
                //soft-fax mjb 2002.08.21
                //sprintf(pFaxOp->msgbuf,FAX_RX_DATA,pFaxOp->speed);

                switch (pFaxOp->speed)
                {
                case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24); break;
                case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48); break;
                case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72); break;
                case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96); break;
                case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96S); break; //added by xxh for support v.17
                case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72S); break;
                case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120S); break; //added by lgr for 14400 receive, 2006.10.9
                case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144S); break; //added by lgr for 14400 receive, 2006.10.9
                case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L); break;//added by xxh for Fax Fail Reason, 2008.1.4
                case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L); break;
                }

                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);

                //return S_FAX_PhaseC;
                return S_FAX_PhaseC;
            }
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
            return Fax_SendHDLCTimes(pFaxOp, Fax_Step_0, Fax_End_PPR_Fail);

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;


    default :
        return S_FAX_ROUND;
    }
}

//+++end+++  added by xxh for support ECM, 2007.1.29


int RcvTrain(PCH_INFO pCh)
{
    char ru;
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        sprintf(pFaxOp->MsgBuf, "speed=%d00", pFaxOp->speed);
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut8000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            sprintf(pFaxOp->MsgBuf, "Start Rcv TCF %d00", pFaxOp->speed);
            pFaxOp->trainerror = 0;
            pFaxOp->nTrain  = 0; //需要改进 变量的重用性
            pFaxOp->nNoDataCnt = 0;
            pFaxOp->dwRcvBreakCnt = 0; //added by xxh for Ganada Fax Ok, 2008.2.28
            pFaxOp->chDleFlag   = 0; //added by xxh for Ganada Fax, 2008.2.18
            pFaxOp->nTrainFlag  = 0; //added by xxh for Canada Fax Train, 2008.2.28
            start_wait(pFaxOp, ClockCount, FAX_TimeOut5000);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_No_Train;
        }

        //+++End+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_1:   //wait for first char
        if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &ru) != 0)
        {
            //if(ru != 0) pFaxOp->trainerror++;
            //pFaxOp->dwRcvBreakCnt = 1;//added by xxh for Ganada Fax Ok, 2008.2.28
            next_substat(pFaxOp);
            //start_wait(pFaxOp, ClockCount, FAX_TimeOut5000); //by xxh for support ECM //masked by xxh for Ganada Fax, 2008.2.18
            start_wait(pFaxOp, ClockCount, FAX_TimeOut8000); //added by xxh for Ganada Fax, 2008.2.18
            return S_FAX_ROUND;
        }

        if (Fax_TimeOut(pFaxOp, ClockCount)) return S_FAX_SendFTT; //not receive any thing

        return S_FAX_ROUND;

    case Fax_Step_2:
        int i, j;

        char RxBuf[1000];

        i = HwReadRxBuf(pCh->nBId, pCh->nBCh, 1000, RxBuf);

        for (j = 0; j < i; j++)
        {
            //if(RxBuf[j] != 0)  pFaxOp->trainerror++;
            //pFaxOp->dwRcvBreakCnt++; //added by xxh for Ganada Fax OK, 2008.2.28
            //+++start+++ added by xxh for Ganada Fax, 2008.2.18
            if (pFaxOp->chDleFlag)                  // q. previous char DLE?
            {          // a. yes ..
                pFaxOp->chDleFlag = 0;    // .. reset the flag

                if (RxBuf[j] == ETX && RxBuf[j+1] == 0xd && RxBuf[j+2] == 0xa) //added by xxh for 软传真支持4路, 2004.2.9
                {
                    strcpy(pFaxOp->MsgBuf, "ETX TRAIN END");
                    //if(pFaxOp->nTrain > ((45 + MAXDELAY + 20) * 10 / FAX_IntTime)
                    // ||pFaxOp->nTrain < (MAXDELAY + 10)
                    // ||pFaxOp->dwRcvBreakCnt < 800 //added by xxh for Ganada Fax OK, 2008.2.28
                    // ||pFaxOp->trainerror > (pFaxOp->speed / 2 + 30 + 30 + 60 + 60))

                    if (pFaxOp->dwRcvBreakCnt < (DWORD)FAX_TRAIN_DATA //added by xxh for Ganada Fax, 2008.2.28
                            || pFaxOp->trainerror > (pFaxOp->speed / 2 + (int)(pFaxOp->dwRcvBreakCnt / 10) + 1)
                            || pFaxOp->nTrain < 128) //added by xxh for Canada Set Train
                    {
                        return  S_FAX_SendFTT;
                    }
                    else return  S_FAX_SendCFR;
                }
            }
            else if (RxBuf[j] == DLE)    // q. char a DLE?
                pFaxOp->chDleFlag = 1;              // a. yes .. show true

            //+++end+++ added by xxh for Ganada Fax, 2008.2.18
            if (RxBuf[j] == 0)
            {
                pFaxOp->nTrainFlag = 1; //added by xxh for Ganada FAx OK, 2008.2.28
                pFaxOp->nTrain++;  //added by xxh for Canada Set Train
            }

            if (!pFaxOp->nTrainFlag) continue;

            if (RxBuf[j] != 0)
            {
                pFaxOp->trainerror++;

                if (pFaxOp->nTrain < 128) pFaxOp->nTrain = 0; //added by xxh for canada Set Train, 2008.3.3
            }

            pFaxOp->dwRcvBreakCnt++; //added by xxh for Ganada FAx, 2008.2.28
        }

        if (i)  pFaxOp->nNoDataCnt = 0;
        else  pFaxOp->nNoDataCnt++;

        //soft-fax mjb 2002.08.21
        //if(i == 0 && pFaxOp->nNoDataCnt == MAXDELAY) //end of train     //masked by xxh for 40ms to 24ms, 2005.12.07
        //if(i == 0 && pFaxOp->nNoDataCnt == MAXDELAY * 5 / FAX_IntTime) //masked by xxh for Ganada Fax, 2008.2.18
        if (i == 0 && pFaxOp->nNoDataCnt == MAXDELAY * 57 / FAX_IntTime) //added by xxh for Ganada Fax, 2008.2.18
        {
            //soft-fax mjb 2002.08.21
            //关于传真训练需要好好考虑
            //if(pFaxOp->traincount>(45 + MAXDELAY + 20)||pFaxOp->traincount < (MAXDELAY + 10)||pFaxOp->trainerror>(pFaxOp->speed/2+30 +30+60))
            //if(pFaxOp->speed == 144 || pFaxOp->speed == 120||pFaxOp->speed == 97)return S_FAX_SendFTT; //added by xxh for test
            //if(pFaxOp->nTrain > ((45 + MAXDELAY + 40) * 10 / FAX_IntTime) //modified by xxh for Ganada Fax, 2008.2.18
            // ||pFaxOp->nTrain < (MAXDELAY + 10)
            // ||pFaxOp->dwRcvBreakCnt < 800 //added by xxh for Ganada Fax, 2008.2.28
            // ||pFaxOp->trainerror > (pFaxOp->speed / 2 + 30 + 30 + 60 + 60))
            if (pFaxOp->dwRcvBreakCnt < (DWORD)FAX_TRAIN_DATA //added by xxh for Ganada Fax, 2008.2.28
                    || pFaxOp->trainerror > (pFaxOp->speed / 2 + (int)(pFaxOp->dwRcvBreakCnt / 10))
                    || pFaxOp->nTrain < 128) //added by xxh for Canada Set Train, 2008.3.3
            {
                return  S_FAX_SendFTT;  //train fail
            }
            else return  S_FAX_SendCFR;  //train ok
        }

        //pFaxOp->nTrain++; //masked by xxh for canada set train
        if (Fax_TimeOut(pFaxOp, ClockCount)) return S_FAX_SendFTT; //by xxh for support ECM

        return S_FAX_ROUND;

    default :
        return S_FAX_ROUND;
    }
}

char ECM_RercvPage(PCH_INFO pCh)
{
    char rc = 0;

    return rc;
}

int RcvPage(PCH_INFO pCh)
{
    char ru;
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;//added by xxh for 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut8000);//added by xxh for 40ms to 24ms, 2004.12.07

        if (rc == S_FAX_OK)
        {
            sprintf(pFaxOp->MsgBuf, "Start Rcv Page %d00", pFaxOp->speed);
            pFaxOp->chDleFlag = 0;
            pFaxOp->nNoDataCnt = 0;
            pFaxOp->ucDcnReady  = 0; //added by xxh for support 16C/FAx, 2007.11.2
            pFaxOp->page_end = 0;
            pFaxOp->dwRcvBreakCnt = 0; //added by xxh for Ganada Fax, 2008.2.18
            //pFaxOp->ucTagReady  = 0; //added by xxh for support ECM
            pFaxOp->page_offset = 0;
            pFaxOp->ucMCF_Mps = 0;   //added by xxh for 软传真支持4路, 2004.2.9
            pFaxOp->nTrain  = 0;   //support ECM
            start_wait(pFaxOp, ClockCount, FAX_TimeOut6000); //added by xxh for Ganada Fax, 2008.2.18
            //start_wait(pFaxOp, ClockCount, FAX_TimeOut2400); //masked by xxh for Ganada Fax, 2008.2.18
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
        else if (rc == S_FAX_Reset)
        {
            if (pFaxOp->ucMCF_Mps++ > 3)
            {
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_No_Carrier; //added by xxh for Fax Fail Reason, 2008.1.4
                return S_FAX_Reset;
            }

            pFaxOp->bFaxToPhone = 0;

            Display_Msg(pFaxOp, 12);
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);  //中断底层
            pFaxOp->waittimes = 0;

            if (pFaxOp->nTrain == 8888)
            {
                Set_SubStat(pFaxOp, Fax_Step_3); //进入HDLC重收
                return S_FAX_ROUND;
            }
            else if (pFaxOp->nTrain == 7777) return S_FAX_SendCFR; //属于CFR重发
            else if (pFaxOp->nTrain == 9999) return S_FAX_CTC_CTR; //属于CTR重发
            else if (pFaxOp->nTrain == 1111) return S_FAX_EOR_ERR; //属于ERR重发added by xxh for Canada Set Train
            else       return S_FAX_AllSent;  //属于MCF重发
        }

        //+++end+++  added by xxh for 软传真支持4路, 2004.2.9
        return rc;

    case Fax_Step_1:   //wait for first char
        if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &ru) != 0)
        {
            pFaxOp->page_buf[pFaxOp->page_offset] = ru;
            pFaxOp->page_offset++;
            pFaxOp->PageInfo[pFaxOp->byPageNum].dwStartFlag = 1;//added by xxh for finish flag
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            pFaxOp->bFaxToPhone = 1;      //added by xxh for Ganada Fax, 2008.2.18
            pFaxOp->nFaxEndReason = Fax_End_No_CarrierData; //added by xxh for Ganada Fax, 2008.2.18
            return S_FAX_Reset; //not receive any thing
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        int  i, j;
        char RxBuf[1000];
        //i = HwReadRxBuf(pCh->nBId,pCh->nBCh, 1000, RxBuf); //masked by xxh for 软传真支持4路, 2004.2.23
        i = HwReadRxBuf(pCh->nBId, pCh->nBCh, 990, RxBuf);  //added by xxh for 软传真支持4路, 2004.2.23

        for (j = 0; j < i; j++)
        {
            //+++start+++ added by xxh for Rcv Page 0, 2005.6.27
            if (RxBuf[j] == 0) pFaxOp->nNoDataCnt ++;
            else    pFaxOp->nNoDataCnt = 0;

            if (pFaxOp->nNoDataCnt >= 10000 && (!pFaxOp->EcmTab.bEcmConnect)) //传真接收到不正常数据，退出传真
            {
                strcpy(pFaxOp->MsgBuf, "Receive Data 0");
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_Page_Error;
                return S_FAX_Reset;
            }

            //+++end+++  added by xxh for Rcv Page 0, 2005.6.27
            pFaxOp->page_buf[ pFaxOp->page_offset ] = RxBuf[j];

            pFaxOp->page_offset++;

            if (pFaxOp->page_offset == BUF_SIZE)  PageRcvHandler(pCh, Fax_Page_DoI); //缓存数据满，写文件

            if (pFaxOp->chDleFlag)                  // q. previous char DLE?
            {          // a. yes ..
                pFaxOp->chDleFlag = 0;    // .. reset the flag

                if (RxBuf[j] == ETX && RxBuf[j+1] == 0xd && RxBuf[j+2] == 0xa) //added by xxh for 软传真支持4路, 2004.2.9
                {
					if(pFaxOp->pagelen < 50)
					{
						if(pFaxOp->nPageTime++ > 3)
						{
							pFaxOp->nFaxEndReason = 1;
							return S_FAX_Reset;
						}
						switch(pFaxOp->speed)
						{
						case 24: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_24);		break;
						case 48: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_48);		break;
						case 72: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72);		break;
						case 96: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96);		break;
						case 73: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_72S);	break;
						case 97: strcpy(pFaxOp->msgbuf,FAX_RX_DATA_96S);	break;
						case 120:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120S);	break;//added by lgr for 14400 receive, 2006.10.9
						case 144:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144S);	break;//added by lgr for 14400 receive, 2006.10.9
						case 121:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_120L);	break;//added by xxh for Fax Fail Reason, 2008.1.4
						case 145:strcpy(pFaxOp->msgbuf,FAX_RX_DATA_144L);	break;
						}
						pFaxOp->nTrain	= 7777;		//support ECM
						HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, pFaxOp->msgbuf);
						SetFilePointer(pFaxOp->fax_handle, -(pFaxOp->pagelen), NULL,  FILE_END);
						PageRcvHandler(pCh, Fax_Page_Start);
						return S_FAX_PhaseC;
					}
                    strcpy(pFaxOp->MsgBuf, "ETX PAGE END");
                    pFaxOp->page_end = 1;
                    break;
                }
            }
            else if (RxBuf[j] == DLE)    // q. char a DLE?
                pFaxOp->chDleFlag = 1;              // a. yes .. show true
        }

        //接收数据写文件,3个周期共72ms写一次
        //96写1.2/ms=86.4/72ms，144写,1.8/ms=129.6/72ms，336下4.2/ms=302.4/72ms
        if ((ClockCount % 3) == 0 && pFaxOp->page_offset)
            PageRcvHandler(pCh, Fax_Page_DoI); //added by xxh for support ECM

        //add by mjb 2002.05.20
        //if( i ) pFaxOp->ucRcvBreakCnt = 0; //masked by xxh for Ganada Fax, 2008.2.18
        //else pFaxOp->ucRcvBreakCnt ++;

        if (i) pFaxOp->dwRcvBreakCnt = 0;  //added by xxh for Ganada Fax, 2008.2.18
        else pFaxOp->dwRcvBreakCnt ++;

        //added by xxh for 40ms to 24ms, 2005.12.07
        //if( i == 0 && pFaxOp->pagelen && pFaxOp->ucRcvBreakCnt > (20 * 5 / FAX_IntTime) )//end of page
        if (i == 0 && pFaxOp->pagelen && pFaxOp->dwRcvBreakCnt > 125*5/3) //added by xxh for Ganada Fax, 2008.2.18
        {
            strcpy(pFaxOp->MsgBuf, "OUT TIME PAGE END");
            pFaxOp->page_buf[pFaxOp->page_offset] = DLE;
            pFaxOp->page_offset++;
            pFaxOp->page_buf[pFaxOp->page_offset] = ETX;
            pFaxOp->page_offset++;
            pFaxOp->page_end = 1;
        }

        sprintf(pFaxOp->MsgBuf, "page%d  paglen=%d speed=%d", pFaxOp->page_count, pFaxOp->pagelen,pFaxOp->speed);

        if (pFaxOp->page_end)
        {
            if (pFaxOp->page_offset) PageRcvHandler(pCh, Fax_Page_DoI); //by xxh for support ECM

            pFaxOp->waittimes = 0;  //added by xxh for 软传真支持4路, 2004.2.9
			pFaxOp->nPageTime = 0;
            pFaxOp->nMCFTimes = 0;

            Display_Msg(pFaxOp, 12);

            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);

            pFaxOp->ucDcnReady = 2; //added by xxh for support 16C/Fax, 2007.11.2

            return S_FAX_NextPage;
        }

        return S_FAX_ROUND;

        //+++start+++ added by xxh for 240D for Fax, 2008.2.28
    case Fax_Step_3:
        next_substat(pFaxOp);
        return S_FAX_ROUND;
    case Fax_Step_4:
        next_substat(pFaxOp);
        return S_FAX_ROUND;
    case Fax_Step_5:
        HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
        return S_FAX_NextPage;
        //+++end+++  added by xxh for 240D for Fax, 2008.2.28
    default :
        return S_FAX_ROUND;
    }
}

int Rcv_MPS_FAX_EOP_DCN(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.len = 0;                               // initialize length
        pFaxOp->nxtchar   = (char*)pFaxOp->msg.cmsg;                    // .. and next receive pointer
        pFaxOp->chDleFlag  = 0;
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:  //changed mjb for 上海HUIQUN 2002.09.19 original 100
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0;  //added by xxh for 软传真支持4路, 2004.2.9
            start_wait(pFaxOp, ClockCount, FAX_TimeOut5000);//added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
        else if (rc == S_FAX_Reset)
        {
            //+++start+++ added by xxh for 软传真收DCN, 2004.3.4
            if (pFaxOp->ucEopReceived) return S_FAX_Reset;

            //+++end+++  added by xxh for 软传真收DCN, 2004.3.4
            return Fax_RcvWaitTimes(pCh, Fax_Step_0, S_FAX_Reset);
        }

        //+++end+++  added by xxh for 软传真支持4路, 2004.2.9
        return rc;

    case Fax_Step_2:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            sprintf(pFaxOp->MsgBuf, "Read Hmsg Error");
            pFaxOp->bFaxToPhone = 1;
            return Fax_RcvWaitTimes(pCh, Fax_Step_0, S_FAX_Reset);
        }
        else return S_FAX_ROUND;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //added by xxh for support ECM
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits
            if(pFaxOp->msg.hmsg.addr == 0xff 
				|| pFaxOp->msg.hmsg.ctl_fld == 0x03
				|| pFaxOp->msg.hmsg.ctl_fld == 0x13)
			{
			}
			else
			{
				Set_SubStat(pFaxOp, Fax_Step_1);
				return S_FAX_ROUND;
			}
           	if((rc & 0x7f) != FAX_FCF_DCN)
			{
				pFaxOp->ucDcnReady = 0;		//added by xxh for support 16C/Fax, 2007.11.2
				if(pFaxOp->ucFaxEnd)
				{
					pFaxOp->mps_received = 0;
					pFaxOp->ucEopReceived = 1;
					return S_FAX_AllSent;
				}
			}
            switch (rc & 0x7f)          // process based on message type
            {
                char dcs;  //added by xxh for support ECM
			case FAX_FCF_EOM:
            case FAX_FCF_PRI_MPS:
            case FAX_FCF_MPS:              // called subscriber ID
                Display_Msg(pFaxOp, 13);            // update the status
                pFaxOp->mps_received = 1;
				if((rc & 0x7f) == FAX_FCF_EOM)
					pFaxOp->mps_received = 2;
				//+++added by xxh for T6
				//DbgPrint("#%d pagedone", pCh->nAppCh);
				pFaxOp->nPageStep = Fax_Page_Done;
				Set_SubStat(pFaxOp, Fax_Step_4);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				return S_FAX_ROUND;
				//+++added by xxh for T6
				/*//masked by xxh for T6
                if (PageRcvHandler(pCh, Fax_Page_Done)) //数据通过
                {
                    PageRcvHandler(pCh, Fax_Page_PlusPage);
                    PageRcvHandler(pCh, Fax_Page_Start);
                    return S_FAX_AllSent;
                }
                else
                {
                    if (Cfg.nFlowKpPageForRTN)
                        PageRcvHandler(pCh, Fax_Page_PlusPage);

                    if (Cfg.nFlowResetForRTN)
                    {
                        pFaxOp->bFaxToPhone = 1;
                        pFaxOp->nFaxEndReason = Fax_End_Bad_Page; //added by xxh for Fax Fail Reason, 2008.1.4
                        return S_FAX_Reset;
                    }

                    PageRcvHandler(pCh, Fax_Page_Start);

                    return S_FAX_RTN;
                }*/

                //+++end+++  added by xxh for RTN

            case FAX_FCF_PRI_EOP:
            case FAX_FCF_EOP:              // Non-standard facilities
                Display_Msg(pFaxOp, 15);             // update the status

                //pFaxOp->fax_end  = 1;
                pFaxOp->fax_error = 0;
				pFaxOp->mps_received = 0;
                pFaxOp->ucEopReceived = 1; //added by xxh for 软传真收DCN, 2004.3.4

                pFaxOp->ucFaxEnd = 1; //added by xxh for 软传真支持4路, 2004.2.9
				//+start+added by xxh for T6
				//DbgPrint("#%d pagedone", pCh->nAppCh);
				pFaxOp->nPageStep = Fax_Page_Done;
				Set_SubStat(pFaxOp, Fax_Step_5);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				return S_FAX_ROUND;
				//+end+added by xxh for T6
                //masked by xxh for T6
                /*if (PageRcvHandler(pCh, Fax_Page_Done)) //数据通过
                {
                    PageRcvHandler(pCh, Fax_Page_PlusPage);
                    PageRcvHandler(pCh, Fax_Page_End);
                    return S_FAX_AllSent;
                }
                else
                {
                    if (Cfg.nFlowKpPageForRTN)
                        PageRcvHandler(pCh, Fax_Page_PlusPage);

                    pFaxOp->ucEopReceived = 0;

                    pFaxOp->ucFaxEnd = 0;

                    if (Cfg.nFlowResetForRTN)
                    {
                        pFaxOp->bFaxToPhone = 1;
                        pFaxOp->nFaxEndReason = Fax_End_Bad_Page; //added by xxh for Fax Fail Reason, 2008.1.4
                        return S_FAX_Reset;
                    }

                    return S_FAX_RTN;
                }*/

            case FAX_FCF_PRI_EOM:
                Display_Msg(pFaxOp, 13);            // update the status

                pFaxOp->mps_received = 1;

                //PageRcvHandler(pCh, Fax_Page_PlusPage);
				pFaxOp->nPageStep = Fax_Page_Done;
				Set_SubStat(pFaxOp, Fax_Step_7);
				return S_FAX_ROUND;
                //PageRcvHandler(pCh, Fax_Page_Done); //added by xxh for support ECM
                //PageRcvHandler(pCh, Fax_Page_Start);
                //pFaxOp->waittimes = 0;
                //return S_FAX_PhaseB;

            case FAX_FCF_DCN:              // diwital information signal
                Display_Msg(pFaxOp, 16);            // update the status
                pFaxOp->fax_error = 0;
                pFaxOp->ucFaxEnd = 1;
                //+++start+++ added by xxh for support 16C/Fax, 2007.11.2
                if (pFaxOp->ucDcnReady)
                {
                    pFaxOp->ucDcnReady = 1;
                    
                    PageRcvHandler(pCh, Fax_Page_Done);
                    PageRcvHandler(pCh, Fax_Page_End);
					PageRcvHandler(pCh, Fax_Page_PlusPage);
                }
                //+++end+++  added by xxh for support 16C/Fax, 2007.11.2
                return S_FAX_Reset;

                //+++start+++ added by xxh for support ECM, 2006.12.29
            case FAX_FCF_PPS: //接收数据部分的内容，包括是EOP、MPS、页、块、帧
                rc = Reverse_Byte(pFaxOp->msg.hmsg.data[0]);
                CheckEcmPartialPage(pFaxOp, rc); //确定partial page 是否结束
                Display_Msg(pFaxOp, 42); //显示收到PPS消息
                //进行数据处理和检验处理
				//++start++	added by xxh for T6
				//DbgPrint("#%d pagedone", pCh->nAppCh);
				pFaxOp->nPageStep = Fax_Page_Done;
				Set_SubStat(pFaxOp, Fax_Step_6);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				return S_FAX_ROUND;
				//++end++	added by xxh for T6
                /*if (PageRcvHandler(pCh, Fax_Page_Done))	//masked by xxh for T6
                {
                    if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
                        PageRcvHandler(pCh, Fax_Page_PlusPage); //增加接收的页数
                    if ((rc & 0x7F) == FAX_FCF_EOP)
                    {
                        pFaxOp->mps_received  = 0;
                        pFaxOp->ucEopReceived = 1;
                        PageRcvHandler(pCh, Fax_Page_End);
                        pFaxOp->ucFaxEnd = 1;
                        pFaxOp->fax_error = 0;
                    }
                    else
                    {
                        PageRcvHandler(pCh, Fax_Page_Start);
                        pFaxOp->mps_received  = 1;
                        pFaxOp->ucEopReceived = 0;
                    }
                    ResetEcmRcvPara(pFaxOp, 256); //清楚所有EcmRcv的参数
                    return S_FAX_AllSent;
                }
                else
                {
                    if ((rc & 0x7F) == FAX_FCF_EOP)
                    {
                        pFaxOp->mps_received  = 1;
                        pFaxOp->ucEopReceived = 0;
                    }
                    else
                    {
                        pFaxOp->mps_received  = 0;
                        pFaxOp->ucEopReceived = 0; //modified by xxh for Canada Fax OK, 2008.2.29
                    }
                    PageRcvHandler(pCh, Fax_Page_Start);
                    pFaxOp->EcmRcv.ucReRcvTimes++;
                    return S_FAX_SendPPR;
                }
                return S_FAX_ROUND;
				*/
            case FAX_FCF_CTC:
                Display_Msg(pFaxOp, 47);
                dcs = Reverse_Byte(pFaxOp->msg.hmsg.data[1]);

                switch ((dcs >> 2) & 0xf)
                {
                case 0x1: pFaxOp->speed = 144; break; //added by xxh for Ganada Fax, 2008.2.18
                case 0x2: pFaxOp->speed = 145; break; //added by xxh for Ganada Fax, 2008.2.18
                case 0x5: pFaxOp->speed = 120; break; //added by xxh for Ganada Fax, 2008.2.18
                case 0x6: pFaxOp->speed = 121; break; //added by xxh for Ganada Fax, 2008.2.18
                case 0x8: pFaxOp->speed = 96;  break;
                case 0x9: pFaxOp->speed = 97;  break;
                case 0xc: pFaxOp->speed = 72;  break; //added by xxh for support v.17
                case 0xd: pFaxOp->speed = 73;  break;
                case 0x4: pFaxOp->speed = 48;  break;
                case 0x0: pFaxOp->speed = 24;  break;
                }

                return S_FAX_CTC_CTR;

            case FAX_FCF_EOR:
                Display_Msg(pFaxOp, 45); //显示收到PPS消息
                //进行数据处理和检验处理
                
                WriteEcmToFile(pFaxOp);
                rc = Reverse_Byte(pFaxOp->msg.hmsg.data[0]);
                CheckEcmPartialPage(pFaxOp, rc);

                if ((rc & 0x7F) == FAX_FCF_EOP)
                {
                    pFaxOp->mps_received = 0;
                    pFaxOp->ucEopReceived = 1;
                    PageRcvHandler(pCh, Fax_Page_End);
                }
                else// if((rc & 0x7f) == FAX_FCF_MPS)
                {
                    PageRcvHandler(pCh, Fax_Page_Start);
                    pFaxOp->mps_received = 1;
                    pFaxOp->ucEopReceived = 0;
                }
				
                ResetEcmRcvPara(pFaxOp, 256); //清除所有EcmRcv的参数
//				DbgPrint("#%d ERRRRR %d %d ", pCh->nAppCh, pFaxOp->mps_received, pFaxOp->ucEopReceived);
				PageRcvHandler(pCh, Fax_Page_PlusPage); //增加接收的页数
                return S_FAX_EOR_ERR;
                //+++end+++  added by xxh for support ECM, 2006.12.29

            default :
                //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_Unknown_Frame;
                //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
                return S_FAX_Reset;
            }
        }

        return rc;
    case Fax_Step_4: //added by xxh for T6
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			//DbgPrint("#%d pagedon Ok", pCh->nAppCh);
			if (pFaxOp->nPageRcvOk == Page_Rcv_Ok) //数据通过
			{
				PageRcvHandler(pCh, Fax_Page_Start);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				PageRcvHandler(pCh, Fax_Page_PlusPage);
				return S_FAX_AllSent;
			}
			else
			{
				if (Cfg.nFlowKpPageForRTN)
					PageRcvHandler(pCh, Fax_Page_PlusPage);
				
				if (Cfg.nFlowResetForRTN)
				{
					pFaxOp->nPageRcvOk		= Page_Rcv_Idle;
					pFaxOp->bFaxToPhone		= 1;
					pFaxOp->nFaxEndReason	= Fax_End_Bad_Page; //added by xxh for Fax Fail Reason, 2008.1.4
					return S_FAX_Reset;
				}
				PageRcvHandler(pCh, Fax_Page_Start);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				return S_FAX_RTN;
			}
		}		//else 里需要增加超时判断
		return S_FAX_ROUND;
   case Fax_Step_5: //added by xxh for support ECM, 2007
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{//DbgPrint("#%d pagedon Ok", pCh->nAppCh);
                if (pFaxOp->nPageRcvOk == Page_Rcv_Ok) //数据通过
                {
					pFaxOp->nPageRcvOk = Page_Rcv_Idle;
                    
                    PageRcvHandler(pCh, Fax_Page_End);
                    PageRcvHandler(pCh, Fax_Page_PlusPage);
					return S_FAX_AllSent;
                }
                else
                {
                    if (Cfg.nFlowKpPageForRTN)
                        PageRcvHandler(pCh, Fax_Page_PlusPage);

                    pFaxOp->ucEopReceived = 0;
					pFaxOp->nPageRcvOk = Page_Rcv_Idle;
                    pFaxOp->ucFaxEnd = 0;

                    if (Cfg.nFlowResetForRTN)
                    {
                        pFaxOp->bFaxToPhone = 1;
                        pFaxOp->nFaxEndReason = Fax_End_Bad_Page; //added by xxh for Fax Fail Reason, 2008.1.4
                        return S_FAX_Reset;
                    }

                    return S_FAX_RTN;
                }
		}
		return S_FAX_ROUND;

    case Fax_Step_6: //added by xxh for support ECM, 2007
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{//DbgPrint("#%d pagedon Ok", pCh->nAppCh);
		rc = Reverse_Byte(pFaxOp->msg.hmsg.data[0]);
			if (pFaxOp->nPageRcvOk == Page_Rcv_Ok)
			{
				//DbgPrint("#%d RcvPage OK", pCh->nAppCh);
				
				if ((rc & 0x7F) == FAX_FCF_EOP
					|| (rc & 0x7F) == FAX_FCF_PRI_EOP)
				{
					pFaxOp->mps_received  = 0;
					pFaxOp->ucEopReceived = 1;
					PageRcvHandler(pCh, Fax_Page_End);
					pFaxOp->ucFaxEnd = 1;
					pFaxOp->fax_error = 0;
				}
				else if((rc & 0x7F) == FAX_FCF_EOM
					||(rc & 0x7F) == FAX_FCF_PRI_EOM)
				{
//					DbgPrint("rcv Get PPS_EOM");
					PageRcvHandler(pCh, Fax_Page_Start);
					pFaxOp->mps_received  = 2;
					pFaxOp->ucEopReceived = 0;
				}
				else
				{
					PageRcvHandler(pCh, Fax_Page_Start);
					pFaxOp->mps_received  = 1;
					pFaxOp->ucEopReceived = 0;
				}
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				ResetEcmRcvPara(pFaxOp, 256); //清楚所有EcmRcv的参数
				if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
					PageRcvHandler(pCh, Fax_Page_PlusPage); //增加接收的页数
				//DbgPrint("#%d  %d mps %d", pCh->nAppCh, rc & 0x7F, pFaxOp->mps_received );
				return S_FAX_AllSent;
			}
			else
			{
				//DbgPrint("#%d RcvPage Fail", pCh->nAppCh);
				if ((rc & 0x7F) == FAX_FCF_EOP
					|| (rc & 0x7F) == FAX_FCF_PRI_EOP)
				{
					pFaxOp->mps_received  = 1;
					pFaxOp->ucEopReceived = 0;
				}
				else
				{
					pFaxOp->mps_received  = 0;
					pFaxOp->ucEopReceived = 0; //modified by xxh for Canada Fax OK, 2008.2.29
				}
				PageRcvHandler(pCh, Fax_Page_Start);
				pFaxOp->EcmRcv.ucReRcvTimes++;
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				
				pFaxOp->EcmRcv.ucReRcvTimes++;	//added by netwolf for ECM,2010.11.26
				
				return S_FAX_SendPPR;
			}
		}
		return S_FAX_ROUND;
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			PageRcvHandler(pCh, Fax_Page_Start);
			PageRcvHandler(pCh, Fax_Page_PlusPage);
			pFaxOp->waittimes = 0;
			return S_FAX_PhaseB;
		}
		return S_FAX_ROUND;
    default:
        return S_FAX_ROUND;
    }
}

int Rcv_DIS(PCH_INFO pCh)
{
	WORD  w;
	PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
#ifdef OS_MSWIN
        rc = wait_for(pCh, (char *)FAX_ATD,  FAX_CONN, FAX_NO_CARR, FAX_TimeOut9000); //masked by xxh for Fax Fail Reason, 2008.1.4
#elif defined (OS_UNIX)
        rc = wait_for(pCh, (char *)FAX_ATD,  FAX_CONN, FAX_NO_CARR, FAX_TimeOut9000); //masked by xxh for Fax Fail Reason, 2008.1.4
#endif

        if (rc == S_FAX_OK)
        {
            pFaxOp->ucEopReceived = 0; //added by xxh for 软传真收DCN, 2004.3.4
            pFaxOp->connected = 1;
            pFaxOp->waittimes = 0;
            //pFaxOp->ucMCF_Mps = 0; //added by xxh for 软传真收DCN, 2004.3.4
            pFaxOp->dis_received = 0;
            pFaxOp->ImagTag.nPrintTime = 40;
            next_substat(pFaxOp);
        }

        if (rc == S_FAX_Reset)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);  //中断底层
            return Fax_DisTimes(pFaxOp, Fax_End_No_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
        }

        return S_FAX_ROUND;

    case Fax_Step_1:
        pFaxOp->msg.hmsg.len = 0;          // initialize length
        pFaxOp->nxtchar  = (char*) pFaxOp->msg.cmsg;     // .. and next receive pointer
        pFaxOp->chDleFlag = FALSE;

        if (pFaxOp->connected)
        {
            pFaxOp->connected = 0;
            start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);
            next_substat(pFaxOp);
            pFaxOp->nRcvDisTimes  = 0; //added by xxh for more dis receive, 2006.9.15
            return S_FAX_ROUND;
        }

        HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);

        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->nRcvDisTimes  = 0; //added by xxh for more dis receive, 2006.9.5
            start_wait(pFaxOp, ClockCount, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for more dis receive, 2006.9.5
        else if (rc == S_FAX_Reset)
        {
            return Fax_DisTimes(pFaxOp, Fax_End_No_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
        }

        //+++end+++  added by xxh for more dis receive, 2006.9.5
        return rc;

    case Fax_Step_3:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            return Fax_DisTimes(pFaxOp, Fax_End_No_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
        }
        else
        {
            return S_FAX_ROUND;
        }

    case Fax_Step_4:

        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            if(pFaxOp->msg.hmsg.addr == 0xff 
				|| pFaxOp->msg.hmsg.ctl_fld == 0x03
				|| pFaxOp->msg.hmsg.ctl_fld == 0x13)
			{
			}
			else
			{
				Set_SubStat(pFaxOp, Fax_Step_1);
				return S_FAX_ROUND;
			}

            switch (rc & 0x7f)          // process based on message type
            {
                char dis;
            case FAX_FCF_CSI:              // called subscriber ID
                Display_Msg(pFaxOp, 23);            // update the status
                {
                    char i;
                    pFaxOp->msg.hmsg.data[20] = 0;

                    for (i = 0; i < 20; i++)
                        pFaxOp->callid[i] = pFaxOp->msg.hmsg.data[19-i];

                    pFaxOp->callid[20] = 0;
                }

                break;

            case FAX_FCF_NSF:              // Non-standard facilities
                Display_Msg(pFaxOp, 8);             // update the status
                break;                      // .. we don't process these

            case FAX_FCF_DIS:              // diwital information signal
                // pFaxOp->msg.hmsg.data[2], pFaxOp->msg.hmsg.data[3], pFaxOp->msg.hmsg.data[4], pFaxOp->msg.hmsg.data[5]);
                Display_Msg(pFaxOp, 24);            // update the status
                pFaxOp->dis_received = 1;
                dis = Reverse_Byte(pFaxOp->msg.hmsg.data[1]);

                switch ((dis >> 2) & 0xf)           // select initial pFaxOp->speed
                {
                case 0xd:
                case 0xe:
                    //case 0xc:
                    pFaxOp->nextspeed = 144;
                    //+++start+++ added by xxh for support ECM, 2007.4.18

                    //if (Cfg.nFaxMaxSpeed == 12000) //masked by xxj for MN-556 通道速度分开设置 2012.09.18
					if (pFaxOp->nFaxMaxSpeedPerCh == 12000) //added by xxj for MN-556 通道速度分开设置 2012.09.18
                        pFaxOp->nextspeed = 120;

                    //+++end+++  added by xxh for support ECM, 2007.4.18
                    //if (Cfg.nFaxMaxSpeed == 9600) //masked by xxj for MN-556 通道速度分开设置 2012.09.18
					if (pFaxOp->nFaxMaxSpeedPerCh == 9600) //added by xxj for MN-556 通道速度分开设置 2012.09.18
                        pFaxOp->nextspeed = 96;
                    //else if (Cfg.nFaxMaxSpeed == 4800) //masked by xxj for MN-556 通道速度分开设置 2012.09.18
					else if (pFaxOp->nFaxMaxSpeedPerCh == 4800) //added by xxj for MN-556 通道速度分开设置 2012.09.18
                        pFaxOp->nextspeed = 48;

                    //屏蔽B型传真卡的14400发送能力
                    //if((!pFaxOp->bOpFax144) && pFaxOp->nextspeed > 96)
                    // pFaxOp->nextspeed = 96; //added by xxh for 240D for FAx, 2008.2.28
                    break;

                case 0xc:
                case 0x8:
                    pFaxOp->nextspeed = 96;

                    //if (Cfg.nFaxMaxSpeed == 4800) //masked by xxj for MN-556 通道速度分开设置 2012.09.18
					if (pFaxOp->nFaxMaxSpeedPerCh == 4800) //added by xxj for MN-556 通道速度分开设置 2012.09.18
                        pFaxOp->nextspeed = 48;

                    break;

                case 0x4:
                    pFaxOp->nextspeed = 48;

                    break;

                case 0x0:
                    pFaxOp->speed = 24;

                    break;

                default :
                    break;
                }
				if((dis & 1) && pFaxOp->nOpFax_CodeMode)	
							pFaxOp->n2Dimensional = MR_CODE;
				else		pFaxOp->n2Dimensional = MH_CODE;
                //+++start+++ added by xxh for 传真速度改进, 2004.6.9
                dis = Reverse_Byte(pFaxOp->msg.hmsg.data[2]);
                switch ((dis >> 1) & 0x7)           // select initial pFaxOp->speed
                {
                case 0x0:
                case 0x6:
                    pFaxOp->ImagTag.nPrintTime = 20;	break;
                case 0x1:
                case 0x5:
                    pFaxOp->ImagTag.nPrintTime = 40;	break;
                case 0x2:
                case 0x3:
                    pFaxOp->ImagTag.nPrintTime = 10;	break;
                case 0x4:
                    pFaxOp->ImagTag.nPrintTime = 5;		break;
                case 0x7:
                    pFaxOp->ImagTag.nPrintTime = 0;		break;
                default :
                    pFaxOp->ImagTag.nPrintTime = 20;	break;
                }

				/*switch((dis>>4) & 0x3)
				{
				case 0: pFaxOp->wRcvB4Flag = 0;	break;	//A4 高度
				case 1:	pFaxOp->wRcvB4Flag = 1; break;	//无限制
				case 2: pFaxOp->wRcvB4Flag = 1;	break;	//A4 B4
				case 3: pFaxOp->wRcvB4Flag = 1;	break;  //无限制
				}*/
				
				//其实只要判断扫描行的宽度即可，无需判断高度
				//如果接受方不支持B4，如何处理，结束传真or继续发送
				switch((dis>>6) & 0x3)	
				{
				case 0: w = 0;	break;	//A4 215
				case 1:	w = 1; break;	//无限制
				case 2: w = 1;	break;	//A4 B4  215--255
				case 3: w = 1;	break;  //无限制
				}
				if(pFaxOp->wB4Flag && w == 0)
				{//对方不支持B4格式，结束传真
					
					pFaxOp->nFaxEndReason	= Fax_End_SendB4_NoMatch; //对方不具备B4格式接收能力
					pFaxOp->bFaxToPhone		= 1;
					return S_FAX_Reset;				
				}
                pFaxOp->bGetDis = 1; //added by xxh for fax send speed, 2005.6.15
                //+++end+++ added by xxh for 传真速度改进, 2004.6.9
                //+++start+++ added by xxh for support ECM, 2006.11.23

                if (pFaxOp->EcmTab.bEcmOp)
                {
                    dis = pFaxOp->msg.hmsg.data[3];
                    pFaxOp->EcmTab.bEcmConnect = FALSE;

                    if ((dis >> 2) & 1)
                    {
                        pFaxOp->EcmTab.bEcmConnect = TRUE; //接收方支持ECM纠错方式

                        //if ((dis >> 3) & 1)  pFaxOp->EcmTab.nEcmPackSize = 64;
                        //else
						pFaxOp->EcmTab.nEcmPackSize = 256;
						if(pFaxOp->msg.hmsg.len >7)
						{
							if((pFaxOp->msg.hmsg.data[3] & 0x40) && pFaxOp->nOpFax_CodeMode == MMR_CODE)
								pFaxOp->n2Dimensional = MMR_CODE;
						}
                    }
                }
				//DbgPrint("#%d RcvDis 2Demension  %d CodeMode %d", pCh->nAppCh, pFaxOp->n2Dimensional, pFaxOp->nOpFax_CodeMode);
				//DbgPrint("RcvDis data3 = 0x%x", pFaxOp->msg.hmsg.data[3]);
                //+++End+++  added by xxh for support ECM, 2006.11.23
                break;

            default :
                break;
            }

            rc = Reverse_Byte(pFaxOp->msg.hmsg.ctl_fld);           // reverse the bits

            if (rc == FAX_CTL_FF)    // q. final frame?
            {
                if (!pFaxOp->dis_received)  //return S_FAX_Reset;
                    return Fax_DisTimes(pFaxOp, Fax_End_No_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
                else return S_FAX_SendDCS;
            }
            else
            {
                pFaxOp->SubStat = Fax_Step_1; //added by xxh for Fax Fail Reason, 2008.1.4
                return S_FAX_ROUND;
            }
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_DisTimes(pFaxOp, Fax_End_No_Dis); //added by xxh for Fax Fail Reason, 2008.1.4
            //pFaxOp->bFaxToPhone = 1;
        }

        return rc;
    }

    return S_FAX_ROUND;
}

int Send_DCS(PCH_INFO pCh)
{
    int     i, j;
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        memset(pFaxOp->msg.hmsg.data, ' ', 20);

        if (pFaxOp->station != NULL)   // q. station ID set?
        {          // a. yes ..
            i = strlen(pFaxOp->station);  // get station ID length
            i = i > 20 ? 20 : i;    // max ID length = 20

            for (j = 0; i--;)     // for each char in station ID
            {
                pFaxOp->msg.hmsg.data[j++] =  pFaxOp->station[i];
            }
        }

        pFaxOp->msg.hmsg.addr   = FAX_ADDR;                // set the address field

        pFaxOp->msg.hmsg.ctl_fld  = FAX_CTL | NON_FINAL;      // .. and the control field
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_TSI | 0x80;              // .. and fax control field
        pFaxOp->msg.hmsg.data[20]  = DLE;                     // .. add DLE
        pFaxOp->msg.hmsg.data[21]  = ETX;                     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);                 // reverse the bits

        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_SILENT, FAX_OK, FAX_ERR, FAX_TimeOut4000);//added bu xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK || rc == S_FAX_Reset) //added by xxh for hangzhou fast fish, 2006.7.18
        {
            pFaxOp->bFaxToPhone = 0;
            //next_substat( pFaxOp ); //测试专用
            Set_SubStat(pFaxOp, Fax_Step_6); //added by xxh for Fax Fail Reason, 2008.1.4
            start_wait(pFaxOp, ClockCount, FAX_TimeOut400); //added by xxh for Fax Fail Reason, 2008.1.4
            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_6:

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            Set_SubStat(pFaxOp, Fax_Step_2); //added by xxh for Fax Fail Reason, 2008.1.4
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000); // see if we connect

        if (rc == S_FAX_OK)
        {
            Display_Msg(pFaxOp, 25);                   // update the status
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 25, (char*) pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            Display_Msg(pFaxOp, 26);                   // update status again

            pFaxOp->dcs_msg[0] = 0;
            pFaxOp->dcs_msg[2] = 0x0E;	//之前是02，这个不对的
			if(pFaxOp->wB4Flag)	pFaxOp->dcs_msg[2] = 0xAE;	//支持B4
            pFaxOp->speed = pFaxOp->nextspeed;

            switch (pFaxOp->speed)         // based on selected pFaxOp->speed
            {
            case 144:
                pFaxOp->dcs_msg[1] = 0x44;
                //pFaxOp->nextspeed = 120; //masked by xxh for send 14400, 2004.12.22
                //pFaxOp->nextspeed = 96;  //added by xxh for send 14400, 2004.12.22

                if (pFaxOp->bOpFax144)  pFaxOp->nextspeed = 120;//added by xxh for send 14400, 2004.12.22
                else					pFaxOp->nextspeed = 96;

                break;

            case 120:
                pFaxOp->dcs_msg[1] = 0x54;

                pFaxOp->nextspeed = 97;

                break;

                //+++added by xxh for support v.17
            case 97:
                pFaxOp->dcs_msg[1] = 0x64;

                pFaxOp->nextspeed = 73;

                break;

            case 73:
                pFaxOp->dcs_msg[1] = 0x74;

                pFaxOp->nextspeed = 96;

                break;

                //added by xxh for support v.17
            case 96:
                pFaxOp->dcs_msg[1] = 0x60;

                pFaxOp->nextspeed = 72;

                break;

            case 72:
                pFaxOp->dcs_msg[1] = 0x70;

                pFaxOp->nextspeed = 48;

                break;

            case 48:
                pFaxOp->dcs_msg[1] = 0x50;

                pFaxOp->nextspeed = 24;

                break;

            case 24:
                pFaxOp->dcs_msg[1] = 0x40;

                break;
            }

            if (pFaxOp->is_fine)  pFaxOp->dcs_msg[1] |= 0x02;
			//if(pFaxOp->n2Dimensional && pFaxOp->nOpFax_CodeMode)	pFaxOp->dcs_msg[1] |= 0x01;
            for (i = 3; i--; pFaxOp->msg.hmsg.data[i] = pFaxOp->dcs_msg[i])
                ;// copy the DCS to hmsg.data


            pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field

            pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;   // .. and the control field

            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_DCS | 0x80;  // .. and fax control field

//			DbgPrint("SendDcs nCode %d CodeMOde %d b4 %d", pFaxOp->n2Dimensional,pFaxOp->nOpFax_CodeMode, pFaxOp->wB4Flag); 
            //+++start+++ added by xxh for support ECM, 2006.11.23
            if (pFaxOp->EcmTab.bEcmOp && pFaxOp->EcmTab.bEcmConnect)
            {
                pFaxOp->msg.hmsg.data[2] |= 0xF;
				pFaxOp->msg.hmsg.data[2] |= 0x1F;
				//pFaxOp->msg.hmsg.data[2] = 0x15;
				if(pFaxOp->wB4Flag) pFaxOp->msg.hmsg.data[2] = 0x6F;

                pFaxOp->msg.hmsg.data[3] = 0x20;
				if((pFaxOp->n2Dimensional == MMR_CODE) && pFaxOp->nOpFax_CodeMode == MMR_CODE)	
					pFaxOp->msg.hmsg.data[3] = 0x22;	//T.6编码能力
				else if(pFaxOp->n2Dimensional == MR_CODE 
					&& (pFaxOp->nOpFax_CodeMode == MMR_CODE || pFaxOp->nOpFax_CodeMode == MR_CODE))
					pFaxOp->msg.hmsg.data[1] |= 0x01;	//二维编码能力
                pFaxOp->msg.hmsg.data[4] = DLE;
                pFaxOp->msg.hmsg.data[5] = ETX;
                Reverse_Bytes(pFaxOp->msg.cmsg, 7);
				//DbgPrint("SendDCS data[3] = 0x%x",pFaxOp->msg.hmsg.data[3]); 
                HwWriteTxBuf(pCh->nBId, pCh->nBCh, 9, (char*) pFaxOp->msg.cmsg);
                AllocMemForRSEcm(&pFaxOp->EcmTab, 256, pFaxOp->EcmTab.nEcmPackSize);
            }

            //+++end+++  added by xxh for support ECM, 2006.11.23
            else
            {
				pFaxOp->n2Dimensional = MH_CODE;  //数据流下DCS参数与页面编码一致
                pFaxOp->msg.hmsg.data[3] = DLE;                     // .. add DLE
                pFaxOp->msg.hmsg.data[4] = ETX;                     // .. and ETX
                Reverse_Bytes(pFaxOp->msg.cmsg, 6);                 // reverse the bits
                HwWriteTxBuf(pCh->nBId, pCh->nBCh, 8, (char*) pFaxOp->msg.cmsg);// send to remote
            }

            next_substat(pFaxOp);

            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_4:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            return S_FAX_Train;
        }

        return rc;
    }

    return S_FAX_ROUND;
}

int  SendTrain(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag  = FALSE;                             // dle not seen yet
        pFaxOp->train_count  = 0;
        pFaxOp->msg.hmsg.len = 0;                               // initialize length
        pFaxOp->nxtchar   = (char*)pFaxOp->msg.cmsg;                    // .. and next receive pointer
        sprintf(pFaxOp->MsgBuf, "Send TCF %d00", pFaxOp->speed);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_SILENT1, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK || rc == S_FAX_Reset) //added by xxh for hangzhou fast fish, 2006.7.18
        {
            pFaxOp->bFaxToPhone = 0; //added by xxh for Fax Fail Reason, 2008.1.4

            switch (pFaxOp->speed)
            {
            case 24: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_24);  break;
            case 48: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_48);  break;
            case 72: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_72);  break;
            case 96: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_96);  break;
                //+++added by xxh for support v.17
            case 73: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_72L);  break;
            case 97: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_96L);  break;
            case 120: strcpy(pFaxOp->msgbuf, FAX_TX_DATA_120L); break;//aded by lgr for Fax 14400 receive, 2006.10.9
            case 144: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_144L); break;
            }

            next_substat(pFaxOp);

            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_2:
        rc = wait_for(pCh, pFaxOp->msgbuf, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            //pFaxOp->train_count = pFaxOp->speed * 10 *18 / 8; //masked by xxh for Canada Fax Train, 2008.2.28
            pFaxOp->train_count = pFaxOp->speed * 10 * 15 / 8;
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_3:
        int i, n;

        if ((n = HwGetTxBufRemain(pCh->nBId, pCh->nBCh)) < 10) return S_FAX_ROUND;

        i = pFaxOp->train_count > (n - 4) ? (n - 4) : pFaxOp->train_count;

        for (n = 0; n < i; n++) HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, 0);

        pFaxOp->train_count -= i;

        if (pFaxOp->train_count <= 0)
        {
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, DLE);                    // .. ended with DLE
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);                     // .. ETX
            next_substat(pFaxOp);
        }
        return S_FAX_ROUND;

    case Fax_Step_4:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut4000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            return Fax_DcsTimes(pFaxOp);
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_5:
        //rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3000); //masked by xxh for SC-84, 2007.23
        rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut4000); //added by xxh for SC-84, 2007.23

        if (rc == S_FAX_OK)
        {
            start_wait(pFaxOp, ClockCount, FAX_TimeOut4000);//added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++Start+++added by xxh for phone_fax, 2003.7.23
        if (rc == S_FAX_Reset)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);  //中断底层
            return Fax_DcsTimes(pFaxOp); //by xxh for support ECM
        }

        //+++end+++added by xxh for phone_fax, 2003.7.23
        return rc;

    case Fax_Step_6:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);  //中断底层
            return Fax_DcsTimes(pFaxOp);
        }
        else
        {
            //pFaxOp->nDcsTimes = 0;  //added by xxh for support ECM
            return S_FAX_ROUND;
        }

    case Fax_Step_7:

        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut4000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);        // reverse the bits

            switch (rc&0x7f)          // process based on message type
            {
            case FAX_FCF_NSF:
            case FAX_FCF_DIS:
            case FAX_FCF_CSI:
				rc = Reverse_Byte(pFaxOp->msg.hmsg.ctl_fld);	//added by xxh for 
				if (rc == FAX_CTL_FF)
				{
					pFaxOp->nextspeed = pFaxOp->speed;
					return S_FAX_SendDCS;
				}
				else
				{
					pFaxOp->msg.hmsg.len = 0;                               // initialize length
					pFaxOp->nxtchar   = (char*)pFaxOp->msg.cmsg;                    // .. and next receive pointer
					HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
					Set_SubStat(pFaxOp, Fax_Step_5);
					return S_FAX_ROUND;
				}
				
                //pFaxOp->nextspeed = pFaxOp->speed;
                //return S_FAX_SendDCS;
                break;
            case FAX_FCF_CFR:              // confirmation
                Display_Msg(pFaxOp, 28);
                //准备一页数据的发送
                ResetEcmSendPara(pFaxOp, 256);

                if (PageSendHandler(pCh, Fax_Page_HaveNextPage))
                {
                    PageSendHandler(pCh, Fax_Page_Start);
					//+++start+++	added by xxh for T6
					//DbgPrint("#%d load page", pCh->nAppCh);
					pFaxOp->nPageStep = Fax_Page_LoadPage;
					next_substat(pFaxOp);
					return S_FAX_ROUND;	
					//+++end+++		added by xxh for T6
					//masked by xxh for T6
					//PageSendHandler(pCh, Fax_Page_LoadPage);//数据进行加载
                    //return S_FAX_PhaseC;           // send the document
                }
                else
                {
                    return S_FAX_PhaseE;
                }

            case FAX_FCF_FTT:              // failure to train

                Display_Msg(pFaxOp, 30);          // update the status

                if (pFaxOp->speed != 24)
                {
                    return S_FAX_SendDCS;          // next pFaxOp->speed and retry session
                }
                else
                {
                    //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
                    pFaxOp->bFaxToPhone = 1;
                    pFaxOp->nFaxEndReason = Fax_End_Train_Fail;
                    return S_FAX_Reset;
                    //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
                    //return S_FAX_PhaseE;
                }

            default:

                // unknown message
                pFaxOp->bFaxToPhone = 1;//added by xxh for phone_fax, 2003.7.23
                pFaxOp->nFaxEndReason = Fax_End_Unknown_Frame; //added by xxh for Fax Fail Reason, 2008.1.4
                return S_FAX_Reset;         // .. declare an error
            }
        }

        return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_8:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
//			DbgPrint("#%d LoadOk -->Send", pCh->nAppCh);
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }

    return S_FAX_ROUND;
}

int PhaseC(PCH_INFO pCh)
{
    int i;
    PFAX_OP pFaxOp = &pCh->FaxOp;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 29);                   // update the status
        pFaxOp->page_offset = 0;
		//+++start+++ added by netwolf for 容错,2010.09.09
		//+++因为是多线程，所以这里需再一次判断确认
		if(!pFaxOp->ImagTag.pvImagBuf)
		{
			pFaxOp->nFaxEndReason = Fax_End_Page_Error;
			pFaxOp->bFaxToPhone=1;
			return S_FAX_Reset;
		}
		//+++start+++ added by netwolf for 容错,2010.09.09
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_SILENT, FAX_OK, FAX_ERR, FAX_TimeOut4000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK || rc == S_FAX_Reset) //added by xxh for alibaba test, 2004.8.7
        {
            pFaxOp->bFaxToPhone = 0; //added by xxh for Fax fail Reason, 2008.1.4

            switch (pFaxOp->speed)
            {
            case 24: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_24);  break;
            case 48: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_48);  break;
            case 72: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_72);  break;
            case 96: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_96);  break;
            case 73: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_72S);  break;
            case 97: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_96S);  break;
                //+++start+++ added by xxh for send 14400, 2004.12.22
            case 120: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_120S); break;//added by lgr for 14400 receive, 2006.10.9
                //+++end+++  added by xxh for send 14400, 2004.12.22
            case 144: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_144S); break;
                //+++end+++  added by xxh for send 14400, 2004.12.22
            }

            next_substat(pFaxOp);

            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_2:
        rc = wait_for(pCh, pFaxOp->msgbuf, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            pFaxOp->xoff_received = 0;
            pFaxOp->send_size  = pFaxOp->speed * FAX_IntTime / (2 * 5) + 20;//added by xxh for 40ms to 24ms, 2005.12.07
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Send_Data;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_3:
        char ru;

        if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &ru) == 1)
        {
            if (ru == XOFF)
            {
                pFaxOp->xoff_received = 1;
                sprintf(pFaxOp->MsgBuf, "XOFF");
            }
            else
            {
                pFaxOp->xoff_received = 0;
                sprintf(pFaxOp->MsgBuf, "XON");
            }
        }

        if (pFaxOp->xoff_received) break;

        if ((i = HwGetTxBufRemain(pCh->nBId, pCh->nBCh)) < 14) break;

        i = pFaxOp->pagelen > (i - 12) ? (i - 12) : pFaxOp->pagelen;

        //i = (pFaxOp->pagelen > pFaxOp->send_size) ?  pFaxOp->send_size : pFaxOp->pagelen;

        //if(i > (HwGetTxBufRemain(pCh->nBId, pCh->nBCh) - 10)) //added by xxh for 软传真支持4路, 2004.2.9
        // break; //管道缓存空间不够，等待
        HwWriteTxBuf(pCh->nBId, pCh->nBCh, i, (PCHAR)pFaxOp->ImagTag.pvImagBuf + pFaxOp->page_offset);

        pFaxOp->pagelen  -= i;

        pFaxOp->page_offset += i;

        sprintf(pFaxOp->MsgBuf, "file%d  page%d  paglen=%d speed=%d", pFaxOp->curFileNum, pFaxOp->page_count, pFaxOp->pagelen,pFaxOp->speed);

        if (pFaxOp->pagelen == 0)
        {
            pFaxOp->waittimes = 0; //重发次数清0

            if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
            {
                HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)DLE);
                HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);
                return S_FAX_PhaseD;
            }

            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x00);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x08);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x80);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x00);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x08);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x80);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x00);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x08);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)0x80);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)DLE);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);
            return S_FAX_PhaseD;
        }

        return S_FAX_ROUND;
    }

    return S_FAX_ROUND;
}

int PhaseD(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:

        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            PageSendHandler(pCh, Fax_Page_End);
            //+++start+++ added by xxh for support ECM, 2006.11.29

            if (pFaxOp->EcmTab.bEcmOp && pFaxOp->EcmTab.bEcmConnect)
            {
                return S_FAX_SendPPS;
            }

            //+++end+++  added by xxh for support ECM, 2006.11.29
            PageSendHandler(pCh, Fax_Page_PlusPage);

            PageSendHandler(pCh, Fax_Page_DoI);

            if (PageSendHandler(pCh, Fax_Page_HaveNextPage))
			{
				if(pFaxOp->bNextPageDif)	//0--下页不相同 1--下页相同
						return S_FAX_NextPage;           // a. yes ... send another
				else	return S_FAX_NextPage_EOM;
			}
            else
                return S_FAX_AllSent;               // else .. all sent
        }

        return rc;
    }

    return S_FAX_ROUND;
}

//+++start+++ added by xxh for support ECM, 2006.11.29
int ECMHaveNextPage(PFAX_OP pFaxOp)
{
    return 0;
}

int MoveToPrePage(PFAX_OP pFaxOp)
{
    HANDLE hFile = pFaxOp->fax_handle;
    SetFilePointer(hFile, pFaxOp->ImagTag.dwProIdfOff, NULL, FILE_BEGIN);
    return 1;
}

int Ecm_Send_RR(PCH_INFO pCh)
{
    PFAX_OP  pFaxOp = &pCh->FaxOp;
    PFAX_ECM pFaxEcm = &pFaxOp->EcmTab;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag = FALSE;        // dle not seen yet
        pFaxOp->msg.hmsg.len = 0;        // initialize length
        pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;    // .. and next receive pointer

        Display_Msg(pFaxOp, 40);
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_RR;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut280); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }
        else if (rc == S_FAX_Reset)
        {
            if (pFaxOp->nMCFTimes++ < 3)
            {
                pFaxOp->SubStat = 0;
                pFaxOp->bFaxToPhone = 0;
                return S_FAX_ROUND;
            }

            pFaxOp->bFaxToPhone = 1;

            pFaxOp->nFaxEndReason = Fax_End_Send_RR; //added by xxh for 240D for Fax, 2008.2.28
        }

        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000); //added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }
        else if (rc == S_FAX_Reset)
        {
            if (pFaxOp->nMCFTimes++ < 3)
            {
                pFaxOp->SubStat = 0;
                pFaxOp->bFaxToPhone = 0;
                return S_FAX_ROUND;
            }

            pFaxOp->bFaxToPhone = 1;

            pFaxOp->nFaxEndReason = Fax_End_Send_RR; //added by xxh for 240D for Fax, 2008.2.28
        }

        return rc;

    case Fax_Step_4:
        rc = wait_for(pCh, (char *)FAX_RX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut4000);

        if (rc == S_FAX_OK)
        {
            start_wait(pFaxOp, ClockCount, FAX_TimeOut4000);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);//中断底层

            if (pFaxOp->nMCFTimes++ < 3)
            {
                pFaxOp->SubStat = 0;
                pFaxOp->bFaxToPhone = 0;
                return S_FAX_ROUND;
            }

            pFaxOp->bFaxToPhone  = 1;

            pFaxOp->nFaxEndReason = Fax_End_Send_RR; //added by xxh for 240D for Fax, 2008.2.28
        }

        return rc;

    case Fax_Step_5:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            if (pFaxOp->nMCFTimes++ < 3)
            {
                pFaxOp->SubStat = 0;
                pFaxOp->bFaxToPhone = 0;
                return S_FAX_ROUND;
            }

            pFaxOp->bFaxToPhone  = 1;

            pFaxOp->nFaxEndReason = Fax_End_Send_RR; //added by xxh for 240D for Fax, 2008.2.28
            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

    case Fax_Step_6:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //clear resend timer
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            switch (rc & 0x7f)   // process based on message type
            {
            case FAX_FCF_RNR:  //added by xxh for song yao qiu gai de
                pFaxOp->nMCFTimes = 0; //三次重发
                //+++start+++ added by xxh for 240D for Fax, 2008.2.28

                if ((DWORD)(ClockCount - pFaxOp->dwRRT5) > FAX_TimeOut60000)
                {
                    pFaxOp->bFaxToPhone  = 1;
                    pFaxOp->nFaxEndReason = Fax_End_RR_T5;
                    return S_FAX_Reset;
                }

                //+++end+++  added by xxh for 240D for FAx, 2008.2.28
                return S_FAX_RNR_RR;

            case FAX_FCF_MCF:  // message confirmation
            case FAX_FCF_PIP:
            case FAX_FCF_ERR:
            case FAX_FCF_PIN:
                ResetEcmSendPara(pFaxOp, 256);

                if (pFaxEcm->ucPartialFlag == For_Page)
                {
                    PageSendHandler(pCh, Fax_Page_PlusPage);
                    //ResetEcmSendPara(pFaxOp, 256);

                    if (PageSendHandler(pCh, Fax_Page_Start))
                    {
						//+++start+++	added by xxh for T6
						pFaxOp->nPageStep = Fax_Page_LoadPage;		//by xxh for T6
						next_substat(pFaxOp);
						return S_FAX_ROUND;	
						//+++end+++		added by xxh for T6
						//PageSendHandler(pCh, Fax_Page_LoadPage);
						//return S_FAX_PhaseC;
                    }
                    else
                    {
                        pFaxOp->ucFaxEnd = 1;
                        pFaxOp->fax_error = 0;
                        PageSendHandler(pCh, Fax_Page_Reset);
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    }
                }
                else
                {
					//+++start+++ changed by netwolf for 统一内存大小,2010,12.03
#ifdef CODEC_WITH_BLOCKS
					if (pFaxOp->bFlag == FAX)
					{
#endif
						if (!PartialPageHandle(pFaxOp))
						{
							return S_FAX_Reset;
						}
						return S_FAX_PhaseC;
#ifdef CODEC_WITH_BLOCKS
					}
					else
					{
						pFaxOp->nPageStep = Fax_Page_LoadBlock;
						next_substat(pFaxOp);
						return S_FAX_ROUND;	
					}
#endif
					//+++ end +++ changed by netwolf for 统一内存大小,2010,12.03
                }
                break;
            default:
                return S_FAX_ROUND;
            }
        }
        return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:		//by xxh for T6
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    default:
        return S_FAX_ROUND;
    }
}

int Ecm_Send_PPS(PCH_INFO pCh)
{
    int i;
    UCHAR uc[10];
    PFAX_OP pFaxOp = &pCh->FaxOp;
    PFAX_ECM pFaxEcm = &pFaxOp->EcmTab;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
    //int nFrame;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag = FALSE;        // dle not seen yet
        pFaxOp->msg.hmsg.len = 0;        // initialize length
        pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;    // .. and next receive pointer

        Display_Msg(pFaxOp, 40);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut800);

        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_PPS | 0x80;

        if (pFaxOp->EcmTab.ucPartialFlag == For_Page) //表示
        {
            ClearPartialMem(pFaxOp);
            PageSendHandler(pCh, Fax_Page_DoI);

            if (PageSendHandler(pCh, Fax_Page_HaveNextPage))
			{
				if(pFaxOp->bNextPageDif)
					pFaxOp->msg.hmsg.data[0] = FAX_FCF_MPS | 0x80; //由是否有下一页来决定
				else
					pFaxOp->msg.hmsg.data[0] = FAX_FCF_EOM | 0x80;//发送Eom，发送不同页，从phaseB开始
			}
            else
                pFaxOp->msg.hmsg.data[0] = FAX_FCF_EOP | 0x80;
        }
        else
        {
            pFaxOp->msg.hmsg.data[0] = 0;
        }

        uc[1] = pFaxOp->page_count;       //一共只有1也页，而且没有超过255包数据

        uc[2] = pFaxOp->EcmTab.nBlockNO;

        uc[3] = (pFaxOp->EcmTab.nFrameNO == 0) ? 0 : (pFaxOp->EcmTab.nFrameNO - 1); //这里需要做文章

        pFaxOp->nMsgLen = 1;

        for (i = 1; i < 4; i++)
        {
            pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = uc[i];

            if (uc[i] == 0x10)
            {
                pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = 0x10;
            }
        }

        //pFaxOp->msg.hmsg.data[3] = nFrame;//pFaxOp->EcmTab.nRSMaxFrame;
        pFaxOp->msg.hmsg.addr  = FAX_ADDR;     // set the address field

        pFaxOp->msg.hmsg.ctl_fld = FAX_CTL | FINAL;    // .. and the control field

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = DLE;

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = ETX;

        //pFaxOp->msg.hmsg.data[4] = DLE;
        //pFaxOp->msg.hmsg.data[5] = ETX;
        Reverse_Bytes(pFaxOp->msg.cmsg, 4);

        start_wait(pFaxOp, ClockCount, FAX_TimeOut400);

        next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_1:  //for 0.8s delay
        if (Fax_TimeOut(pFaxOp, ClockCount))
            next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 3 + pFaxOp->nMsgLen, (char*)pFaxOp->msg.cmsg);  //send it
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)   //if faile, resend it
        {
            //added by xxh for Fax Fail Reason
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset); //以后可以考虑
        }

        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);  //by xxh for support ECM
        }

        return rc;

    case Fax_Step_4:
        rc = wait_for(pCh, (char *)FAX_RX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3400);

        if (rc == S_FAX_OK)
        {
            start_wait(pFaxOp, ClockCount, FAX_TimeOut3600);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);//中断底层
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        }

        return rc;

    case Fax_Step_5:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

    case Fax_Step_6:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //clear resend timer
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            switch (rc & 0x7f)   // process based on message type
            {
            case FAX_FCF_RNR:  //added by xxh for song yao qiu gai de
                pFaxOp->nMCFTimes = 0; //三次重发
                pFaxOp->dwRRT5 = ClockCount; //added by xxh for 240D for Fax, 2008.2.28
                return S_FAX_RNR_RR;

			case FAX_FCF_DCN:
				DbgPrint("Get DCN");
				ResetEcmSendPara(pFaxOp, 256);
				if (PageSendHandler(pCh, Fax_Page_Start)) //有下一页，失败结束
				{
					pFaxOp->bFaxToPhone = 1;
					pFaxOp->nFaxEndReason = Fax_End_Rcv_DCN;
					return S_FAX_Reset;
				}
				else			//无下一页，表示成功
				{
					pFaxOp->ucFaxEnd = 1;
					pFaxOp->bFaxToPhone = 0;
                    pFaxOp->fax_error = 0;
                    PageSendHandler(pCh, Fax_Page_Reset);
					return S_FAX_Reset;
				}

            case FAX_FCF_MCF:  // message confirmation
            case FAX_FCF_PIP:
                ResetEcmSendPara(pFaxOp, 256);

                if (pFaxEcm->ucPartialFlag == For_Page)
                {
                    PageSendHandler(pCh, Fax_Page_PlusPage);
                    //ResetEcmSendPara(pFaxOp, 256);
					if(!pFaxOp->bNextPageDif)
					{
//						DbgPrint("Send to PhaseB b4%d", pFaxOp->wB4Flag);
						return S_FAX_PhaseB;
					}
                    if (PageSendHandler(pCh, Fax_Page_Start))
                    {
						//+++start+++	added by xxh for T6
						pFaxOp->nPageStep = Fax_Page_LoadPage;
						next_substat(pFaxOp);
						return S_FAX_ROUND;
						//+++end+++		added by xxh for T6
                        //PageSendHandler(pCh, Fax_Page_LoadPage);	//masked by xxh for T6
                        //return S_FAX_PhaseC;
                    }
                    else
                    {
                        pFaxOp->ucFaxEnd = 1;
                        pFaxOp->fax_error = 0;
                        PageSendHandler(pCh, Fax_Page_Reset);
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    }
                }
                else
				{
					//+++start+++ changed by netwolf for 统一内存大小,2010,12.03
#ifdef CODEC_WITH_BLOCKS
					if (pFaxOp->bFlag == FAX)
					{
#endif
						if (!PartialPageHandle(pFaxOp))
						{
							return S_FAX_Reset;
						}
						return S_FAX_PhaseC;
#ifdef CODEC_WITH_BLOCKS
					}
					else
					{
						pFaxOp->nPageStep = Fax_Page_LoadBlock;
						next_substat(pFaxOp);
						return S_FAX_ROUND;	
					}
#endif
					//+++ end +++ changed by netwolf for 统一内存大小,2010,12.03
                }

                break;

            case FAX_FCF_RTN: //这些都不支持ECM，属于非正常消息
            case FAX_FCF_RTP:
            case FAX_FCF_PIN:
                ResetEcmSendPara(pFaxOp, 256);

                if (pFaxEcm->ucPartialFlag == For_Partial)
                    PageSendHandler(pCh, Fax_Page_DoI);

                //还不知道怎么处理呢，要参照Asterisk代码，对于人工干预进行处理
                if (PageSendHandler(pCh, Fax_Page_Start))
                {
                    //这里需要对B型卡和C型卡做出不同的处理
                    pFaxOp->nextspeed = 96;//next train speed =96 //added by xxh for 软传真支持4路, 2004.2.9
                    return S_FAX_SendDCS;
                }
                else
                    return S_FAX_PhaseE; //发送 EOP 后，报文证实

            case FAX_FCF_PPR:
                EcmAnalyzePPR(pFaxOp);  //分析对方的反馈

                if (++pFaxOp->EcmTab.nRSTimes % 4 == 0)
                {
                    pFaxOp->waittimes  = 0;

                    if (pFaxOp->EcmTab.nEcmCTCTimes++ < 1)
                    {
                        return S_FAX_CTC_CTR;
                    }
                    else
                    {
                        return S_FAX_EOR_ERR;
                    }
                }
                return S_FAX_RepeatECMPage; //进行数据重发

            default:
                return S_FAX_Reset;
            }
        }
        return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }

    return S_FAX_ROUND;
}

char Ecm_Send_CTC(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 43);
        pFaxOp->nxtchar    = (char *) pFaxOp->msg.cmsg;
        pFaxOp->msg.hmsg.data[0] = 0;
        pFaxOp->speed = pFaxOp->nextspeed;

        switch (pFaxOp->speed)         // based on selected pFaxOp->speed
        {
        case 144:
            pFaxOp->msg.hmsg.data[1] = 0x44;
            if (pFaxOp->bOpFax144) pFaxOp->nextspeed = 120;//added by xxh for send 14400, 2004.12.22
            else     pFaxOp->nextspeed = 96;
            break;

        case 120:
            pFaxOp->msg.hmsg.data[1] = 0x54;
            pFaxOp->nextspeed = 97;
            break;

        case 97:
            pFaxOp->msg.hmsg.data[1] = 0x64;
            pFaxOp->nextspeed = 73;
            break;

        case 73:
            pFaxOp->msg.hmsg.data[1] = 0x74;
            pFaxOp->nextspeed = 96;
            break;

        case 96:
            pFaxOp->msg.hmsg.data[1] = 0x60;
            pFaxOp->nextspeed = 72;
            break;

        case 72:
            pFaxOp->msg.hmsg.data[1] = 0x70;
            pFaxOp->nextspeed = 48;
            break;

        case 48:
            pFaxOp->msg.hmsg.data[1] = 0x50;
            pFaxOp->nextspeed = 24;
            break;

        case 24:
            pFaxOp->msg.hmsg.data[1] = 0x40;
            break;
        }

        if (pFaxOp->is_fine)  pFaxOp->msg.hmsg.data[1] |= 0x02;
        pFaxOp->msg.hmsg.addr			= FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld		= FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.fax_ctl_fld	= FAX_FCF_CTC | 0x80;  // .. and fax control field
        pFaxOp->msg.hmsg.data[2]		= DLE;
        pFaxOp->msg.hmsg.data[3]		= ETX;
        Reverse_Bytes(pFaxOp->msg.cmsg, 5);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut400);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }
        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3000);//added by xxh for 40ms to 24ms, 2005.12.07
        if (rc == S_FAX_OK) //准备接收CTR
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 7, (char*) pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        }

        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);  //by xxh for support ECM
        }

        return rc;

    case Fax_Step_4:
        rc = wait_for(pCh, (char *)FAX_RX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3400);

        if (rc == S_FAX_OK)
        {
            start_wait(pFaxOp, ClockCount, FAX_TimeOut3600);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);//中断底层
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        }

        return rc;

    case Fax_Step_5:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

    case Fax_Step_6:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //clear resend timer
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            switch (rc)   // process based on message type
            {
            case FAX_FCF_CTR:
                pFaxOp->nCTCFlag = 1; //added by xxh for Ganada Fax, 2008.2.18
                return S_FAX_RepeatECMPage;
                //+++start+++ added by xxh for Ganada Fax, 2008.2.18
            case FAX_FCF_DCN:
                pFaxOp->nFaxEndReason = Fax_End_DCN_CTC;
                return S_FAX_Reset;
                //+++end+++  added by xxh for Ganada Fax, 2008.2.18
            default:
                PageSendHandler(pCh, Fax_Page_PlusPage);
                ResetEcmSendPara(pFaxOp, 256);
                if (PageSendHandler(pCh, Fax_Page_Start))
                {
					pFaxOp->nPageStep = Fax_Page_LoadPage;
					next_substat(pFaxOp);
					return S_FAX_ROUND;
                    //PageSendHandler(pCh, Fax_Page_LoadPage);
                    //return S_FAX_PhaseC;
                }
                else
                {
                    pFaxOp->ucFaxEnd = 1;
                    PageSendHandler(pCh, Fax_Page_Reset);
                    return S_FAX_PhaseE; //发送 EOP 后，报文证实
                }
                return S_FAX_Reset;
            }
        }

        return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }

    return S_FAX_ROUND;
}

char Ecm_Send_EOR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 44);
        ResetEcmSendPara(pFaxOp, 256);
        pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_EOR | 0x80;  // .. and fax control field
        pFaxOp->nxtchar     = (char *) pFaxOp->msg.cmsg;

        if (PageSendHandler(pCh, Fax_Page_HaveNextPage) || pFaxOp->EcmTab.ucPartialFlag == For_Partial)
            pFaxOp->msg.hmsg.data[0] = FAX_FCF_MPS;   //由是否有下一页来决定
        else
            pFaxOp->msg.hmsg.data[0] = FAX_FCF_EOP;

        pFaxOp->msg.hmsg.data[1] = DLE;

        pFaxOp->msg.hmsg.data[2] = ETX;

        Reverse_Bytes(pFaxOp->msg.cmsg, 4);

        start_wait(pFaxOp, ClockCount, FAX_TimeOut400);

        next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_1:
        if (Fax_TimeOut(pFaxOp, ClockCount))  next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK) //准备接收CTR
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 6, (char*) pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        }

        return rc;

    case Fax_Step_3:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);  //by xxh for support ECM
        }

        return rc;

    case Fax_Step_4:
        rc = wait_for(pCh, (char *)FAX_RX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3400);

        if (rc == S_FAX_OK)
        {
            start_wait(pFaxOp, ClockCount, FAX_TimeOut3600);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        if (rc == S_FAX_Reset)
        {
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE);//中断底层
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        }

        return rc;

    case Fax_Step_5:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

    case Fax_Step_6:
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //clear resend timer
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            switch (rc)   // process based on message type
            {
            case FAX_FCF_ERR:
                ResetEcmSendPara(pFaxOp, 256);

                if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
                {
                    ClearPartialMem(pFaxOp);
                    PageSendHandler(pCh, Fax_Page_PlusPage);

                    if (PageSendHandler(pCh, Fax_Page_Start))
                    {
						//+++start+++	added by xxh for T6
						pFaxOp->nPageStep = Fax_Page_LoadPage;
						next_substat(pFaxOp);
						return S_FAX_ROUND;		
						//+++end+++		added by xxh for T6
                        //PageSendHandler(pCh, Fax_Page_LoadPage);	//masked by xxh for T6
                        //return S_FAX_PhaseC;
                    }
                    else
                    {
                        pFaxOp->ucFaxEnd = 1;
                        PageSendHandler(pCh, Fax_Page_Reset);
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    }
                }
                else
                {
					//+++start+++ changed by netwolf for 统一内存大小,2010,12.03
#ifdef CODEC_WITH_BLOCKS
					if (pFaxOp->bFlag == FAX)
					{
#endif
						if (!PartialPageHandle(pFaxOp))
						{
							return S_FAX_Reset;
						}
						return S_FAX_PhaseC;
#ifdef CODEC_WITH_BLOCKS
					}
					else
					{
						pFaxOp->nPageStep = Fax_Page_LoadBlock;
						next_substat(pFaxOp);
						return S_FAX_ROUND;	
					}
#endif
					//+++ end +++ changed by netwolf for 统一内存大小,2010,12.03
                }

            default:

                ResetEcmSendPara(pFaxOp, 256);

                if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
                {
                    ClearPartialMem(pFaxOp);
                    PageSendHandler(pCh, Fax_Page_PlusPage);

                    if (PageSendHandler(pCh, Fax_Page_Start))
                    {
						pFaxOp->nPageStep = Fax_Page_LoadPage;
						next_substat(pFaxOp);
						return S_FAX_ROUND;		
                        //PageSendHandler(pCh, Fax_Page_LoadPage);
                        //return S_FAX_PhaseC;
                    }
                    else
                    {
                        pFaxOp->ucFaxEnd = 1;
                        PageSendHandler(pCh, Fax_Page_Reset);
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    }
                }
                else
                {
					//+++start+++ changed by netwolf for 统一内存大小,2010,12.03
#ifdef CODEC_WITH_BLOCKS
					if (pFaxOp->bFlag == FAX)
					{
#endif
						if (!PartialPageHandle(pFaxOp))
						{
							return S_FAX_Reset;
						}
						return S_FAX_PhaseC;
#ifdef CODEC_WITH_BLOCKS
					}
					else
					{
						pFaxOp->nPageStep = Fax_Page_LoadBlock;
						next_substat(pFaxOp);
						return S_FAX_ROUND;	
					}
#endif
					//+++ end +++ changed by netwolf for 统一内存大小,2010,12.03
                }
            }
        }

        return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }

    return S_FAX_ROUND;
}

char Ecm_RepeatData(PCH_INFO pCh)
{
    int i;
    PUCHAR puc = NULL;

    PFAX_OP pFaxOp = &pCh->FaxOp;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 41);                   // update the status
        pFaxOp->page_offset = 0;
		//+++start+++ added by netwolf for 容错,2010.09.09
		//因为是多线程，所以这里需再一次判断确认
		/*if(!pFaxOp->ImagTag.pvImagBuf)
		{
			pFaxOp->nFaxEndReason = Fax_End_Page_Error;
			pFaxOp->bFaxToPhone=1;
			return S_FAX_Reset;
		}*/
		//+++ end +++ added by netwolf for 容错,2010.09.09
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        rc = wait_for(pCh, (char *)FAX_SILENT, FAX_OK, FAX_ERR, FAX_TimeOut4000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
            switch (pFaxOp->speed)
            {
            case 24: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_24);  break;
            case 48: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_48);  break;
            case 72: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_72);  break;
            case 96: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_96);  break;
                //case 97: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_96S); break; //masked by xxh for Ganada Fax, 2008.2.18
                //case 73: strcpy(pFaxOp->msgbuf,FAX_TX_DATA_72S); break; //added by xxh for support v.17
                //case 120:strcpy(pFaxOp->msgbuf,FAX_TX_DATA_120S); break;
                //case 144:strcpy(pFaxOp->msgbuf,FAX_TX_DATA_144S); break;
            case 97:

                if (pFaxOp->nCTCFlag) strcpy(pFaxOp->msgbuf, FAX_TX_DATA_96L); //added by xxh for Ganada Fax, 2008.2.18
                else     strcpy(pFaxOp->msgbuf, FAX_TX_DATA_96S);

                break;

            case 73:
                if (pFaxOp->nCTCFlag) strcpy(pFaxOp->msgbuf, FAX_TX_DATA_72L); //added by xxh for Ganada Fax, 2008.2.18
                else     strcpy(pFaxOp->msgbuf, FAX_TX_DATA_72S);

                break;//added by xxh for support v.17

            case 120:
                if (pFaxOp->nCTCFlag) strcpy(pFaxOp->msgbuf, FAX_TX_DATA_120L);//added by xxh for Ganada Fax, 2008.2.18
                else     strcpy(pFaxOp->msgbuf, FAX_TX_DATA_120S);

                break;

            case 144:
                if (pFaxOp->nCTCFlag) strcpy(pFaxOp->msgbuf, FAX_TX_DATA_144L);//aded by xxh for Ganada Fax, 2008.2.18
                else     strcpy(pFaxOp->msgbuf, FAX_TX_DATA_144S);

                break;
            }

            pFaxOp->nCTCFlag = 0; //added by xxh for Ganada Fax, 2008.2.18

            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_2:
        rc = wait_for(pCh, pFaxOp->msgbuf, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            next_substat(pFaxOp);
            pFaxOp->send_size  = pFaxOp->speed * FAX_IntTime / (2 * 5) + 20;//added by xxh for 40ms to 24ms, 2005.12.07
            //if(pFaxOp->EcmTab.nRSTimes && pFaxOp->EcmTab.nRSBufLen)
            //{
            //}
            //else
            EcmMoveRsPack(pFaxOp);
            pFaxOp->EcmTab.nRSOffset = 0;
            pFaxOp->pagelen = pFaxOp->EcmTab.nRSBufLen;
            return S_FAX_ROUND;
        }

        return rc;

    case Fax_Step_3:
        char ru;

        if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &ru) == 1)
        {
            if (ru == XOFF)
            {
                pFaxOp->xoff_received = 1;
                sprintf(pFaxOp->MsgBuf, "XOFF");
            }
            else
            {
                pFaxOp->xoff_received = 0;
                sprintf(pFaxOp->MsgBuf, "XON");
            }
        }

        if ((i = HwGetTxBufRemain(pCh->nBId, pCh->nBCh)) < 12) break;

        i = pFaxOp->pagelen > (i - 12) ? (i - 12) : pFaxOp->pagelen;

        //i = pFaxOp->pagelen > pFaxOp->send_size ? pFaxOp->send_size : pFaxOp->pagelen;
        //if(i > (HwGetTxBufRemain(pCh->nBId, pCh->nBCh) - 10)) //added by xxh for 软传真支持4路, 2004.2.9
        // break;
        HwWriteTxBuf(pCh->nBId, pCh->nBCh, i, (PCHAR)pFaxOp->EcmTab.pucRSBuf + pFaxOp->page_offset);

        pFaxOp->page_offset += i;

        pFaxOp->pagelen  -= i;

        //add by mjb 2001.11.15
        sprintf(pFaxOp->MsgBuf, "file%d page%d resend len=%d",
                pFaxOp->curFileNum, pFaxOp->page_count, pFaxOp->pagelen);

        if (pFaxOp->pagelen == 0)
        {
            pFaxOp->waittimes = 0;
            ClearEcmRSBuf(pFaxOp);//销毁重发队列数据
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)DLE);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);
            return S_FAX_PhaseD;
        }

        return S_FAX_ROUND;
    }

    return S_FAX_ROUND;
}

//+++end+++  added by xxh for support ECM, 2006.11.29

int Send_MPS_FAX_EOP_DCN(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    //DWORD ClockCount = *(pCh->pdwHwIntCnt)/5;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag = FALSE;        // dle not seen yet
        pFaxOp->msg.hmsg.len = 0;                               // initialize length
        pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;             // .. and next receive pointer

        switch (pFaxOp->FaxStat)
        {
		case S_FAX_NextPage_EOM:	//接下来发不同页
			Display_Msg(pFaxOp, 59);
            start_wait(pFaxOp, ClockCount, FAX_TimeOut800);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_EOM | 0x80;              // .. and fax control field
			break;
        case S_FAX_NextPage:
            Display_Msg(pFaxOp, 32);
            start_wait(pFaxOp, ClockCount, FAX_TimeOut800);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_MPS | 0x80;              // .. and fax control field
            break;

        case S_FAX_AllSent:
            Display_Msg(pFaxOp, 33);
            pFaxOp->fax_error = 0;
            pFaxOp->ucFaxEnd = 1; //added by xxh for 软传真支持4路, 2004.2.9
            start_wait(pFaxOp, ClockCount, FAX_TimeOut800);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_EOP | 0x80;              // .. and fax control field
            break;

        case S_FAX_PhaseE:
            Display_Msg(pFaxOp, 34);
            start_wait(pFaxOp, ClockCount, FAX_TimeOut280);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_DCN | 0x80;              // .. and fax control field
            break;
        }

        pFaxOp->msg.hmsg.addr			= FAX_ADDR;             // set the address field
        pFaxOp->msg.hmsg.ctl_fld		= FAX_CTL | FINAL;		// .. and the control field
        pFaxOp->msg.hmsg.data[0]		= DLE;                  // .. add DLE
        pFaxOp->msg.hmsg.data[1]		= ETX;                  // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);						// reverse the bits

        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        //if(ClockCount - pFaxOp->start_time>pFaxOp->wait_time)

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:
        //rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, 150); // see if we connect
        //added by xxh for 40ms to 24ms, 2005.12.07
        rc = wait_for(pCh, (char *)FAX_TX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut6000);

        if (rc == S_FAX_OK)
        {
            HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
        if (rc == S_FAX_Reset)
        {
            if (pFaxOp->FaxStat == S_FAX_AllSent)
                return S_FAX_PhaseE;
            else if (pFaxOp->FaxStat == S_FAX_NextPage)
            {
                if (pFaxOp->waittimes++ < 3)
                {
                    pFaxOp->SubStat = 0;
                    return S_FAX_ROUND;
                }
            }
        }

        //+++end+++   added by xxh for 软传真支持4路, 2004.2.9
        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Send_Frame;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        return rc;

    case Fax_Step_3:
        //rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, 150);      // .. or NO CARRIER
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            if (pFaxOp->FaxStat == S_FAX_PhaseE)
                return S_FAX_Reset;
			else if(pFaxOp->FaxStat == S_FAX_NextPage_EOM)
			{
				return S_FAX_PhaseB;
			}
            else
            {
                next_substat(pFaxOp);
                return S_FAX_ROUND;
            }
        }

        //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
        if (rc == S_FAX_Reset)
        {
            if (pFaxOp->FaxStat == S_FAX_AllSent)
                return S_FAX_PhaseE;
            else if (pFaxOp->FaxStat == S_FAX_NextPage)
            {
                if (pFaxOp->waittimes++ < 3)
                {
                    pFaxOp->SubStat = 0;
                    return S_FAX_ROUND;
                }
            }
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Send_Frame;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        //+++end+++   added by xxh for 软传真支持4路, 2004.2.9
        return rc;

    case Fax_Step_4:
        //masked by xxh for 软传真支持4路, 2004.2.23
        //rc = wait_for(pCh,(char *)FAX_RX_HDLC,FAX_CONN, FAX_NO_CARR,250); // see if we connect
        //rc = wait_for(pCh, (char *)FAX_RX_HDLC, FAX_CONN, FAX_NO_CARR, 85);//added by xxh for 软传真支持4路, 2004.2.23
        //added by xxh for 40ms to 24ms, 2005.12.07
        rc = wait_for(pCh, (char *)FAX_RX_HDLC, FAX_CONN, FAX_NO_CARR, FAX_TimeOut3400);

        if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //added by xxh for 软传真支持4路, 2004.2.9
            //start_wait(pFaxOp, ClockCount, 90);
            start_wait(pFaxOp, ClockCount, FAX_TimeOut3600);//added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }

        //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
        if (rc == S_FAX_Reset)
        {
            if (pFaxOp->FaxStat == S_FAX_AllSent)
            {
                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE); //中断底层 //added by xxh for 软传真支持4路, 2004.2.9
                return S_FAX_PhaseE;
            }
            else if (pFaxOp->FaxStat == S_FAX_NextPage)
            {
                if (pFaxOp->waittimes++ < 3)
                {
                    HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_PAUSE); //中断底层 //added by xxh for 软传真支持4路, 2004.2.9
                    pFaxOp->SubStat = 0;
                    return S_FAX_ROUND;
                }
            }
        }

        //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
        if (rc == S_FAX_Reset)
        {
            pFaxOp->bFaxToPhone = 1;
            pFaxOp->nFaxEndReason = Fax_End_Rcv_Frame;
        }

        //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
        //+++end+++   added by xxh for 软传真支持4路, 2004.2.9
        return rc;

    case Fax_Step_5:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
            if (rc == S_FAX_Reset)
            {
                if (pFaxOp->FaxStat == S_FAX_AllSent)
                    return S_FAX_PhaseE;
                else if (pFaxOp->FaxStat == S_FAX_NextPage)
                {
                    if (pFaxOp->waittimes++ < 3)
                    {
                        pFaxOp->SubStat = 0;
                        return S_FAX_ROUND;
                    }
                }
            }

            //+++end+++   added by xxh for 软传真支持4路, 2004.2.9
            pFaxOp->bFaxToPhone = 1;

            pFaxOp->nFaxEndReason = Fax_End_Rcv_Frame;//added by xxh for Fax Fail Reason, 2008.1.4

            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

    case Fax_Step_6:
        //rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, 150);      // OK should follow message
        rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, FAX_TimeOut6000);//added by xxh for 40ms to 24ms, 2005.12.07

        if (rc == S_FAX_OK)
        {
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            switch (rc & 0x7f)          // process based on message type
            {
            case FAX_FCF_MCF:              // message confirmation
            case FAX_FCF_PIP:

                if (pFaxOp->FaxStat == S_FAX_NextPage)
                {
                    PageSendHandler(pCh, Fax_Page_Start);
					//++=start+++	added by xxh for T6
                    pFaxOp->nPageStep = Fax_Page_LoadPage;
					next_substat(pFaxOp);
					return S_FAX_ROUND;
					//+++end+++		added by xxh for T6
					//PageSendHandler(pCh, Fax_Page_LoadPage);	//masked by xxh for T6
                    //return S_FAX_PhaseC;
                }
                else
                {
                    //add by mjb 2001.11.14
                    if (pFaxOp->bhangup)
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    else
                    {
                        Display_Msg(pFaxOp, 2);
                        return S_FAX_Wait; //不挂机
                    }
                }

                //add by mjb 2002.02.01
            case FAX_FCF_RTN:
				pFaxOp->ucFaxEnd = 0;
                //+++start+++ added by xxh for RTN
                if (Cfg.nFlowRsdForRTN)
                {
                    MoveToPrePage(pFaxOp); //将文件移回上一页准备重新发送
                    PageSendHandler(pCh, Fax_Page_SubPage);      //本来可以将保存的数据重新发送，为了照顾数据流方式，移动文件比较好

                    if (!pFaxOp->bOpFax144)
                        pFaxOp->nextspeed = 96;

                    pFaxOp->ucFaxEnd = 0;

                    return S_FAX_SendDCS; //进入重新训练阶段
                }

                //+++end+++  added by xxh for RTN
                if (pFaxOp->FaxStat == S_FAX_NextPage)
                {
                    pFaxOp->nextspeed = 96;
                    return S_FAX_SendDCS; //进入重新训练阶段
                }
				else if(pFaxOp->FaxStat == S_FAX_AllSent)
				{
					pFaxOp->bFaxToPhone = 1;
					pFaxOp->nFaxEndReason = Fax_End_Rcv_Frame;
					return S_FAX_Reset;
				}
                else
                    return S_FAX_PhaseE;

                break;

            case FAX_FCF_RTP:
            case FAX_FCF_PIN:
                if (pFaxOp->FaxStat == S_FAX_NextPage)
                {
                    //pFaxOp->nextspeed = pFaxOp->speed; //masked by xxh for 软传真支持4路, 2004.2.9
                    if (!pFaxOp->bOpFax144)
                        pFaxOp->nextspeed = 96;//next train speed =96 //added by xxh for 软传真支持4路, 2004.2.9

                    return S_FAX_SendDCS;
                }
                else
                {
                    //add by mjb 2001.11.14
                    if (pFaxOp->bhangup)
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    else
                    {
                        Display_Msg(pFaxOp, 2);
                        return S_FAX_Wait; //不挂机
                    }
                }

                //----------------

            default:
                return S_FAX_PhaseE;
            }
        }

        return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }

    return S_FAX_ROUND;
}

//+++start+++ added by xxh for support Ecm, 2007.2.8
char FaxReceive_Stop(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp) //ECM方式
    {
        //强制写文件，可能数据不全
    }
    else             //普通数据流方式
    {

    }

    return S_FAX_Reset;
}

char FaxSend_Stop(PCH_INFO pCh)
{
    return S_FAX_Reset;
}

//+++end+++  added by xxh for supoprt Ecm, 2007.2.8

char Reset_Modem(PCH_INFO pCh)
{
    char ch;
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;//added by xxh for 40ms to 24ms, 2005.12.07

    //soft-fax change mjb 2002.08.21

    if (pCh->nHwChType == SOFTFAX_CH)
    {
        switch (pFaxOp->SubStat)
        {
        case Fax_Step_0:
			//added by netwolf for 加上SC-5296的保护机制，2010.11.12
			if(pFaxOp->nPageStep != Fax_Page_Idle)
				return S_FAX_ROUND;

			//+++start+++ added by netwolf for v.34-->v.17,2010.11.12
			//传真还没结束，只是从V.34跳转到V.17，期间申请的一些内存需要释放
			if(pFaxOp->bFaxToPhone == 2)
			{

				if(pFaxOp->issend)
				{
					if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
					{
						ReleaseRSEcm(&pFaxOp->EcmTab, 256);
						ResetEcmSendPara(pFaxOp, 256);
						ClearPartialMem(pFaxOp);
						ClearEcmRSBuf(pFaxOp);
					}
				}
				else
				{
					if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
					{
						ReleaseRSEcm(&pFaxOp->EcmTab, 256);
						ResetEcmRcvPara(pFaxOp, 256);
					}				
				}
				pFaxOp->bFaxToPhone = 0;

				pFaxOp->go   = 1;

				pFaxOp->page_count = 0;

				return S_FAX_Init;
			}
			//+++ end +++ added by netwolf for v.34-->v.17,2010.11.12

            //+++start+++ added by xxh for 软传真支持4路, 2004.2.23
            if (pFaxOp->go && pFaxOp->fax_handle != INVALID_HANDLE_VALUE) //by xxh for
            {
                pFaxOp->go = 0;
                CloseHandle(pFaxOp->fax_handle);

                if (!pFaxOp->issend) DeleteFile(pFaxOp->szFileName); //added by xxh for delete file, 2004.4.3

                pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            }
            //+++end+++  added by xxh for 软传真支持4路, 2004.2.23
			
			if (pFaxOp->issend)
            {
                PageSendHandler(pCh, Fax_Page_Reset); //added by xxh for support ECM

                if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
                {
                    ReleaseRSEcm(&pFaxOp->EcmTab, 256);
                    ResetEcmSendPara(pFaxOp, 256);
                    ClearPartialMem(pFaxOp);
                    ClearEcmRSBuf(pFaxOp);
                }
            }
            else
            {
                PageRcvHandler(pCh, Fax_Page_End);
                PageRcvHandler(pCh, Fax_Page_Reset);

                if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
                {
                    ReleaseRSEcm(&pFaxOp->EcmTab, 256);
                    ResetEcmRcvPara(pFaxOp, 256);
                }
            }
			
            if (pFaxOp->ucDcnReady != 1) pFaxOp->ucDcnReady = 0;

            pFaxOp->page_end = 1;

            //pFaxOp->fax_end  = 1;
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, DLE);

            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);

            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, "\r");

            //start_wait(pFaxOp, ClockCount,27);
            //start_wait(pFaxOp, ClockCount, FAX_TimeOut1000); //added by xxh for 40ms to 24ms, 2005.12.07
            next_substat(pFaxOp);

            return S_FAX_ROUND;

            /*case 1:
             rc=wait_for(pCh,NULL,FAX_OK, FAX_ERR,144);//added by xxh for 复位Bug, 2003.4.17
             if( rc==1 )
             {
              Display_Msg( pFaxOp,2);
              return S_FAX_Wait;                             // .. and return to caller
             }
             else if(rc == S_FAX_Reset)
             {
              HwWriteTxBuf_C(pCh->nBId,pCh->nBCh,DLE);
              HwWriteTxBuf_C(pCh->nBId,pCh->nBCh,ETX);
              HwWriteTxBuf_S( pCh->nBId, pCh->nBCh, "\r");
              start_wait(pFaxOp, ClockCount,27);
              next_substat(pFaxOp);
             }
             return rc;
             */
        case Fax_Step_1:
            //if(Fax_TimeOut(pFaxOp, ClockCount))
			//+++start+++ added by netwolf for v.34,2010.05.20
			if(HwQueryOp(pCh->nBId,pCh->nBCh,HW_QUERY_OpFaxV34) == 1)
			{
				HwSetChType(pCh->nBId,pCh->nBCh,0);
			}
			//+++ end +++ added by netwolf for v.34,2010.05.20
            return S_FAX_Wait;           // .. and return to caller*/

            //return S_FAX_ROUND;
        }
    }
    else //下面是硬传真卡，已经不支持了
    {
        switch (pFaxOp->SubStat)
        {
        case 0:
            //+++start+++ added by xxh for 软传真支持4路, 2004.2.23

            if (pFaxOp->go && pFaxOp->fax_handle != INVALID_HANDLE_VALUE) //by xxh for
            {
                pFaxOp->go = 0;
                CloseHandle(pFaxOp->fax_handle);
                pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            }

            //+++end+++  added by xxh for 软传真支持4路, 2004.2.23
            pFaxOp->page_end = 1;

            //pFaxOp->fax_end=1;
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, DLE);

            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);

            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, "\r");           // send a <CR> to modem

            start_wait(pFaxOp, ClockCount, 27);

            next_substat(pFaxOp);

            return S_FAX_ROUND;

        case 1:
            //if(ClockCount-pFaxOp->start_time>=pFaxOp->wait_time)
            if (Fax_TimeOut(pFaxOp, ClockCount))
            {
                start_wait(pFaxOp, ClockCount, 18);
                next_substat(pFaxOp);
            }

            return S_FAX_ROUND;

        case 2:
            //if (ClockCount-pFaxOp->start_time >= pFaxOp->wait_time)                  // q. timeout occur?

            if (Fax_TimeOut(pFaxOp, ClockCount))
            {
                Display_Msg(pFaxOp, 38);
                HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, FAX_RSTMDM);                       // try to reset the modem
                next_substat(pFaxOp);
                return S_FAX_ROUND;                             // a. yes .. exit now
            }

            if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &ch) != 0)      // q. any characters?
                Fax_SetStartTime(pFaxOp, ClockCount);

            //pFaxOp->start_time = ClockCount;    // a. yes.. restart timeout
            return S_FAX_ROUND;                          // .. kill any receive messages

        case 3:
            ////masked by xxh for 复位Bug, 2003.4.17
            //rc=wait_for(pCh,NULL,FAX_OK, FAX_ERR,72);  // based on response
            rc = wait_for(pCh, NULL, FAX_OK, FAX_ERR, 144);//added by xxh for 复位Bug, 2003.4.17

            if (rc == 1)
            {
                Display_Msg(pFaxOp, 2);
                return S_FAX_Wait;                             // .. and return to caller
            }

            //return rc;  //masked by xxh for 复位Bug, 2003.4.17
            return S_FAX_Wait; //added by xxh for 复位Bug, 2003.4.17
        }
    }

    return S_FAX_ROUND;
}

char wait_for(PCH_INFO pCh, char *command, char *s1, char *s2, int wait)
{
    char    c;                               // modem and line status
    PFAX_OP pFaxOp = &pCh->FaxOp;
    //DWORD ClockCount = *(pCh->pdwHwIntCnt)/5;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;//added by xxh for 40ms to 24ms, 2005.12.07
    switch (pFaxOp->SubSubStat)
    {
    case 0:

        if (command != NULL)
            HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, command);

        start_wait(pFaxOp, ClockCount, wait);

        pFaxOp->len = strlen(s1);                           // get first string's length

        if (pFaxOp->len < strlen(s2))                       // q. second string LONGer?
            pFaxOp->len = strlen(s2);                       // a. yes .. save other's len

        memset(pFaxOp->b, ' ', pFaxOp->len);                        // ..clear to blanks

        pFaxOp->b[pFaxOp->len] = 0;                                 // ..and make into a string

        while (1)
        {
            if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &c) == 0)
                break;

            memmove(pFaxOp->b, pFaxOp->b + 1, pFaxOp->len - 1);           // shift buffer up by one

            pFaxOp->b[pFaxOp->len - 1] = c;                         // put in new character

            if (strstr(pFaxOp->b, s1))                      // q. find response string #1?
            {
                return 1;
            }

            if (strstr(pFaxOp->b, s2))                      // q. find response string #2?
            {
                //+++start+++added by xxh for 软传真支持4路, 2004.2.9
                if (pFaxOp->FaxStat == S_FAX_RcvDCS || pFaxOp->FaxStat == S_FAX_AllSent)
                    pFaxOp->bFaxToPhone = 0;
                else if (pFaxOp->FaxStat == S_FAX_NextPage && pFaxOp->waittimes < 5)
                    pFaxOp->bFaxToPhone = 0;

                //else if(pFaxOp->FaxStat == S_FAX_PhaseC && pFaxOp->ucMCF_Mps == 1)
                // pFaxOp->bFaxToPhone = 0;
                else if (pFaxOp->issend && pFaxOp->FaxStat == S_FAX_PhaseC)
                    pFaxOp->bFaxToPhone = 0;

                //+++Start+++ added by xxh for Dsp Silence Failure, 2006.6.29
                else if (pFaxOp->FaxStat == S_FAX_PhaseB)
                    pFaxOp->bFaxToPhone = 0;

                //+++end+++  added by xxh for Dsp Silenct Failure, 2006.6.29
                //+++start+++ added by xxh for sandi fax, 2005.9.25
                else if (pFaxOp->FaxStat == S_FAX_Init && pFaxOp->SubStat == 1)
                    pFaxOp->bFaxToPhone = 0;

                //+++end+++  added by xxh for sandi fax, 2005.9.25
                //+++start+++ added by xxh for hangzhou fast fish, 2006.7.18

                else if (pFaxOp->FaxStat == S_FAX_SendDCS && pFaxOp->SubStat == 1)
                    pFaxOp->bFaxToPhone = 0;
                else if (pFaxOp->FaxStat == S_FAX_Train && pFaxOp->issend && pFaxOp->SubStat == 1)
                    pFaxOp->bFaxToPhone = 0;

                else
				{
                    pFaxOp->bFaxToPhone = 1;
					pFaxOp->nFaxEndReason = Fax_End_No_Carrier;
				}

                //+++end+++  added by xxh for hangzhou fast fish, 2006.7.18
                //+++end+++added by xxh for 软传真支持4路, 2004.2.9
                sprintf(pFaxOp->MsgBuf, "[%d-%d] ReceiveAgain Code%d",
                        pFaxOp->FaxStat, pFaxOp->SubStat, pFaxOp->bFaxToPhone);
				//DbgPrint("ch %d Stat %d sub %d ReadError %s",
				//		pCh->nBCh,pFaxOp->FaxStat,pFaxOp->SubStat,pFaxOp->MsgBuf);
                return  S_FAX_Reset;                             // a. yes .. quit and return                         // a. yes .. quit and return
            }
        }

        pFaxOp->SubSubStat++;

        return S_FAX_ROUND;

    case 1:
        //if(ClockCount-pFaxOp->start_time > pFaxOp->wait_time)

        if (Fax_TimeOut(pFaxOp, ClockCount)) //support ECM
        {
            //+++start+++added by xxh for 软传真支持4路, 2004.2.9
            if (pFaxOp->FaxStat == S_FAX_RcvDCS || pFaxOp->FaxStat == S_FAX_AllSent)
                pFaxOp->bFaxToPhone = 0;
            else if (pFaxOp->FaxStat == S_FAX_NextPage && pFaxOp->waittimes < 5)
                pFaxOp->bFaxToPhone = 0;

            //else if(pFaxOp->FaxStat == S_FAX_PhaseC && pFaxOp->ucMCF_Mps == 1)
            //  pFaxOp->bFaxToPhone = 0;
            else if (pFaxOp->issend && pFaxOp->FaxStat == S_FAX_PhaseC)
                pFaxOp->bFaxToPhone = 0;

            //+++Start+++ added by xxh for Dsp Silence Failure, 2006.6.29
            else if (pFaxOp->FaxStat == S_FAX_PhaseB)
                pFaxOp->bFaxToPhone = 0;

            //+++end+++  added by xxh for Dsp Silenct Failure, 2006.6.29
            //+++start+++ added by xxh for sandi fax, 2005.9.25
            else if (pFaxOp->FaxStat == S_FAX_Init && pFaxOp->SubStat == 1)
                pFaxOp->bFaxToPhone = 0;

            //+++end+++  added by xxh for sandi fax, 2005.9.25
            //+++start+++ added by xxh for hangzhou fast fish, 2006.7.18
            else if (pFaxOp->FaxStat == S_FAX_SendDCS && pFaxOp->SubStat == 1)
                pFaxOp->bFaxToPhone = 0;
            else if (pFaxOp->FaxStat == S_FAX_Train && pFaxOp->issend && pFaxOp->SubStat == 1)
                pFaxOp->bFaxToPhone = 0;

            //+++end+++  added by xxh for hangzhou fast fish, 2006.7.18
            else
			{
                pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_No_Carrier;
			}

            //+++end+++added by xxh for 软传真支持4路, 2004.2.9
            sprintf(pFaxOp->MsgBuf, "[%d-%d] receive again Code%d",
                    pFaxOp->FaxStat, pFaxOp->SubStat, pFaxOp->bFaxToPhone);
			//DbgPrint("ch %d Stat %d sub %d ReadTimeOut %s",
			//			pCh->nBCh,pFaxOp->FaxStat,pFaxOp->SubStat,pFaxOp->MsgBuf);
            return S_FAX_Reset;
        }

        while (1)
        {
            if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &c) == 0)
                return S_FAX_ROUND;

            memmove(pFaxOp->b, pFaxOp->b + 1, pFaxOp->len - 1);           // shift buffer up by one

            pFaxOp->b[pFaxOp->len - 1] = c;                         // put in new character

            if (strstr(pFaxOp->b, s1))                      // q. find response string #1?
            {
                return 1;
            }

            if (strstr(pFaxOp->b, s2))                      // q. find response string #2?
            {
                //+++start+++added by xxh for 软传真支持4路, 2004.2.9
                if (pFaxOp->FaxStat == S_FAX_RcvDCS || pFaxOp->FaxStat == S_FAX_AllSent)
                    pFaxOp->bFaxToPhone = 0;
                else if (pFaxOp->FaxStat == S_FAX_NextPage && pFaxOp->waittimes < 5)
                    pFaxOp->bFaxToPhone = 0;

                //else if(pFaxOp->FaxStat == S_FAX_PhaseC && pFaxOp->ucMCF_Mps == 1)
                // pFaxOp->bFaxToPhone = 0;
                else if (pFaxOp->issend && pFaxOp->FaxStat == S_FAX_PhaseC)
                    pFaxOp->bFaxToPhone = 0;

                //+++Start+++ added by xxh for Dsp Silence Failure, 2006.6.29
                else if (pFaxOp->FaxStat == S_FAX_PhaseB)
                    pFaxOp->bFaxToPhone = 0;

                //+++end+++  added by xxh for Dsp Silenct Failure, 2006.6.29
                //+++start+++ added by xxh for sandi fax, 2005.9.25
                else if (pFaxOp->FaxStat == S_FAX_Init && pFaxOp->SubStat == 1)
                    pFaxOp->bFaxToPhone = 0;

                //+++end+++  added by xxh for sandi fax, 2005.9.25
                //+++start+++ added by xxh for hangzhou fast fish, 2006.7.18
                else if (pFaxOp->FaxStat == S_FAX_SendDCS && pFaxOp->SubStat == 1)
                    pFaxOp->bFaxToPhone = 0;
                else if (pFaxOp->FaxStat == S_FAX_Train && pFaxOp->issend && pFaxOp->SubStat == 1)
                    pFaxOp->bFaxToPhone = 0;

                //+++end+++  added by xxh for hangzhou fast fish, 2006.7.18
                else
				{
					pFaxOp->bFaxToPhone = 1;
					pFaxOp->nFaxEndReason = Fax_End_No_Carrier;
				}

                //+++end+++added by xxh for 软传真支持4路, 2004.2.9
                sprintf(pFaxOp->MsgBuf, "[%d-%d] recevie again Code%d",
                        pFaxOp->FaxStat, pFaxOp->SubStat, pFaxOp->bFaxToPhone);
				//DbgPrint("ch %d Stat %d sub %d ReadError %s",
				//		pCh->nBCh,pFaxOp->FaxStat,pFaxOp->SubStat,pFaxOp->MsgBuf);
                return  S_FAX_Reset;                             // a. yes .. quit and return
            }
        }
    }

    return S_FAX_ROUND;
}

//+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
int Fax_SendHDLCTimes(PFAX_OP pFaxOp, int nSubStat, int nReason)
{
    if (pFaxOp->nMCFTimes++ < 3)
    {
        pFaxOp->SubStat  = nSubStat;
        pFaxOp->bFaxToPhone = 0;
        return S_FAX_ROUND;
    }

    pFaxOp->bFaxToPhone = 1;

    pFaxOp->nFaxEndReason = nReason;
    return S_FAX_Reset;
}

//+++end+++  added by xxh for Fax Fail Reason, 2008.1.4


//+++start+++ added by xxh for support ECM
void Set_SubStat(PFAX_OP pFaxOp, int nSubStat)
{
    pFaxOp->SubStat = nSubStat;
    pFaxOp->SubSubStat = 0;
}

char Fax_WaitTimes(PFAX_OP pFaxOp, int nSubStat, int nReason, char chRet)
{
    if (pFaxOp->waittimes++ < 3)
    {
        pFaxOp->bFaxToPhone = 0;
        pFaxOp->SubStat  = nSubStat;
        return S_FAX_ROUND;
    }

    pFaxOp->bFaxToPhone = 1;

    pFaxOp->nFaxEndReason = nReason; //added by xxh for Fax Fail Reason, 2008.1.4
    return chRet;
}

char Fax_RcvWaitTimes(PCH_INFO pCh, int nSubStat, char chRet)
{
    if (pCh->FaxOp.waittimes++ < 3)
    {
        pCh->FaxOp.bFaxToPhone = 0;
		if(pCh->FaxOp.ucFaxType != 1)
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, (char *)FAX_RX_HDLC);
        pCh->FaxOp.SubStat  = nSubStat;
        return S_FAX_ROUND;
    }

    //+++start+++ added by xxh for Fax Fail Reason, 2007.1.4
    if (chRet == S_FAX_Reset)
    {
        pCh->FaxOp.bFaxToPhone = 1;
        pCh->FaxOp.nFaxEndReason = Fax_End_No_Frame;
    }

    //+++End+++  added by xxh for Fax Fail Reason, 2007.1.4
    return chRet;
}

char Fax_DisTimes(PFAX_OP pFaxOp, int nReason) //added by xxh for Fax Fail Reason, 2008.1.4
{
    if (pFaxOp->nRcvDisTimes++ > Cfg.nFaxRcvDisTime)
    {
        pFaxOp->nRcvDisTimes = 0;
        pFaxOp->bFaxToPhone  = 1;
        pFaxOp->nFaxEndReason = nReason; //Fax_End_No_Dis; //未收到dis数据
        return S_FAX_Reset;
    }

    pFaxOp->bFaxToPhone = 0; //added by xxh for Fax Fail Reason, 2008.1.4

    Set_SubStat(pFaxOp, Fax_Step_0);
    return S_FAX_ROUND;
}

char Fax_DcsTimes(PFAX_OP pFaxOp)
{
    if (++pFaxOp->nDcsTimes > 4)
    {
        pFaxOp->nDcsTimes  = 0;
        pFaxOp->bFaxToPhone  = 1;
        pFaxOp->nFaxEndReason = Fax_End_Send_Train;
        return S_FAX_Reset;
    }

    pFaxOp->bFaxToPhone = 0;

    pFaxOp->nextspeed = pFaxOp->speed;
    return S_FAX_SendDCS;
}

//+++end+++  added by xxh for support ECM
//+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
int Fax_RcvDcsTimes(PFAX_OP pFaxOp)
{
    if (pFaxOp->nDcsTimes++ < Cfg.nFaxRcvDCSTime) //默认为7，表示42s
    {
        pFaxOp->bFaxToPhone = 0;
        sprintf(pFaxOp->MsgBuf, "Not Get DCS,Resent DIS");
        pFaxOp->connected = 0;
		return S_FAX_PhaseB;
    }
    else
    {
        sprintf(pFaxOp->MsgBuf, "No DCS Received Yet!");
        pFaxOp->bFaxToPhone = 1;
        pFaxOp->nFaxEndReason = Fax_End_No_Dcs;
        return S_FAX_Reset;
    }
}

//+++end+++  added by xxh for Fax Fail Reason, 2008.1.4


void next_substat(PFAX_OP pFaxOp)
{
    pFaxOp->SubStat++;
    pFaxOp->SubSubStat = 0;
}

void start_wait(PFAX_OP pFaxOp, DWORD dwTimeStart, DWORD dwTicks)
{
    pFaxOp->dwStartTime = dwTimeStart;
    pFaxOp->dwWaitTime = dwTicks;
}

char Read_Hmsg(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    //DWORD ClockCount = *(pCh->pdwHwIntCnt)/5;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    //if( ClockCount - pFaxOp->start_time > pFaxOp->wait_time)

    if (Fax_TimeOut(pFaxOp, ClockCount))
    {
        sprintf(pFaxOp->MsgBuf, "Read Hmsg Out Time %d", pFaxOp->msg.hmsg.len);
        return -1;
    }

    while (1)
    {
        if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, pFaxOp->nxtchar) == 0)   // attempting to read bytes
        {
            return 0;
        }
        else
        {
			//+++start+++ added by netwolf for HDLC数据必须从0xff开始同步，2010.11.17
//			if(pFaxOp->msg.hmsg.len == 0 && (unsigned char)(*pFaxOp->nxtchar) != 0xFF) 
// 				continue ;
			//+++ end +++  added by netwolf for HDLC数据必须从0xff开始同步，2010.11.17
            pFaxOp->msg.hmsg.len++;                     // increment received count

            if (pFaxOp->msg.hmsg.len > 68)
                return -1;

            if (pFaxOp->chDleFlag)                    // q. previous char DLE?
            {                            // a. yes ..
                pFaxOp->chDleFlag = FALSE;             // .. reset the flag

                if (*pFaxOp->nxtchar == ETX)         // q. DLE ETX sequence?
                {
                    next_substat(pFaxOp);
                    return 1;
                }

                //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
                else if (*pFaxOp->nxtchar == DLE)
                {
                    pFaxOp->nxtchar--;	
					
					if(pFaxOp->ucFaxType != 1)
						pFaxOp->chDleFlag = TRUE;	//marsked by netwolf for 0x10 0x10的特殊处理，2010.11.08
					//原因：0x10 0x10表示一个值为0x10的HDLC数据，而非命令对
					//否则,容易出现BUG：e.g:pFaxOp->EcmTab.nBlockNO = 0x10;
					//						pFaxOp->EcmTab.nFrameNO = 0x03;
                }

                //+++end+++  added by xxh for 软传真支持4路, 2004.2.9
                //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
                //else if(*pFaxOp->nxtchar == DLE)
                // pFaxOp->chDleFlag = TRUE;
                //+++end+++  added by xxh for 软传真支持4路, 2004.2.9
            }
            else if (*pFaxOp->nxtchar == DLE)       // q. char a DLE?
                pFaxOp->chDleFlag = TRUE;              // a. yes .. show true

            pFaxOp->nxtchar++;                      // point at next character
        }
    }
}

void ReceiveFax(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    int stat;

    switch (pFaxOp->FaxStat)
    {
    case S_FAX_Wait:                break;
    case S_FAX_Init: //init Moden and faxch

        if ((stat = Init_Modem(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_PhaseB: //send CSI DIS
        if ((stat = Send_DIS(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_RcvDCS://rcv DCS TSI NSS
        if ((stat = Rcv_DCS(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_Train: //rcv train data and confirm
        if ((stat = RcvTrain(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_SendCFR:
        if ((stat = SendCfr(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_SendFTT:
        if ((stat = SendFtt(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_PhaseC: //enter data mode
        if ((stat = RcvPage(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_NextPage://Rcv MPS EOP DCN
        if ((stat = Rcv_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_AllSent://Rcv EOP
        if ((stat = Send_MCF(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

        //+++start+++ added by xxh for support ECM, 2007.1.28
    case S_FAX_SendPPR:
        if ((stat = Ecm_Send_PPR(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;

        //case S_FAX_EcmRercvPage:
        // if((stat = ECM_RercvPage(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;
    case S_FAX_CTC_CTR:
        if ((stat = ECM_Send_CTR(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;

    case S_FAX_EOR_ERR:
        if ((stat = ECM_Send_ERR(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;

        //case S_FAX_Stop:
        // if((stat = FaxReceive_Stop(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;
        //+++end+++  added by xxhfor support ECM, 2007.1.28
        //+++start+++ added by xxh for RTN
    case S_FAX_RTN:
        if ((stat = Send_RTN(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

        //+++end+++  added by xxh for RTN
    case S_FAX_Reset: //reset modem
        if ((stat = Reset_Modem(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;
    }
}

void SendFax(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    int stat;

    switch (pFaxOp->FaxStat)
    {
    case S_FAX_Wait:                break;
    case S_FAX_Init: //init modem  & get connect

        if ((stat = Init_Modem(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_PhaseB: //recieve NSF CSI DIS
        if ((stat = Rcv_DIS(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_SendDCS://send TSI DCS
        if ((stat = Send_DCS(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_Train: //send train data and confirm
        if ((stat = SendTrain(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

    case S_FAX_PhaseC: //enter data mode
        if ((stat = PhaseC(pCh)) !=  S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_PhaseD: //check fax end or next page
        if ((stat = PhaseD(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_NextPage://send MPS
        if ((stat = Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_NextPage_EOM://send EOM,add by pgy.
        if ((stat = Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_AllSent://send EOP
        if ((stat = Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

        //+++start+++ added by xxh for support ECM, 2006.11.29
    case S_FAX_SendPPS: //send PPS
        if ((stat = Ecm_Send_PPS(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

    case S_FAX_RepeatECMPage:
        if ((stat = Ecm_RepeatData(pCh)) !=  S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_CTC_CTR:
        if ((stat = Ecm_Send_CTC(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

    case S_FAX_EOR_ERR:
        if ((stat = Ecm_Send_EOR(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

        //case S_FAX_Stop:
        // if((stat = FaxSend_Stop(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;
        //+++end+++  added by xxh for support ECM, 2006.11.29
        //+++start+++ added by xxh for song yao qiu gai de
    case S_FAX_RNR_RR:
        if ((stat = Ecm_Send_RR(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

        //+++end+++  added by xxh for song yao qiu gai de
    case S_FAX_PhaseE://send DCN
        if ((stat = Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_Reset: //reset modem
        if ((stat = Reset_Modem(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;
    }
}

//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
BOOL QueryOpModem(PCH_INFO pCh, BOOL bShowErrMsg)
{
    if (HwQueryOpModem(pCh->nBId, pCh->nBCh)) return TRUE;

    if (bShowErrMsg)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported");
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        APIDEBUG_APPEND_ERRMSG
#endif
    }

    return FALSE;
}

BOOL QueryOpSerialIo(PCH_INFO pCh, BOOL bShowErrMsg)
{
    if (HwQueryOpSerialIo(pCh->nBId, pCh->nBCh)) return TRUE;

    if (bShowErrMsg)
    {
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
        wsprintf(szSsmErrMsg, "Operation not supported");
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        APIDEBUG_APPEND_ERRMSG
#endif
    }

    return FALSE;
}

//++++END++++ appended by cxg,02.20,2002 for API-DEBUG

//+++start+++ added by xxh for multi fax, 2004.10.13
int FaxMovePages(PFAX_OP pFaxOp, int nStartPage)
{
    int  i;
    BOOL bRet;
    DWORD dwTemp, dw;
    WORD wDirEntryNum;
    PIMAGTAG pImagTag = &pFaxOp->ImagTag;

    for (i = 1; i < nStartPage; i++) //移动文件指针，跳过nStartPage指定的前几页
    {
        if (pFaxOp->bFlag == FAX) //FAX
        {
            bRet = ReadFile(pFaxOp->fax_handle, &pFaxOp->pagelen, 4, &dw, NULL);

            if (!bRet || dw != 4)
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(pFaxOp->fax_handle, pFaxOp->pagelen, NULL, FILE_CURRENT);

            //_llseek(pFaxOp->fax_handle, pFaxOp->pagelen, FILE_CURRENT);
            dwTemp = _TELL(pFaxOp->fax_handle); //获得文件当前的指针
            bRet = ReadFile(pFaxOp->fax_handle, &pFaxOp->pagelen, 4, &dw, NULL);

            if (!bRet || dw != 4)
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(pFaxOp->fax_handle, dwTemp, NULL, FILE_BEGIN);

            pFaxOp->pagelen = 0;
        }

        if (pFaxOp->bFlag == TIFF) //TIFF
        {
            bRet = ReadFile(pFaxOp->fax_handle, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

            if (pImagTag->bEndian == BIG_ENDIAN) pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);

            if (pImagTag->dwIfdOff == 0)
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(pFaxOp->fax_handle, pImagTag->dwIfdOff, NULL, FILE_BEGIN);

            bRet = ReadFile(pFaxOp->fax_handle, &wDirEntryNum, sizeof(WORD), &dw, NULL);

            if (pImagTag->bEndian == BIG_ENDIAN) wDirEntryNum = btol(wDirEntryNum);

            //获得下一个目录的指针
            pImagTag->dwnextReadAddr = pImagTag->dwIfdOff + 2 + (wDirEntryNum * 12);

            SetFilePointer(pFaxOp->fax_handle, pImagTag->dwnextReadAddr, NULL, FILE_BEGIN);

            //_llseek(pFaxOp->fax_handle, pImagTag->dwnextReadAddr, FILE_BEGIN);
            dwTemp = _TELL(pFaxOp->fax_handle);

            bRet = ReadFile(pFaxOp->fax_handle, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

            //_lread(pFaxOp->fax_handle, &pImagTag->dwIfdOff, sizeof(DWORD));
            if (pImagTag->dwIfdOff == 0) //下一页不存在
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(pFaxOp->fax_handle, dwTemp, NULL, FILE_BEGIN);

            //_llseek(pFaxOp->fax_handle, dwTemp, FILE_BEGIN);
            pImagTag->dwnextReadAddr = 0;
            pImagTag->dwIfdOff   = 0;
        }

    }

    return 1;
}

//+++start+++ added by xxh for support ECM, 2007.3.5
int ValidateFaxCh(PCH_INFO pCh)
{
    if (pCh->nHwChType != SOFTFAX_CH)
    {
        wsprintf(szSsmErrMsg, "Error channel Type, Not SOFTFAX_CH!");
        wErrorCode = C_ERROR_UNSUPPORTED_OP;
#ifdef SHP_A3_TRACE
		APIDEBUG_PROLOG();
        if (Cfg.bApiDbg)
        {
            wsprintf(szDbgApi0, "return=ERROR: Ch=%d not SOFTFAX_CH!", pCh->nAppCh);
            strcat(szDbgApi, szDbgApi0);
			OutputDbgviewMsg(szDbgApi); //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        }

#endif
        return 0;
    }

    return 1;
}

//+++end+++  added by xxh for support ECM, 2007.3.5

int ValidataFaxPageRange(int nStartPage, int nEndPage)
{
    if ((nStartPage > nEndPage && nEndPage != -1) || nStartPage <= 0)
        return -1;

    return 1;
}

int FaxMoveHandlePages(HANDLE nHandle, int nStartPage, char bFlag, char bEndian)
{
    int i;
    BOOL bRet;
    DWORD dwTemp, dw;
    WORD wDirEntryNum;
    DWORD dwPageLen, dwIfdOff, dwNextReadAddr;

    for (i = 1; i < nStartPage; i++) //移动文件指针，跳过nStartPage指定的前几页
    {
        if (bFlag == FAX) //FAX
        {

            bRet = ReadFile(nHandle, &dwPageLen, 4, &dwTemp, NULL);

            if (dwTemp != 4)
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(nHandle, dwPageLen, NULL, FILE_BEGIN);

            dwTemp = _TELL(nHandle); //获得文件当前的指针
            bRet = ReadFile(nHandle, &dwPageLen, 4, &dw, NULL);
            //nRet = _lread(nHandle, &dwPageLen, 4);

            if (dw != 4 || bRet == FALSE)
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(nHandle, dwTemp, NULL, FILE_BEGIN);

            //_llseek(nHandle, dwTemp, FILE_BEGIN);
            dwPageLen = 0;
        }

        if (bFlag == TIFF) //TIFF
        {
            bRet = ReadFile(nHandle, &dwIfdOff, sizeof(DWORD), &dw, NULL);
            //_lread(nHandle, &dwIfdOff, sizeof(DWORD));

            if (bEndian == BIG_ENDIAN) dwIfdOff = btol(dwIfdOff);

            if (dwIfdOff == 0)
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(nHandle, dwIfdOff, NULL, FILE_BEGIN);

            //_llseek(nHandle, dwIfdOff, FILE_BEGIN);
            bRet = ReadFile(nHandle, &wDirEntryNum, sizeof(WORD), &dw, NULL);
            //_lread(nHandle, &wDirEntryNum, sizeof(WORD));

            if (bEndian == BIG_ENDIAN) wDirEntryNum = btol(wDirEntryNum);

            //获得下一个目录的指针
            dwNextReadAddr = dwIfdOff + 2 + (wDirEntryNum * 12);

            SetFilePointer(nHandle, dwNextReadAddr, NULL, FILE_BEGIN);

            //_llseek(nHandle, dwNextReadAddr, FILE_BEGIN);
            dwTemp = _TELL(nHandle);

            bRet = ReadFile(nHandle, &dwIfdOff, sizeof(WORD), &dw, NULL);

            //_lread(nHandle, &dwIfdOff, sizeof(DWORD));
            if (dwIfdOff == 0) //下一页不存在
            {
                sprintf(szSsmErrMsg, "start page too great!");
                return -1;
            }

            SetFilePointer(nHandle, dwTemp, NULL, FILE_BEGIN);

            //_llseek(nHandle, dwTemp, FILE_BEGIN);
            dwNextReadAddr = 0;
            dwIfdOff  = 0;
        }
    }

    return 1;
}

int FaxGetFileType(char * szFileName)
{
    char szOneFile[300];
    char *psz3, *psz4;
    int  nFileLen;
    int  nFlag;

    strcpy(szOneFile, szFileName);
    _strupr(szOneFile);
    nFileLen = strlen(szOneFile);
    psz3 = nFileLen > 4 ? &szOneFile[nFileLen-4] : szOneFile;
    psz4 = nFileLen > 5 ? &szOneFile[nFileLen-5] : szOneFile;

    if (strcmp(psz3, ".TIF") == 0 || strcmp(psz4, ".TIFF") == 0)
    {
        nFlag = TIFF;
    }
    else if (strcmp(psz3, ".FAX") == 0 || strcmp(psz4, ".FAX") == 0)
        nFlag = FAX;
    else
    {
        sprintf(szSsmErrMsg, "No support %s file type", szFileName);
        wErrorCode = C_ERROR_FAX_NOFILE;
        return -1;
    }

    return nFlag;
}

//+++end+++ added by xxh for multi fax, 2004.10.13

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ FAX OPERATION API @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

// soft-fax 2002.07.03
int WINAPI SsmFaxGetChState(int ch , unsigned short *buf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetChState(%d,0x%08lx): ", ch, (unsigned long)buf);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    *buf = pCh->FaxOp.wChFaxState;

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
		DVApiShowOK(ch);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}


int WINAPI SsmFaxGetChStateMsg(int ch , LPSTR buf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetChStateMsg(%d,0x%08lx): ", ch, (unsigned long)buf);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

	if (buf == NULL)     
    {
        sprintf(szSsmErrMsg, "#%d buf is NULL!", ch);
		APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    strcpy(buf, pFaxOp->MsgBuf);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg)
    {
        int nResult = strlen(buf);

		// if(pCh->nSsmFaxGetChStateMsg != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        {
            pCh->nSsmFaxGetChStateMsg = nResult;
            wsprintf(szDbgApi0, " return=OK: ChStateMsg=%s", buf);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			OutputDbgviewMsg(ch,szDbgApi);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        }
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

/*
int WINAPI SsmFaxGetChStateCode(int ch ,int *code)
{
 if(!SsmApiIsOpen()) return -1;
 if(!ValidateAppCh(ch)) return -1;
 PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
 PFAX_OP pFaxOp = &pCh->FaxOp;

 *code = pFaxOp->FaxStat;
 return 0;
}
*/ //masked by xxb 07.17.2001

int WINAPI SsmFaxGetPages(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetPages(%d): ", ch);

#endif
    if (!SsmApiIsOpen())   return -1;

    if (!ValidateAppCh(ch))  return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh))  return -1; //added by xxh for support ECM

    int nResult = pCh->FaxOp.page_count;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmFaxGetPages != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmFaxGetPages = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;
}

int WINAPI SsmFaxStartReceive(int ch, LPCSTR filename)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
		*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        if (filename == NULL || strcmp(filename, "") == 0)
            wsprintf(szDbgApi, "<API> SsmFaxStartReceive(%d,NULL): ", ch);
        else
            wsprintf(szDbgApi, "<API> SsmFaxStartReceive(%d,%s): ", ch, filename);
    }

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(filename) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of filename must less than %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    char  FileName[MAX_PATH], *lpFileExt3, *lpFileExt4; //2002.11.06 mjb support_tiff
	DWORD dw1;//addyed for tlg DS-2162 2011 08.30
    //OFSTRUCT lpof1;
    //char  fax_head[128];
    int   nFileStrLen;

    if (!SsmApiIsOpen())  return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;


    //+++start+++ added by xxh for fax para error, 2005.8.23
    if (filename == NULL || strcmp(filename, "") == 0)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
    else if (strlen(filename) < 4)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++end+++  added by xxh for fax para error, 2005.8.23

    strcpy(FileName, filename);

    strcpy(pFaxOp->szFileName, filename); //added by xxh for delete file, 2004.4.3

    _strupr(FileName);

    nFileStrLen = strlen(FileName);

    lpFileExt3 = nFileStrLen > 4 ? &FileName[nFileStrLen-4] : FileName;

    lpFileExt4 = nFileStrLen > 5 ? &FileName[nFileStrLen-5] : FileName;

    if (strcmp(lpFileExt3, ".TIF") == 0 || strcmp(lpFileExt4, ".TIFF") == 0) //added by xxh for 扩展名辨别, 2003.4.18
        pFaxOp->bFlag = TIFF;
    else if (strcmp(lpFileExt3, ".FAX") == 0)//added by xxh for 扩展名辨别, 2003.4.18
        pFaxOp->bFlag = FAX;
    else
    {
        sprintf(szSsmErrMsg, "No support %s file type", filename);
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    if (pFaxOp->FaxStat != S_FAX_Wait)
    {
        sprintf(szSsmErrMsg, "Fax Ch Is Busy");
        wErrorCode = C_ERROR_OP_UNOPENED;
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }


    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;


	//+++start+++ added by netwolf for v.34,2010.05.20
	if(pFaxOp->bOpFaxV34 == 1)
	{
		//if(Cfg.nFaxType == 1) //masked by xxj for MN-556 通道速度分开设置 2012.09.18 
		if (pFaxOp->nFaxTypePerCh == 1) //added by xxj for MN-556 通道速度分开设置 2012.09.18 
		{
			HwSetChType(pCh->nBId,pCh->nBCh,1);
			pFaxOp->ucFaxType = 1;
		}
		else
		{
			HwSetChType(pCh->nBId,pCh->nBCh,2);
			pFaxOp->ucFaxType = 2;
		}
		pCh->nHwChOldType = pCh->nHwChType;
		pCh->nHwChType = SOFTFAX_CH;
		pCh->bEnOpFax = TRUE;
	}
	//+++ end +++ added by netwolf for v.34,2010.05.20

 
    pFaxOp->issend  = 0;

    pFaxOp->page_end = 0;
/***********added by tlg for FAX no EventFilter**********/
	if (pFaxOp->FaxStat != S_FAX_Init && NO_EVENT != nEventWorkMode)
	{	
		dw1 = (DWORD)pFaxOp->FaxStat;
		dw1 <<= 16;
		dw1 |= (DWORD)S_FAX_Init;
		EventFilter(E_CHG_ChState, pCh->nAppCh, dw1);
	}
/*******End by tlg for FAX no EventFilter,2011,08,30******/

    pFaxOp->FaxStat  = S_FAX_Init;  //相当于启动传真任务

    pFaxOp->callid[0] = ' ';

    pFaxOp->callid[1] = 0;
	pFaxOp->wB4Flag   = 0;
    pFaxOp->fax_error = 1;

    pFaxOp->ucFaxEnd = 0; //added by xxh for 软传真支持4路, 2004.2.9 //ssmfaxchkend输出3，表示传真数据已经收发完成

    pFaxOp->UserStop = 0; //added by xxh for 文件句柄, 2003.7.17
	pFaxOp->ucStopLink = 0;
    pFaxOp->bFaxToPhone = 0; //added by xxh for phone_fax, 2003.7.23

    pFaxOp->go   = 1; //added by xxh for 软传真支持4路, 2004.2.23

    pFaxOp->page_count = 0; //added by xxh for Fax Page 清零, 2004.3.8

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//+++start+++ added by xxh for xp fax, 2004.6.2
//说明：支持多文件发送，szFilePath表示文件夹路径,szFileName表示要发送的文件名
int WINAPI SsmFaxSendMultiFile(int ch, LPCSTR szFilePath, LPCSTR szFileName) //
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
		*DbgApiCh=ch;
        if (szFileName == NULL || strcmp(szFileName, "") == 0)
            wsprintf(szDbgApi, "<API> SsmFaxSendMultiFile(%d,  NULL)", ch);
        else if (szFilePath == NULL || strcmp(szFilePath, "") == 0)
            wsprintf(szDbgApi, "<API> SsmFaxSendMultiFile(%d, NULL, %s)", ch, szFileName);
        else
            wsprintf(szDbgApi, "<API> SsmFaxSendMultiFile(%d, %s, %s)", ch, szFilePath, szFileName);
    }

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(szFilePath) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of szFilePath must less than %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    int   nRet, nFileStrLen, nFileCnt;

    WORD  wAux;

    IMAGTAG  ImagTag, *pImagTag;

    char  FileName[MAX_PATH], szOneFile[300], *p;
	//LPCSTR pNext;
	LPSTR pNext;

//    char  *lpFileExt3, *lpFileExt4;

    char  fax_head[128];

    UCHAR  ucFlag, bFirstFile;

    HANDLE  nHandle;

    BOOL  bRet;

    DWORD  dw;
	DWORD dw1;//addyed for tlg DS-2162 2011 08.30

    if (!SsmApiIsOpen())  return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
   
	if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

	//+++start+++ added by netwolf for v.34,2010.05.20
	if(HwQueryOp(pCh->nBId,pCh->nBCh,HW_QUERY_OpFaxV34) == 1 && pCh->BusOp.nBindCh == -1)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "not linked with voc channel first %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
	}

	//+++ end +++ added by netwolf for v.34,2010.05.20

    PFAX_OP pFaxOp = &pCh->FaxOp;

    pImagTag  = &pFaxOp->ImagTag;

    pNext   = (char*)szFileName;

    bFirstFile  = 1;

    nFileCnt  = 0;

    pFaxOp->addPnt = 0;

    pFaxOp->opPnt = 0;

    //+++start+++ added by xxh for fax para error, 2005.8.23
    if (szFileName == NULL || strcmp(szFileName, "") == 0)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++end+++  added by xxh for fax para error, 2005.8.23


    if (nFileStrLen = strlen(szFileName) <= 4)
    {
        sprintf(szSsmErrMsg, "No Fax File!");
        wErrorCode = C_ERROR_FAX_NOFILE;
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    while (1)
    {
        memset(szOneFile, 0, sizeof(szOneFile));
        p = (char *)strchr(pNext, ';');

        if (p)
        {
            strncpy(FileName, pNext, p - pNext);
            FileName[p - pNext] = 0;
        }
        else
        {
            strncpy(FileName, pNext, strlen(szFileName) - (pNext - szFileName));
            FileName[strlen(szFileName) - (pNext - szFileName)] = 0;
        }

		if ((pFaxOp->bFlag = FaxGetFileType(FileName)) == -1)
        {
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

        if (!bFirstFile)    //如果文件类型不一致，则跳过该文件，以左边第一文件为准
        {
            pImagTag = &ImagTag;

            if (pFaxOp->bFlag != ucFlag)
            {
                pFaxOp->bFlag = ucFlag;
                continue;
            }
        }
        else
        {
			ucFlag = pFaxOp->bFlag;
            pImagTag = &pFaxOp->ImagTag;
        }

        if (pFaxOp->FaxStat != S_FAX_Wait)
        {
            sprintf(szSsmErrMsg, "ch=%d is not idle!", ch);
            wErrorCode = C_ERROR_FILEOP_FAILURE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (szFilePath != NULL && strcmp(szFilePath, "") != 0)
        {
            strcpy(szOneFile, szFilePath);

            if (szOneFile[strlen(szOneFile) -1] == '\\'
                    || szOneFile[strlen(szOneFile) -1] == '/'
               )
            {
            }
            else
            {
                strcat(szOneFile, "/");
            }
        }

        strcat(szOneFile, FileName);

        //if((nHandle = _lopen(szOneFile, OF_READ|OF_SHARE_DENY_NONE)) == HFILE_ERROR )
        nHandle = CreateFile(szOneFile, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

        if (nHandle == INVALID_HANDLE_VALUE)
        {
            if (nFileCnt)
            {
                CloseHandle(pFaxOp->fax_handle);
                pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                while (pFaxOp->addPnt != pFaxOp->opPnt)
                {
                    if (pFaxOp->faxpool[pFaxOp->opPnt] != INVALID_HANDLE_VALUE)
                        CloseHandle(pFaxOp->faxpool[pFaxOp->opPnt]);

                    pFaxOp->faxpool[pFaxOp->opPnt] = INVALID_HANDLE_VALUE;

                    if (++pFaxOp->opPnt == SIZE) pFaxOp->opPnt = 0;
                }
            }

            sprintf(szSsmErrMsg, "Open File %s Error!", szOneFile);

            wErrorCode = C_ERROR_FILEOP_FAILURE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (pFaxOp->bFlag == FAX)
        {
            bRet = ReadFile(nHandle, fax_head, 128, &dw, NULL);
            //_lread(nHandle, fax_head, 128);

            if (strncmp("G3", fax_head, 2) != 0 || bRet == FALSE)
            {
                sprintf(szSsmErrMsg, "File %s Format Error!", szOneFile);
                wErrorCode = C_ERROR_FILEOP_FAILURE;
                CloseHandle(nHandle);
                APIDEBUG_APPEND_ERRMSG

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        CloseHandle(pFaxOp->faxpool[pFaxOp->opPnt]);

                        if (++pFaxOp->opPnt == SIZE) pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }
        }

        if (pFaxOp->bFlag == TIFF)
        {
            pImagTag->pdwStripOff  = NULL;
            pImagTag->pdwStripByteCnt = NULL;
            bRet = ReadFile(nHandle, &wAux, sizeof(WORD), &dw, NULL);

            if (wAux == 0X4949) pImagTag->bEndian = LITTLE_ENDIAN;
            else if (wAux == 0X4D4D) pImagTag->bEndian = BIG_ENDIAN;
            else
            {
                sprintf(szSsmErrMsg, "File(%s) Format Error!", szOneFile);
                CloseHandle(nHandle);

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        if (pFaxOp->faxpool[pFaxOp->opPnt] != INVALID_HANDLE_VALUE) CloseHandle(pFaxOp->faxpool[pFaxOp->opPnt]);

                        pFaxOp->faxpool[pFaxOp->opPnt]  = INVALID_HANDLE_VALUE;

                        if (++pFaxOp->opPnt == SIZE)   pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return  -1;
            }

            bRet = ReadFile(nHandle, &wAux, sizeof(WORD), &dw, NULL);

            if (pImagTag->bEndian == BIG_ENDIAN)  wAux = btol(wAux);

            if (wAux != 0x2a || bRet == FALSE)
            {
                sprintf(szSsmErrMsg, "File %s Format Error!", szOneFile);
                CloseHandle(nHandle);

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        if (pFaxOp->faxpool[pFaxOp->opPnt] != INVALID_HANDLE_VALUE) CloseHandle(pFaxOp->faxpool[pFaxOp->opPnt]);

                        pFaxOp->faxpool[pFaxOp->opPnt]  = INVALID_HANDLE_VALUE;

                        if (++pFaxOp->opPnt == SIZE)   pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return  -1; //not support file format
            }

            nRet = checkTiff(nHandle, pImagTag);

            if (nRet)
            {
                if (nRet == 1)
                    sprintf(szSsmErrMsg, "File %s have bad Tag!", szOneFile);
                else if (nRet == 2)
                    sprintf(szSsmErrMsg, "%s Not g3 format Tiff File!", szOneFile);
                else if (nRet == 3)
                    sprintf(szSsmErrMsg, "Empty Tiff File %s!", szOneFile);
                else if (nRet == 4)
                    sprintf(szSsmErrMsg, "%s File Operation Fail!", szOneFile);

                CloseHandle(nHandle);

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        if (pFaxOp->faxpool[pFaxOp->opPnt] != INVALID_HANDLE_VALUE) CloseHandle(pFaxOp->faxpool[pFaxOp->opPnt]);

                        pFaxOp->faxpool[pFaxOp->opPnt]  = INVALID_HANDLE_VALUE;

                        if (++pFaxOp->opPnt == SIZE)   pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }

            //pFaxOp->is_fine = pImagTag->bIsFine;
        }

        if (bFirstFile)
        {
            pFaxOp->fax_handle = nHandle;
            bFirstFile = 0;
            pFaxOp->wB4Flag = pImagTag->wB4Flag;
			pFaxOp->is_fine = pImagTag->bIsFine; //added by xxh for multi fax, 2004.10.13
        }
        else
        {
            pFaxOp->faxpool[pFaxOp->addPnt] = nHandle;

            if (pFaxOp->bFlag == TIFF) pFaxOp->bEndian[pFaxOp->addPnt] = ImagTag.bEndian;

            pFaxOp->addPnt++;

            if (pFaxOp->addPnt == SIZE) pFaxOp->addPnt = 0;
        }

        nFileCnt++;

        if (!p) break;
        else pNext = p + 1;
    }

    //add by mjb 2001.11.15

    //soft-fax mjb 2002.08.21
    if (nFileCnt < 1)
    {
        sprintf(szSsmErrMsg, "No Fax File!");
		APIDEBUG_APPEND_ERRMSG;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

	if(pCh->FaxOp.bOpFaxV34 == 1)
	{
		//if(Cfg.nFaxType == 1) //masked by xxj for MN-556 通道速度分开设置 2012.09.18 
		if (pCh->FaxOp.nFaxTypePerCh == 1) //added by xxj for MN-556 通道速度分开设置 2012.09.18 
		{
			HwSetChType(pCh->nBId,pCh->nBCh,1);
			pCh->FaxOp.ucFaxType = 1;
		}
		else
		{
			HwSetChType(pCh->nBId,pCh->nBCh,2);
			pCh->FaxOp.ucFaxType = 2;
		}
		pCh->nHwChOldType = pCh->nHwChType;
	}

	pFaxOp->nCountPage = -1;	//added by netwolf for 防止只发送部分页面，2011.01.26

    pFaxOp->ucMultiFax = 0; //added by xxh for multi fax, 2004.10.13

    pFaxOp->curFileNum = 1; //added by xxh for multi fax, 2004.10.13
    pFaxOp->nNoDataCnt = 0;
    pFaxOp->issend  = 1;
/***********added by tlg for FAX no EventFilter**********/
	if (pFaxOp->FaxStat != S_FAX_Init && NO_EVENT != nEventWorkMode)
	{	
		dw1 = (DWORD)pFaxOp->FaxStat;
		dw1 <<= 16;
		dw1 |= (DWORD)S_FAX_Init;
		EventFilter(E_CHG_ChState, pCh->nAppCh, dw1);
	}
/*******End by tlg for FAX no EventFilter,2011,08,30******/
    pFaxOp->FaxStat  = S_FAX_Init;
    pFaxOp->callid[0] = ' ';
    pFaxOp->callid[1] = 0;
    pFaxOp->fax_error = 1;
    pFaxOp->UserStop = 0; //added by xxh for 文件句柄, 2003.7.17
	pFaxOp->ucStopLink = 0;
    pFaxOp->bFaxToPhone = 0; //added by xxh for phone_fax, 2003.7.23
    pFaxOp->ucFaxEnd = 0; //added by xxh for 软传真支持4路, 2004.2.9 //ssmfaxchkend输出3，表示传真数据已经收发完成
    pFaxOp->go   = 1;    //added by xxh for 软传真支持4路, 2004.2.23 //传真是否进入处理流程
    pFaxOp->page_count = 0; //added by xxh for Fax Page 清零, 2004.3.8
    APIDEBUG_RETURN_OK   // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//+++end+++  added by xxh for xp fax, 2004.6.2

//+++start+++ added by xxh for multi fax, 2004.10.13
int WINAPI SsmFaxSendMultiFileEx(int ch, FAX_FILE_SCT * pV, int nNum)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSendMultiFileEx(%d, %x, %d)", ch, pV, nNum);

#endif
    if (!SsmApiIsOpen())  return -1;

    if (!ValidateAppCh(ch)) return -1;

    if (nNum <= 0 || pV == NULL)
    {
        sprintf(szSsmErrMsg, "Fax Error: File Point=%x File Num = %d!");
        return -1;
    }

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM
	
	//+++start+++ added by netwolf for v.34,2010.05.20
	if(HwQueryOp(pCh->nBId,pCh->nBCh,HW_QUERY_OpFaxV34) == 1 && pCh->BusOp.nBindCh == -1)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "not linked with voc channel first %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
	}

	//+++ end +++ added by netwolf for v.34,2010.05.20

    PFAX_OP pFaxOp = &pCh->FaxOp;

    FAX_FILE_SCT *pSCT = pV;

    IMAGTAG *pImagTag = &pFaxOp->ImagTag;

    IMAGTAG ImagTag;

    FAX_FILE_SCT FirSCT;

    FAX_MULTI_FILE fmFile;

    char szOneFile[256], szFaxHead[128];;

    int  nFileNum, nFileCnt, nRet;

    int  nFlag;

    HANDLE nHandle;

    WORD wAux;

    char bFirstFile;

    BOOL bRet;

    DWORD dw;
	DWORD dw1;//addyed for tlg DS-2162 2011 08.30

    if (pFaxOp->FaxStat != S_FAX_Wait)
    {
        sprintf(szSsmErrMsg, "ch=%d is not idle!", ch);
        wErrorCode = C_ERROR_FILEOP_FAILURE;
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    memcpy(&FirSCT, pSCT, sizeof(FAX_FILE_SCT));

    strcpy(szOneFile, FirSCT.szFileName);
    nFileNum = nNum;
    bFirstFile = 1;
    nFileCnt = 0;

    while (nFileNum)
    {
        if (ValidataFaxPageRange(pSCT->nStartPage, pSCT->nEndPage) == -1)
        {
            sprintf(szSsmErrMsg, "File(%s) Error Page:StartPage=%d, EndPage=%d", pSCT->szFileName, pSCT->nStartPage, pSCT->nEndPage);

            if (nNum - nFileNum > 0)
            {
                CloseHandle(pFaxOp->fax_handle);
                pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                while (pFaxOp->addPnt != pFaxOp->opPnt)
                {
                    CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                    if (++pFaxOp->opPnt == SIZE)  pFaxOp->opPnt = 0;
                }
            }
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

        if ((nFlag = FaxGetFileType(pSCT->szFileName)) == -1)
        {
            if (nNum - nFileNum > 0)
            {
                CloseHandle(pFaxOp->fax_handle);
                pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                while (pFaxOp->addPnt != pFaxOp->opPnt)
                {
                    CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                    if (++pFaxOp->opPnt == SIZE)   pFaxOp->opPnt = 0;
                }
            }
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

        if (bFirstFile)
        {
            pFaxOp->bFlag  = (char)nFlag;
            pImagTag   = &pFaxOp->ImagTag;
            pFaxOp->fax_handle = fmFile.FaxHandle;
        }
        else
        {
            if (pFaxOp->bFlag != (char)nFlag)
            {
                sprintf(szSsmErrMsg, "File(%s) different format", pSCT->szFileName);

                while (pFaxOp->addPnt != pFaxOp->opPnt)
                {
                    CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                    if (++pFaxOp->opPnt == SIZE)  pFaxOp->opPnt = 0;
                }
            }

            pImagTag = &ImagTag;
        }

        fmFile.FaxHandle =  CreateFile(pSCT->szFileName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

        if (fmFile.FaxHandle == INVALID_HANDLE_VALUE)
        {
            if (nNum - nFileNum > 0)
            {
                CloseHandle(pFaxOp->fax_handle);
                pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                while (pFaxOp->addPnt != pFaxOp->opPnt)
                {
                    CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                    if (++pFaxOp->opPnt == SIZE)  pFaxOp->opPnt = 0;
                }
            }

            sprintf(szSsmErrMsg, "Open File %s Error!", pSCT->szFileName);

            wErrorCode = C_ERROR_FILEOP_FAILURE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        nHandle = fmFile.FaxHandle;


        if (pFaxOp->bFlag == FAX)
        {
            bRet = ReadFile(fmFile.FaxHandle, szFaxHead, 128, &dw, NULL);

            if (strncmp("G3", szFaxHead, 2) != 0 || bRet == FALSE)
            {
                sprintf(szSsmErrMsg, "File Format Error!");
                wErrorCode = C_ERROR_FILEOP_FAILURE;
                CloseHandle(fmFile.FaxHandle);
                APIDEBUG_APPEND_ERRMSG

                if (nNum - nFileNum > 0)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                        if (++pFaxOp->opPnt == SIZE)  pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }
        }

        if (pFaxOp->bFlag == TIFF)
        {
            pImagTag->pdwStripOff  = NULL;
            pImagTag->pdwStripByteCnt = NULL;
            bRet = ReadFile(nHandle, &wAux, sizeof(WORD), &dw, NULL);//"MM" / "II"

            if (wAux == 0X4949)  pImagTag->bEndian = LITTLE_ENDIAN;
            else if (wAux == 0X4D4D) pImagTag->bEndian = BIG_ENDIAN;
            else
            {
                sprintf(szSsmErrMsg, "File(%s) Format Error!", szOneFile);
                CloseHandle(nHandle);
                nHandle = INVALID_HANDLE_VALUE;

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                        if (++pFaxOp->opPnt == SIZE)  pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return  -1;
            }

            bRet = ReadFile(nHandle, &wAux, sizeof(WORD), &dw, NULL);//0x2A

            if (pImagTag->bEndian == BIG_ENDIAN)  wAux = btol(wAux);

            if (wAux != 0x2a)
            {
                sprintf(szSsmErrMsg, "File Format Error!");
                CloseHandle(nHandle);

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                        if (++pFaxOp->opPnt == SIZE)  pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return  -1; //not support file format
            }

            nRet = checkTiff(nHandle, pImagTag);

            if (nRet)
            {
                if (nRet == 1)
                    sprintf(szSsmErrMsg, "Tiff File have bad Tag!");
                else if (nRet == 2)
                    sprintf(szSsmErrMsg, "Not g3 format Tiff File !");
                else if (nRet == 3)
                    sprintf(szSsmErrMsg, "Empty Tiff File !");
                else if (nRet == 4)
                    sprintf(szSsmErrMsg, "File Operation Fail!");

                CloseHandle(nHandle);

                if (nFileCnt)
                {
                    CloseHandle(pFaxOp->fax_handle);
                    pFaxOp->fax_handle = INVALID_HANDLE_VALUE;

                    while (pFaxOp->addPnt != pFaxOp->opPnt)
                    {
                        CloseHandle(pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle);

                        if (++pFaxOp->opPnt == SIZE)   pFaxOp->opPnt = 0;
                    }
                }
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }

            //pFaxOp->is_fine = pImagTag->bIsFine;
        }

        if (bFirstFile)
        {
            pFaxOp->fax_handle = nHandle;
			pFaxOp->wB4Flag = pImagTag->wB4Flag;
            pFaxOp->is_fine = pImagTag->bIsFine;
            pFaxOp->nCountPage = (pSCT->nEndPage == -1) ? -1 : (pSCT->nEndPage - pSCT->nStartPage);

            if (pFaxOp->nCountPage != -1) FaxMovePages(pFaxOp, pSCT->nStartPage);

            bFirstFile = 0;
        }
        else
        {
            pFaxOp->fmPool[pFaxOp->addPnt].FaxHandle = nHandle;
            pFaxOp->fmPool[pFaxOp->addPnt].nStartPage = pSCT->nStartPage;
            pFaxOp->fmPool[pFaxOp->addPnt].nEndPage  = pSCT->nEndPage;
            pFaxOp->fmPool[pFaxOp->addPnt].nCountPage = (pSCT->nEndPage == -1) ? -1 : (pSCT->nEndPage - pSCT->nStartPage);

            if (pFaxOp->fmPool[pFaxOp->addPnt].nCountPage != -1)
                FaxMoveHandlePages(nHandle, pSCT->nStartPage, pFaxOp->bFlag, pImagTag->bEndian);

            if (pFaxOp->bFlag == TIFF) //add by mjb 2002.11.13 support_tiff
                pFaxOp->bEndian[pFaxOp->addPnt] = pImagTag->bEndian;

            pFaxOp->addPnt++;

            if (pFaxOp->addPnt == SIZE) pFaxOp->addPnt = 0;
        }

        nFileNum--;

        nFileCnt++;
        pSCT++;
    }
	if(pCh->FaxOp.bOpFaxV34 == 1)
	{
		//if(Cfg.nFaxType == 1) //masked by xxj for MN-556 通道速度分开设置 2012.09.18 
		if (pCh->FaxOp.nFaxTypePerCh == 1) //added by xxj for MN-556 通道速度分开设置 2012.09.18 
		{
			HwSetChType(pCh->nBId,pCh->nBCh,1);
			pCh->FaxOp.ucFaxType = 1;
		}
		else
		{
			HwSetChType(pCh->nBId,pCh->nBCh,2);
			pCh->FaxOp.ucFaxType = 2;
		}
		pCh->nHwChOldType = pCh->nHwChType;
	}
    pFaxOp->ucMultiFax = 1; //added by xxh for multi fax, 2004.9.23

    pFaxOp->curFileNum = 1; //added by xxh for multi fax, 2004.9.23
    pFaxOp->nNoDataCnt = 0;
    pFaxOp->issend  = 1;
/***********added by tlg for FAX no EventFilter**********/
	if (pFaxOp->FaxStat != S_FAX_Init && NO_EVENT != nEventWorkMode)
	{	
		dw1 = (DWORD)pFaxOp->FaxStat;
		dw1 <<= 16;
		dw1 |= (DWORD)S_FAX_Init;
		EventFilter(E_CHG_ChState, pCh->nAppCh, dw1);
	}
/*******End by tlg for FAX no EventFilter,2011,08,30******/
    pFaxOp->FaxStat  = S_FAX_Init;
    pFaxOp->callid[0] = ' ';
    pFaxOp->callid[1] = 0;
    pFaxOp->fax_error = 1;
    pFaxOp->UserStop = 0; //added by xxh for 文件句柄, 2003.7.17
	pFaxOp->ucStopLink = 0;
    pFaxOp->bFaxToPhone = 0; //added by xxh for phone_fax, 2003.7.23
    pFaxOp->ucFaxEnd = 0; //added by xxh for 软传真支持4路, 2004.2.9 //ssmfaxchkend输出3，表示传真数据已经收发完成
    pFaxOp->go   = 1;    //added by xxh for 软传真支持4路, 2004.2.23 //传真是否进入处理流程
    pFaxOp->page_count = 0; //added by xxh for Fax Page 清零, 2004.3.8
    APIDEBUG_RETURN_OK   // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//+++end+++  added by xxh for multi fax, 2004.10.13


int WINAPI SsmFaxStartSend(int ch, LPCSTR filename)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
		*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        if (filename == NULL || strcmp(filename, "") == 0)
            wsprintf(szDbgApi, "<API> SsmFaxStartSend(%d, NULL)", ch);
        else
            wsprintf(szDbgApi, "<API> SsmFaxStartSend(%d, %s)", ch, filename);
    }

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(filename) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of filename must less than %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    //add by mjb 2002.11.11 support_tiff
    int  nRet;

    WORD wAux;

    PIMAGTAG pImagTag;

    char FileName[MAX_PATH], *lpFileExt3, *lpFileExt4;

    DWORD dw;
	 DWORD dw1;//addyed for tlg DS-2162 2011 08.16

    char fax_head[128];

    int nFileStrLen;

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

	//+++start+++ added by netwolf for v.34,2010.05.20
	if(HwQueryOp(pCh->nBId,pCh->nBCh,HW_QUERY_OpFaxV34) == 1 && pCh->BusOp.nBindCh == -1)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "not linked with voc channel first %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
	}

	//+++ end +++ added by netwolf for v.34,2010.05.20
	
    PFAX_OP pFaxOp = &pCh->FaxOp;

    pImagTag = &pFaxOp->ImagTag; //add by mjb 2002.11.13 support_tiff

    //+++start+++ added by xxh for fax para error, 2005.8.23
    if (filename == NULL || strcmp(filename, "") == 0)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
    else if (strlen(filename) < 4)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++end+++  added by xxh for fax para error, 2005.8.23
    strcpy(FileName, filename);

    _strupr(FileName);

    nFileStrLen = strlen(FileName);

    lpFileExt3 = nFileStrLen > 4 ? &FileName[nFileStrLen-4] : FileName;

    lpFileExt4 = nFileStrLen > 5 ? &FileName[nFileStrLen-5] : FileName;

    if (strcmp(lpFileExt3, ".TIF") == 0 || strcmp(lpFileExt4, ".TIFF") == 0) //added by xxh for 扩展名辨别, 2003.4.18
        pFaxOp->bFlag = TIFF;
    else if (strcmp(lpFileExt3, ".FAX") == 0) //added by xxh for 扩展名辨别, 2003.4.18
        pFaxOp->bFlag = FAX;
    else
    {
        sprintf(szSsmErrMsg, "No support %s file type", filename);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    if (pFaxOp->FaxStat != S_FAX_Wait)
    {
        sprintf(szSsmErrMsg, "ch=%d is not idle!", ch);
        wErrorCode = C_ERROR_FILEOP_FAILURE;
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    pFaxOp->fax_handle = CreateFile(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

    if (pFaxOp->fax_handle == INVALID_HANDLE_VALUE)
    {
        sprintf(szSsmErrMsg, "Open File %s Error!", filename);
        wErrorCode = C_ERROR_FILEOP_FAILURE;
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (pFaxOp->bFlag == FAX) //add by mjb 2002.11.13 support_tiff
    {
        if (!ReadFile(pFaxOp->fax_handle, fax_head, 128, &dw, NULL))
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            wErrorCode = C_ERROR_FILEOP_FAILURE;
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (strncmp("G3", fax_head, 2) != 0)
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            wErrorCode = C_ERROR_FILEOP_FAILURE;
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
            return -1;
        }
    }

    if (pFaxOp->bFlag == TIFF) //add by mjb 2002.11.11 support_tiff
    {
        pImagTag->pdwStripOff  = NULL;
        pImagTag->pdwStripByteCnt = NULL;

        if (!ReadFile(pFaxOp->fax_handle, &wAux, sizeof(WORD), &dw, NULL))
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            wErrorCode = C_ERROR_FILEOP_FAILURE;
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (wAux == 0X4949)  pImagTag->bEndian = LITTLE_ENDIAN;
        else if (wAux == 0X4D4D) pImagTag->bEndian = BIG_ENDIAN;
        else
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return  -1; //not support file format
        }

        ReadFile(pFaxOp->fax_handle, &wAux, sizeof(WORD), &dw, NULL);

        if (pImagTag->bEndian == BIG_ENDIAN)  wAux = btol(wAux);

        if (wAux != 0x2a)
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return  -1; //not support file format
        }

        nRet = checkTiff(pFaxOp->fax_handle, pImagTag);

        if (nRet)
        {
            if (nRet == 1)
                sprintf(szSsmErrMsg, "Tiff File have bad Tag!");
            else if (nRet == 2)
                sprintf(szSsmErrMsg, "Not g3 format Tiff File !");
            else if (nRet == 3)
                sprintf(szSsmErrMsg, "Empty Tiff File !");
            else if (nRet == 4)
                sprintf(szSsmErrMsg, "File Operation Fail!");

            CloseHandle(pFaxOp->fax_handle);

            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }
		pFaxOp->wB4Flag = pImagTag->wB4Flag;
        pFaxOp->is_fine = pImagTag->bIsFine;
    }

	if(pCh->FaxOp.bOpFaxV34 == 1)
	{
		//if(Cfg.nFaxType == 1) //masked by xxj for MN-556 通道速度分开设置 2012.09.18 
		if (pCh->FaxOp.nFaxTypePerCh == 1) //added by xxj for MN-556 通道速度分开设置 2012.09.18 
		{
			HwSetChType(pCh->nBId,pCh->nBCh,1);
			pCh->FaxOp.ucFaxType = 1;
		}
		else
		{
			HwSetChType(pCh->nBId,pCh->nBCh,2);
			pCh->FaxOp.ucFaxType = 2;
		}
		pCh->nHwChOldType = pCh->nHwChType;
	}


	pFaxOp->nCountPage = -1;	//added by netwolf for 防止只发送部分页面，2011.01.26

//	DbgPrint("ssm%d StartSendFax", ch);
    pFaxOp->addPnt  = 0;

    pFaxOp->opPnt  = 0;
    pFaxOp->curFileNum = 1;
    pFaxOp->nNoDataCnt = 0;
    pFaxOp->ucMultiFax = 0; //added by xxh for multi fax, 2004.10.13
    pFaxOp->issend  = 1;
	/***********added by tlg for FAX no EventFilter**********/
	if (pFaxOp->FaxStat != S_FAX_Init && NO_EVENT != nEventWorkMode)
	{	
		dw1 = (DWORD)pFaxOp->FaxStat;
		dw1 <<= 16;
		dw1 |= (DWORD)S_FAX_Init;
		EventFilter(E_CHG_ChState, pCh->nAppCh, dw1);
	}
	/*******End by tlg for FAX no EventFilter,2011,08,11******/
    pFaxOp->FaxStat  = S_FAX_Init;
    pFaxOp->callid[0] = ' ';
    pFaxOp->callid[1] = 0;
    pFaxOp->fax_error = 1;
    pFaxOp->UserStop = 0; //added by xxh for 文件句柄, 2003.7.17
	pFaxOp->ucStopLink = 0;
    pFaxOp->bFaxToPhone = 0; //added by xxh for phone_fax, 2003.7.23
    pFaxOp->ucFaxEnd = 0; //added by xxh for 软传真支持4路, 2004.2.9 //ssmfaxchkend输出3，表示传真数据已经收发完成
    pFaxOp->go   = 1;    //added by xxh for 软传真支持4路, 2004.2.23 //传真是否进入处理流程
    pFaxOp->page_count = 0; //added by xxh for Fax Page 清零, 2004.3.8
    APIDEBUG_RETURN_OK   // appended by cxg,02.20,2002 for API-DEBUG
	return 0;
}


//add by mjb 2001.11.14
int WINAPI SsmFaxAppendSend(int ch, LPCSTR filename)
{
    //add by mjb 2002.11.11 support_tiff
    WORD wAux;
    IMAGTAG ImagTag;
    char FileName[MAX_PATH], *lpFileExt3, *lpFileExt4;
    int nFileStrLen;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
		*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        if (filename == NULL || strcmp(filename, "") == 0)
            wsprintf(szDbgApi, "<API> SsmFaxAppendSend(%d, NULL): ", ch);
        else
            wsprintf(szDbgApi, "<API> SsmFaxAppendSend(%d,%s): ", ch, filename);
    }

#endif

    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (strlen(filename) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of filename must less than %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    // appended by cxg,02.20,2002 for API-DEBUG
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM, 2007.3.5

    if ((pCh->nHwChType != FAX_CH) && (pCh->nHwChType != SOFTFAX_CH))
    {
        sprintf(szSsmErrMsg, "ch %d is not FAX_CH or SOFTFAX_CH", ch);
        wErrorCode = C_ERROR_INVALID_APPCH;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (filename == NULL || strcmp(filename, "") == 0)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
    else if (strlen(filename) < 4)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    strcpy(FileName, filename);

    _strupr(FileName);
    nFileStrLen = strlen(FileName);
    lpFileExt3 = nFileStrLen > 4 ? &FileName[nFileStrLen-4] : FileName;
    lpFileExt4 = nFileStrLen > 5 ? &FileName[nFileStrLen-5] : FileName;

    if (strcmp(lpFileExt3, ".TIF") == 0 || strcmp(lpFileExt4, ".TIFF") == 0)//added by xxh for 扩展名辨别, 2003.4.18
        if (pFaxOp->bFlag != TIFF)
        {
            sprintf(szSsmErrMsg, "%s file format is not matching!", filename);
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

    if (strcmp(lpFileExt3, ".FAX") == 0)//added by xxh for 扩展名辨别, 2003.4.18
        if (pFaxOp->bFlag != FAX)
        {
            sprintf(szSsmErrMsg, "%s file format is not matching!", filename);
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }

    EnterCriticalSection(&pFaxOp->Sec);

    if (pFaxOp->issend
            && pFaxOp->FaxStat != S_FAX_Wait
            && pFaxOp->PageSendStat != 5)
    {
        HANDLE handle;
        char fax_head[128];
        BOOL bRet;
        DWORD dw;

        handle = CreateFile(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);

        if (handle == INVALID_HANDLE_VALUE)
        {
            sprintf(szSsmErrMsg, "Open File %s Error!", filename);
            wErrorCode = 1;
            LeaveCriticalSection(&pFaxOp->Sec);
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        if (pFaxOp->bFlag == FAX)  //add by mjb 2002.11.11 support_tiff
        {
            bRet = ReadFile(handle, fax_head, 128, &dw, NULL);

            if (strncmp("G3", fax_head, 2) != 0 || bRet == FALSE)
            {
                sprintf(szSsmErrMsg, "File Format Error!");
                wErrorCode = 2;
                CloseHandle(handle);
                LeaveCriticalSection(&pFaxOp->Sec);
                APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
                return -1;
            }
        }

        if (pFaxOp->bFlag == TIFF)  //add by mjb 2002.11.11 support_tiff
        {
            bRet = ReadFile(handle, &wAux, sizeof(WORD), &dw, NULL);
            //get endian method

            if (wAux == 0X4949) ImagTag.bEndian = LITTLE_ENDIAN;
            else if (wAux == 0X4D4D) ImagTag.bEndian = BIG_ENDIAN;
            else
            {
                sprintf(szSsmErrMsg, "File Format Error!");
                CloseHandle(handle);
                LeaveCriticalSection(&pFaxOp->Sec);//added by xxh for 解锁, 2003.8/11
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return  -1; //not support file format
            }

            bRet = ReadFile(handle, &wAux, sizeof(WORD), &dw, NULL);//0x2A

            if (ImagTag.bEndian == BIG_ENDIAN)  wAux = btol(wAux);

            if (wAux != 0x2a)
            {
                sprintf(szSsmErrMsg, "File Format Error!");
                CloseHandle(handle);
                LeaveCriticalSection(&pFaxOp->Sec);//added by xxh for 解锁, 2003.8/11
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return  -1; //not support file format
            }

            //+++start+++added by xxh for add_tif, 2003.7.23
            int nRet = checkTiff(handle, &ImagTag);

            if (nRet)
            {
                if (nRet == 1)
                    sprintf(szSsmErrMsg, "Tiff File have bad Tag!");
                else if (nRet == 2)
                    sprintf(szSsmErrMsg, "Not g3 format Tiff File !");
                else if (nRet == 3)
                    sprintf(szSsmErrMsg, "Empty Tiff File !");
                else if (nRet == 4)
                    sprintf(szSsmErrMsg, "File Operation Fail!");

                CloseHandle(handle);

                LeaveCriticalSection(&pFaxOp->Sec);//added by xxh for 解锁, 2003.8/11
				APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
                return -1;
            }

            //+++end+++added by xxh for add_tif, 2003.7.23
        }

        int pnt = pFaxOp->addPnt;

        pFaxOp->faxpool[pnt] = handle;

        if (pFaxOp->bFlag == TIFF) pFaxOp->bEndian[pnt] = ImagTag.bEndian;

        pnt++;

        if (pnt == SIZE) pnt = 0;

        pFaxOp->addPnt = pnt;
    }
    else
    {
        sprintf(szSsmErrMsg, "Function not open");
        wErrorCode = C_ERROR_OP_UNOPENED;

        LeaveCriticalSection(&pFaxOp->Sec);
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    LeaveCriticalSection(&pFaxOp->Sec);
    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//add by mjb 2001.11.14
int WINAPI SsmFaxSetHangup(int ch, BOOL flag)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetHangup(%d,%d): ", ch, (int)flag);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    pFaxOp->bhangup = flag;

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

int WINAPI SsmFaxStop(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxStop(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    PFAX_OP pFaxOp = &pCh->FaxOp;

    pFaxOp->UserStop = 1;

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//+++start+++ added by xxh for SsmFaxGetSpeed, 2005.5.16
int WINAPI SsmFaxGetSpeed(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetSpeed(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    PFAX_OP pFaxOp = &pCh->FaxOp;
	
	//+++start+++ changed by netwolf for 使V.34与V.17的返回值表示方式一致，2011.01.07
	int nSpeed = ((pFaxOp->speed > 1000) ? (pFaxOp->speed / 100) : pFaxOp->speed);
    APIDEBUG_RETURN_INT(pFaxOp->speed)
    return nSpeed;
	//+++ end +++ changed by netwolf for 使V.34与V.17的返回值表示方式一致，2011.01.07
}

//+++end+++  added bu xxh for SsmFaxGetSpeed, 2005.5.16

void WINAPI SsmFaxSetMaxSpeed(int speed)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=-1;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetMaxSpeed(%d): ", speed);

#endif
    //if(speed==14400||speed==9600||speed==4800) //masked by xxh for support eCM
    if (speed == 14400 || speed == 12000 || speed == 9600 || speed == 7200|| speed == 4800) //added by xxh for support ECM
    {
        Cfg.nFaxMaxSpeed = speed;
		Cfg.nFaxType = 2;
		SetFaxMaxSpeedAndFaxType(Cfg.nFaxMaxSpeed, Cfg.nFaxType); //added by xxj for MN-556 通道速度分开设置 2012.09.18
        APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
        return;
    }
	//+++start+++ added by netwolf for V.34,2010.10.12
	else if(speed <= 33600 && speed % 2400 == 0)
	{
        Cfg.nFaxMaxSpeed = speed;
		Cfg.nFaxType = 1;
		SetFaxMaxSpeedAndFaxType(Cfg.nFaxMaxSpeed, Cfg.nFaxType); //added by xxj for MN-556 通道速度分开设置 2012.09.18
        APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
        return;
	}
	//+++ end +++ added by netwolf for V.34,2010.10.12

    sprintf(szSsmErrMsg, "parameter out of range");

    APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
}

//++Start++ added by xxj for MN-556 通道速度分开设置 2012.09.18 
//将Cfg.nFaxMaxSpeed设置到每一个传真通道的nFaxMaxSpeedPerCh
//将Cfg.nFaxType设置到每一个传真通道的nFaxTypePerCh
int SetFaxMaxSpeedAndFaxType(int speed, int nFaxType) 
{
	PCH_INFO pCh;
	PFAX_OP pFaxOp;
	for (int nCh = 0; nCh != Cfg.nMaxAppCh; ++nCh)
	{
		if (ValidateAppCh(nCh))
		{
			pCh = &Board[pAppCh[nCh].nBId].pCh[pAppCh[nCh].nBCh];
			if (pCh->nHwChType == SOFTFAX_CH)
			{
				pFaxOp = &pCh->FaxOp;
				pFaxOp->nFaxMaxSpeedPerCh = speed;
				pFaxOp->nFaxTypePerCh = nFaxType;
			}
		}
	}
	return 1;
}

BOOL SetFaxMaxSpeedPerCh(PCH_INFO pCh, int speed)
{
	PFAX_OP pFaxOp;
	if ((speed != 14400 && speed != 12000 && speed != 9600 && speed != 7200 && speed != 4800) //V17
		&& (speed > 33600 || speed % 2400)) //V34
	{
		wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Invalid speed(%d), please check the speed!", speed);
        return FALSE;
	}
    pFaxOp = &pCh->FaxOp;

	if (speed == 14400 || speed == 12000 || speed == 9600 || speed == 7200|| speed == 4800) //added by xxh for support ECM
    {
		pFaxOp->nFaxMaxSpeedPerCh = speed;
		pFaxOp->nFaxTypePerCh = 2;
    }
	else if(speed <= 33600 && speed % 2400 == 0)
	{
        pFaxOp->nFaxMaxSpeedPerCh = speed;
		pFaxOp->nFaxTypePerCh = 1;
	}
	return TRUE;
}

int WINAPI SsmFaxSetChSpeed(int ch, int speed)
{ 
#ifdef SHP_A3_TRACE

    APIDEBUG_PROLOG();
	if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetChSpeed(ch = %d, speed = %d): ", ch, speed);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

	if (!ValidateFaxCh(pCh)) return -1;

	if (!SetFaxMaxSpeedPerCh(pCh, speed))
	{
#ifdef SHP_A3_TRACE
        if (Cfg.bApiDbg) DVApiShowError(ch);
#endif
        return -1;
	}

//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#ifdef SHP_A3_TRACE
		if(Cfg.bApiDbg)DVApiShowOK(ch);
#endif
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

    return 0;

}
//++End++ added by xxj for MN-556 通道速度分开设置 2012.09.18 

int WINAPI SsmFaxCheckEnd(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxCheckEnd(%d): ", ch);
#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    PFAX_OP pFaxOp = &pCh->FaxOp;

    int nResult;

    if (pFaxOp->FaxStat == S_FAX_Wait)
    {
        if (pFaxOp->fax_error)
        {
            pFaxOp->fax_error = 0;

            if (pFaxOp->ucFaxEnd) nResult = 1;
            else     nResult = 2;
        }
        else nResult = 1;
    }
    else
    {
        if (pFaxOp->ucFaxEnd)  nResult = 3;
        else      nResult = 0;
    }

    if (pFaxOp->bFaxToPhone == 1)
    {
        if (pFaxOp->ucFaxEnd)  nResult = 1;
        else      nResult = 2;

        pFaxOp->bFaxToPhone = 0;
    }

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmFaxCheckEnd != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmFaxCheckEnd = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmFaxSetID(int ch, LPCSTR myid)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetID(%d,%s): ", ch, myid);

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25
    if (strlen(myid) > 20)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of myid must less than or equal to 20");
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    strcpy(pFaxOp->station, myid);

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

int WINAPI SsmFaxGetID(int ch, LPSTR myid)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetID(%d,0x%08lx): ", ch, (long)myid);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    //if(myid == NULL || strcmp(myid, "") == 0) //masked by xxh for take out unwanted limit, 2006.4.17
    if (myid == NULL)      //added by xxh for take out unwanted limit, 2006.4.17
    {
        sprintf(szSsmErrMsg, "#%d SsmFaxGetID ID is NULL!", ch);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    strcpy(myid, pFaxOp->callid);

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE

    if (Cfg.bApiDbg)
    {
        int nResult = strlen(myid);

		// if(pCh->nSsmFaxGetID != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
        {
            wsprintf(szDbgApi0, "return=OK:  RcvFaxID=%s", myid);
            strcat(szDbgApi, szDbgApi0);
            //OutputDebugString(szDbgApi);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
			OutputDbgviewMsg(ch,szDbgApi);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        }
    }

#endif
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

//+++start+++ added by xxh for SC-847, 2008.5.6
//0 -- 表示正常结束
//1 -- 表示数据后直接收到DCN，可能是发送方终止传真发送
int WINAPI SsmFaxGetDcnTag(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetDcnTag(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1;

	int nResult;

    if (pCh->FaxOp.ucDcnReady  == 2)
        nResult = 0;
    else
        nResult = (int)pCh->FaxOp.ucDcnReady;
	//+++START+++masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
	/*
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg && pCh->nSsmFaxGetDcnTag != nResult)
    {
        //pCh->nSsmFaxGetRcvBytes = nResult;//masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
        pCh->nSsmFaxGetDcnTag = nResult;//added by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
        APIDEBUG_RETURN_INT(nResult);
    }
#endif
	*/
	//+++END+++masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
	//+++START+++added by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg) APIDEBUG_RETURN_INT(nResult);
#endif
	//+++END+++added by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
    return nResult;
}

//+++end+++  added by xxh for SC-847, 2008.5.6

//+++start+++ added by xxh for support ECM, 2007.2.27
int WINAPI SsmFaxGetMode(int ch, int * pnDir, int *pnResMode, int * pnTransMode)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetMode(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (pFaxOp->FaxStat == S_FAX_Wait)
	{
		APIDEBUG_RETURN_OK//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		return 0; //表示传真通道处于空闲状态
	}
    *pnDir = pFaxOp->issend;

    if (pFaxOp->issend)  *pnResMode = pFaxOp->is_fine;
    else     *pnResMode = pFaxOp->rcv_fine;

    *pnTransMode = pFaxOp->EcmTab.bEcmConnect;

    APIDEBUG_RETURN_OK
    return 1;          //表示传真通道处于收发状态
}

int WINAPI SsmFaxSetCodeMode(int ch, int nMode, DWORD dwReserver)
{	//设置传真通道的压缩编码方式
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetCodeMode(%d, %d): ", ch,nMode);

#endif

	if(!SsmApiIsOpen())		return -1;
	if(!ValidateAppCh(ch))	return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if(!ValidateFaxCh(pCh))	return -1;
	PFAX_OP pFaxOp = &pCh->FaxOp;
	if(nMode > MMR_CODE || nMode < MH_CODE)	return -1;
	pFaxOp->nOpFax_CodeMode = nMode;
	APIDEBUG_RETURN_OK
	return 1;
}

int WINAPI SsmFaxGetCodeMode(int ch, DWORD * dwReserver)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetCodeMode(%d): ", ch);

#endif
	if(!SsmApiIsOpen())		return -1;
	if(!ValidateAppCh(ch))	return -1;
	PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];
	if(!ValidateFaxCh(pCh))	return -1;
	PFAX_OP pFaxOp = &pCh->FaxOp;

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmFaxCheckEnd != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        APIDEBUG_RETURN_INT(pFaxOp->n2Dimensional);
    }

#endif

	return pFaxOp->n2Dimensional;	
}

int WINAPI SsmFaxSetTransMode(int ch, int nMode)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetTransMode(%d, %d): ", ch, nMode);

#endif
    if (!SsmApiIsOpen())  return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1;

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (nMode) pFaxOp->EcmTab.bEcmOp = TRUE;
    else  pFaxOp->EcmTab.bEcmOp = FALSE;

    pFaxOp->EcmTab.bEcmFaxType = pFaxOp->EcmTab.bEcmOp;//added by xxh for SC-1435

    APIDEBUG_RETURN_OK
    return 1;          //表示传真通道处于收发状态
}

//+++end+++  added by xxh for support ECM, 2007.2.27

int WINAPI SsmFaxSetSendMode(int ch, int mode)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxSetSendMode(%d,%d): ", ch, mode);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    pFaxOp->is_fine = mode & 0x01;

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
    return 0;
}

int WINAPI SsmFaxGetRcvBytes(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetRcvBytes(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

// if( !pFaxOp->issend ) return pFaxOp->pagelen; // masked by cxg,02.20,2002 for API-DEBUG
// return 0; // not recieving      // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult;

    if (!pFaxOp->issend) nResult = pFaxOp->pagelen;
    else                  nResult = 0;     // not recieving
	//+++START+++masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
	/*
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg && pCh->nSsmFaxGetRcvBytes != nResult)
    {
        pCh->nSsmFaxGetRcvBytes = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
	*/
	//+++END+++masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
	//+++START+++added by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
#ifdef SHP_A3_TRACE
    if (Cfg.bApiDbg )  APIDEBUG_RETURN_INT(nResult);
#endif
	//+++END+++added by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
    return nResult;
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmFaxGetSendBytes(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetSendBytes(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

// if( pFaxOp->issend == 1 )        // masked by cxg,02.20,2002 for API-DEBUG
//  return pFaxOp->curpagelen - pFaxOp->pagelen;  // masked by cxg,02.20,2002 for API-DEBUG
// return 0; // not sending        // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult;

    if (pFaxOp->issend == 1) nResult = pFaxOp->curpagelen - pFaxOp->pagelen;
    else                      nResult = 0;     // not sending

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmFaxGetSendBytes != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmFaxGetSendBytes = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


//+++Start+++ added by xxh for Fax Fail Reason, 2008.1.4
int WINAPI SsmFaxGetFailReason(int ch)
{
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetFailReason(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (pFaxOp->wFaxDspStatus > 2) //added by xxh for Ganada Fax, 2008.2.18
        pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;
		//return Fax_End_Dsp_Fail;
    if (Cfg.bApiDbg)
    {
        APIDEBUG_RETURN_INT(pFaxOp->nFaxEndReason);
    }

    return pFaxOp->nFaxEndReason;
}

//+++end+++  added by xxh for Fax Fail Reason, 2008.1.4

//+++start+++ added by xxh for SsmFaxGetAllBytes, 2005.5.20
int WINAPI SsmFaxGetAllBytes(int ch)
{

#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmFaxGetAllBytes(%d): ", ch);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    PFAX_OP pFaxOp = &pCh->FaxOp;

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

    int nResult;

    if (pFaxOp->issend == 1) nResult = pFaxOp->curpagelen;
    else                      nResult = 0;     // not sending

	if(Cfg.bApiDbg ) //&& pCh->nSsmFaxGetAllBytes != nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmFaxGetSendBytes = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

//+++end+++ added by xxh for SsmFaxGetAllBytes, 2005.5.20


//+++start+++ added by xxh for 增加指定页发送传真, 2003.4.15
//参数 int ch---通道
//  char *filename---文件名
//  int nStartPage---起始页
//返回 -1 --- 失败
//   0 --- 成功
int WINAPI SsmFaxStartSendEx(int ch, LPCSTR filename, int nStartPage, int nEndPage)
{
    int   i, nRet;
    int   nFileStrLen;
    WORD  wAux;
    PIMAGTAG pImagTag;
    char  FileName[MAX_PATH], *lpFileExt3, *lpFileExt4;
    char  fax_head[128];
    WORD  wDirEntryNum;
    DWORD  dw, dwTemp;
	DWORD dw1;//addyed for tlg DS-2162 2011 08.30
    BOOL  bRet;
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg)
    {
		*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        if (filename == NULL || strcmp(filename, "") == 0)
            wsprintf(szDbgApi, "<API> SsmFaxStartSendEx(%d, NULL, %d, %d)", ch, nStartPage, nEndPage);
        else
            wsprintf(szDbgApi, "<API> SsmFaxStartSendEx(%d, %s, %d, %d)", ch, filename, nStartPage, nEndPage);
    }

#endif
    //+++start+++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (strlen(filename) >= MAX_PATH)
    {
        wErrorCode = C_ERROR_INVALID_PARAMETER;
        wsprintf(szSsmErrMsg, "Length of filename must less than %d", MAX_PATH);
        return -1;
    }

    //+++ end +++ added by yjl for 060228-bug-语音部-检查并修改驱动有隐患的字符串操作代码, 2006.5.25

    if (!SsmApiIsOpen())  return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

    if (!ValidateFaxCh(pCh)) return -1; //added by xxh for support ECM

	//+++start+++ added by netwolf for v.34,2010.05.20
	if(HwQueryOp(pCh->nBId,pCh->nBCh,HW_QUERY_OpFaxV34) == 1 && pCh->BusOp.nBindCh == -1)
	{
        wErrorCode = C_ERROR_OP_FAILURE;
        wsprintf(szSsmErrMsg, "not linked with voc channel first %d", MAX_PATH);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
	}
	//+++ end +++ added by netwolf for v.34,2010.05.20

    PFAX_OP pFaxOp = &pCh->FaxOp;

    pImagTag = &pFaxOp->ImagTag;

    if (filename == NULL || strcmp(filename, "") == 0)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }
    else if (strlen(filename) < 4)
    {
        sprintf(szSsmErrMsg, "FaxCh%d SsmFaxStartSend File is NULL ", ch);
        wErrorCode = C_ERROR_INVALID_PARAMETER;
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    strcpy(FileName, filename);

    _strupr(FileName);
    nFileStrLen = strlen(FileName);
    lpFileExt3 = nFileStrLen > 4 ? &FileName[nFileStrLen-4] : FileName;
    lpFileExt4 = nFileStrLen > 5 ? &FileName[nFileStrLen-5] : FileName;

    if (strcmp(lpFileExt3, ".TIF") == 0 || strcmp(lpFileExt4, ".TIFF") == 0) //added by xxh for 扩展名辨别, 2003.4.18
        pFaxOp->bFlag = TIFF;
    else if (strcmp(lpFileExt3, ".FAX") == 0) //added by xxh for 扩展名辨别, 2003.4.18
        pFaxOp->bFlag = FAX;
    else
    {
        sprintf(szSsmErrMsg, "No support %s file type", filename);
		APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
        return -1;
    }

    if (pFaxOp->FaxStat != S_FAX_Wait)
    {
        sprintf(szSsmErrMsg, "ch=%d is not idle!", ch);
        wErrorCode = C_ERROR_FILEOP_FAILURE;
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    pFaxOp->fax_handle = CreateFile(filename, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);  //added by xxh for support ECM

    if (pFaxOp->fax_handle == INVALID_HANDLE_VALUE)
    {
        sprintf(szSsmErrMsg, "Open File %s Error!", filename);
        wErrorCode = C_ERROR_FILEOP_FAILURE;
        APIDEBUG_APPEND_ERRMSG // appended by cxg,02.20,2002 for API-DEBUG
        return -1;
    }

    if (pFaxOp->bFlag == FAX)
    {
        bRet = ReadFile(pFaxOp->fax_handle, fax_head, 128, &dwTemp, NULL);

        if (strncmp("G3", fax_head, 2) != 0 || bRet == FALSE)
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            wErrorCode = C_ERROR_FILEOP_FAILURE;
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }
    }

    if (pFaxOp->bFlag == TIFF)  //add by mjb 2002.11.11 support_tiff
    {
        pImagTag->pdwStripOff = NULL;
        pImagTag->pdwStripByteCnt = NULL;

        if (!ReadFile(pFaxOp->fax_handle, &wAux, sizeof(WORD), &dwTemp, NULL))
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            wErrorCode = C_ERROR_FILEOP_FAILURE;
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
            APIDEBUG_APPEND_ERRMSG
            return -1;
        }

        //get endian method
        if (wAux == 0X4949)  pImagTag->bEndian = LITTLE_ENDIAN;
        else if (wAux == 0X4D4D) pImagTag->bEndian = BIG_ENDIAN;
        else
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return  -1;
        }

        bRet = ReadFile(pFaxOp->fax_handle, &wAux, sizeof(WORD), &dwTemp, NULL);

        if (pImagTag->bEndian == BIG_ENDIAN)  wAux = btol(wAux);

        if (wAux != 0x2a || (!bRet))
        {
            sprintf(szSsmErrMsg, "File Format Error!");
            CloseHandle(pFaxOp->fax_handle);
            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return  -1; //not support file format
        }

        nRet = checkTiff(pFaxOp->fax_handle, pImagTag);

        if (nRet)
        {
            if (nRet == 1)
                sprintf(szSsmErrMsg, "Tiff File have bad Tag!");
            else if (nRet == 2)
                sprintf(szSsmErrMsg, "Not g3 format Tiff File !");
            else if (nRet == 3)
                sprintf(szSsmErrMsg, "Empty Tiff File !");
            else if (nRet == 4)
                sprintf(szSsmErrMsg, "File Operation Fail!");

            CloseHandle(pFaxOp->fax_handle);

            pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
			APIDEBUG_APPEND_ERRMSG//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
            return -1;
        }
		pFaxOp->wB4Flag = pImagTag->wB4Flag;	//For B4
        pFaxOp->is_fine = pImagTag->bIsFine;
    }

    if (nEndPage < -1)
    {
        sprintf(szSsmErrMsg, "nEndPage=%d--EndPage too small!", nStartPage);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    if ((nStartPage > nEndPage) && (nEndPage != -1))
    {
        sprintf(szSsmErrMsg, "nStartPage=%d nEndPage=%d Invalid parameter!", nStartPage, nEndPage);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    if (nStartPage >= 1)
    {
        for (i = 1; i < nStartPage; i++) //移动文件指针，跳过nStartPage指定的前几页
        {
            if (pFaxOp->bFlag == FAX) //FAX
            {
                if (!ReadFile(pFaxOp->fax_handle, &pFaxOp->pagelen, 4, &dwTemp, NULL))
                {
                    sprintf(szSsmErrMsg, "start page too great!");
                    APIDEBUG_APPEND_ERRMSG
                    return -1;
                }

                SetFilePointer(pFaxOp->fax_handle, pFaxOp->pagelen, NULL, FILE_CURRENT);

                //_llseek(pFaxOp->fax_handle, pFaxOp->pagelen, FILE_CURRENT);
                dw = _TELL(pFaxOp->fax_handle); //获得文件当前的指针

                if (!ReadFile(pFaxOp->fax_handle, &pFaxOp->pagelen, 4, &dwTemp, NULL))
                {
                    sprintf(szSsmErrMsg, "start page too great!");
                    APIDEBUG_APPEND_ERRMSG
                    return -1;
                }

                SetFilePointer(pFaxOp->fax_handle, dw, NULL, FILE_BEGIN);

                //_llseek(pFaxOp->fax_handle, dwTemp, FILE_BEGIN);
                pFaxOp->pagelen = 0;
            }

            if (pFaxOp->bFlag == TIFF) //TIFF
            {
                bRet = ReadFile(pFaxOp->fax_handle, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

                if (pImagTag->bEndian == BIG_ENDIAN) pImagTag->dwIfdOff = btol(pImagTag->dwIfdOff);

                if (!(pImagTag->dwIfdOff && bRet))
                {
                    sprintf(szSsmErrMsg, "start page too great!");
                    APIDEBUG_APPEND_ERRMSG
                    return -1;
                }

                SetFilePointer(pFaxOp->fax_handle, pImagTag->dwIfdOff, NULL, FILE_BEGIN);

                bRet = ReadFile(pFaxOp->fax_handle, &wDirEntryNum, sizeof(WORD), &dw, NULL);

                if (pImagTag->bEndian == BIG_ENDIAN) wDirEntryNum = btol(wDirEntryNum);

                //获得下一个目录的指针
                pImagTag->dwnextReadAddr = pImagTag->dwIfdOff + 2 + (wDirEntryNum * 12);

                SetFilePointer(pFaxOp->fax_handle, pImagTag->dwnextReadAddr, NULL, FILE_BEGIN);

                dwTemp = _TELL(pFaxOp->fax_handle);

                bRet = ReadFile(pFaxOp->fax_handle, &pImagTag->dwIfdOff, sizeof(DWORD), &dw, NULL);

                if (!(pImagTag->dwIfdOff && bRet)) //下一页不存在
                {
                    sprintf(szSsmErrMsg, "start page too great!");
                    APIDEBUG_APPEND_ERRMSG
                    return -1;
                }

                SetFilePointer(pFaxOp->fax_handle, dwTemp, NULL, FILE_BEGIN);

                pImagTag->dwnextReadAddr = 0;
                pImagTag->dwIfdOff   = 0;
            }

        }
    }
    else
    {
        sprintf(szSsmErrMsg, "nStartPage=%d--StartPage too small!", nStartPage);
        APIDEBUG_APPEND_ERRMSG
        return -1;
    }

    if (nEndPage != -1)  pFaxOp->nCountPage = nEndPage - nStartPage;
    else     pFaxOp->nCountPage = -1;

	if(pCh->FaxOp.bOpFaxV34 == 1)
	{
		//if(Cfg.nFaxType == 1) //masked by xxj for MN-556 通道速度分开设置 2012.09.18 
		if (pCh->FaxOp.nFaxTypePerCh == 1) //added by xxj for MN-556 通道速度分开设置 2012.09.18 
		{
			HwSetChType(pCh->nBId,pCh->nBCh,1);
			pCh->FaxOp.ucFaxType = 1;
		}
		else
		{
			HwSetChType(pCh->nBId,pCh->nBCh,2);
			pCh->FaxOp.ucFaxType = 2;
		}
		pCh->nHwChOldType = pCh->nHwChType;
		pCh->nHwChType = SOFTFAX_CH;
		pCh->bEnOpFax = TRUE;
	}

    pFaxOp->addPnt  = 0;

    pFaxOp->opPnt  = 0;

    pFaxOp->curFileNum = 1;

    //soft-fax mjb 2002.08.21
    pFaxOp->nNoDataCnt = 0;

    pFaxOp->ucMultiFax = 0; //added by xxh for multi fax, 2004.10.13

    pFaxOp->issend  = 1;
	/***********added by tlg for FAX no EventFilter**********/
	if (pFaxOp->FaxStat != S_FAX_Init && NO_EVENT != nEventWorkMode)
	{	
		dw1 = (DWORD)pFaxOp->FaxStat;
		dw1 <<= 16;
		dw1 |= (DWORD)S_FAX_Init;
		EventFilter(E_CHG_ChState, pCh->nAppCh, dw1);
	}
	/*******End by tlg for FAX no EventFilter,2011,08,30******/


    pFaxOp->FaxStat  = S_FAX_Init;

    pFaxOp->callid[0] = ' ';

    pFaxOp->callid[1] = 0;

    pFaxOp->fax_error = 1;

    pFaxOp->UserStop = 0; //added by xxh for 文件句柄, 2003.7.17
	pFaxOp->ucStopLink = 0;

    pFaxOp->bFaxToPhone = 0;//added by xxh for phone_fax, 2003.7.23

    pFaxOp->ucFaxEnd = 0; //added by xxh for 软传真支持4路, 2004.2.9 //ssmfaxchkend输出3，表示传真数据已经收发完成

    pFaxOp->go   = 1; //added by xxh for 软传真支持4路, 2004.2.23

    pFaxOp->page_count = 0; //added by xxh for Fax Page 清零, 2004.3.8

    APIDEBUG_RETURN_OK
    return 0;
}

//+++end+++ added by xxh for 增加指定页发送传真, 2003.4.15

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ MODEM OPERATION API  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

int WINAPI SsmEnableCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmEnableCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwEnableCh( pCh->nBId, pCh->nBCh );     // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwEnableCh(pCh->nBId, pCh->nBCh);

    APIDEBUG_RETURN_INT(nResult);

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmDisableCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmDisableCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwDisableCh(pCh->nBId, pCh->nBCh );  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwDisableCh(pCh->nBId, pCh->nBCh);

    APIDEBUG_RETURN_INT(nResult);

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI  SsmResetCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmResetCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwResetCh(pCh->nBId, pCh->nBCh);      // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwResetCh(pCh->nBId, pCh->nBCh);

    APIDEBUG_RETURN_INT(nResult);

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmCheckResetCh(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmCheckResetCh(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwCheckResetCh(pCh->nBId, pCh->nBCh);    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwCheckResetCh(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmCheckResetCh!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmCheckResetCh = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetLSR(int ch, unsigned char *retu)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetLSR(%d,0x%08lx): ", ch, (unsigned long)retu);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetLSR( pCh->nBId, pCh->nBCh, retu);    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetLSR(pCh->nBId, pCh->nBCh, retu);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetLSR!=((int)(*retu))) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetLSR = ((int)(*retu));
        wsprintf(szDbgApi0, "return=%d:  LSR=%d", nResult, (int)(*retu));
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		OutputDbgviewMsg(ch,szDbgApi);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI  SsmGetMSR(int ch , unsigned char *retu)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetMSR(%d,0x%08lx): ", ch, (unsigned long)retu);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetMSR( pCh->nBId, pCh->nBCh, retu);    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetMSR(pCh->nBId, pCh->nBCh, retu);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetMSR!=((int)(*retu))) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetMSR = ((int)(*retu));
        wsprintf(szDbgApi0, "return=%d:  MSR=%d", nResult, (int)(*retu));
        strcat(szDbgApi, szDbgApi0);
        //OutputDebugString(szDbgApi);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		OutputDbgviewMsg(ch,szDbgApi);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetRTS(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRTS(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetRTS( pCh->nBId, pCh->nBCh );     // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetRTS(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRTS!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRTS = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetCTS(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetCTS(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetCTS( pCh->nBId, pCh->nBCh );     // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetCTS(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetCTS!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetCTS = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmGetOH(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetOH(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetOH(pCh->nBId, pCh->nBCh );      // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetOH(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetOH!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetOH = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int WINAPI SsmDetectCarry(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmDetectCarry(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpModem( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpModem(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwDetectCarry(  pCh->nBId, pCh->nBCh );    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwDetectCarry(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmDetectCarry!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmDetectCarry = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ SERIAL PORT IO OPERATION API @@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
int  WINAPI SsmReadRxBuf(int ch , int nLen, char *lpcRxBuf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmReadRxBuf(%d,%d,0x%08lx): ", ch, nLen, (unsigned long)lpcRxBuf);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwReadRxBuf( pCh->nBId, pCh->nBCh, nLen, lpcRxBuf);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwReadRxBuf(pCh->nBId, pCh->nBCh, nLen, lpcRxBuf);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmReadRxBuf!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmReadRxBuf = nResult;

        wsprintf(szDbgApi0, "return=%d:  DATA=", nResult);
        strcat(szDbgApi, szDbgApi0);
        int i, m = (nResult > 20) ? 20 : nResult;

        for (i = 0; i < m; i++)
        {
            wsprintf(szDbgApi0, "%02x ", lpcRxBuf[i]);
            strcat(szDbgApi, szDbgApi0);
        }

        if (nResult > 20) strcat(szDbgApi, "...");

        //OutputDebugString(szDbgApi);//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
		OutputDbgviewMsg(ch,szDbgApi);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int  WINAPI SsmGetRxBufLen(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetRxBufLen(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetRxBufLen( pCh->nBId, pCh->nBCh );     // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetRxBufLen(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetRxBufLen!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetRxBufLen = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI SsmClearRxBuf(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearRxBuf(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return;  // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return;      // appended by cxg,02.20,2002 for API-DEBUG

    HwClearRxBuf(pCh->nBId, pCh->nBCh);

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
}

int  WINAPI SsmWriteTxBuf(int ch, int nLen, char * lpcTxBuf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg)
    {
        wsprintf(szDbgApi, "<API> SsmWriteTxBuf(%d,%d,0x%08lx): ", ch, nLen, (unsigned long)lpcTxBuf);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwWriteTxBuf( pCh->nBId, pCh->nBCh, nLen, lpcTxBuf);  // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwWriteTxBuf(pCh->nBId, pCh->nBCh, nLen, lpcTxBuf);

    APIDEBUG_RETURN_INT(nResult);

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int  WINAPI SsmWriteTxBuf_S(int ch, char *s)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg)
    {
        if (strlen(s) < 50) wsprintf(szDbgApi, "<API> SsmWriteTxBuf_S(%d,%s): ", ch, s);
        else               wsprintf(szDbgApi, "<API> SsmWriteTxBuf_S(%d,0x%08lx): ", ch, (unsigned long)s);
    }

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwWriteTxBuf_S(  pCh->nBId, pCh->nBCh, s);    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwWriteTxBuf_S(pCh->nBId, pCh->nBCh, s);

    APIDEBUG_RETURN_INT(nResult);

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int  WINAPI SsmWriteTxBuf_C(int ch , char buf)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmWriteTxBuf_C(%d,%c): ", ch, buf);

#endif

    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwWriteTxBuf_C( pCh->nBId, pCh->nBCh, buf);    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, buf);

    APIDEBUG_RETURN_INT(nResult);

    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int  WINAPI SsmGetTxBufRemain(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTxBufRemain(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetTxBufRemain( pCh->nBId, pCh->nBCh );    // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetTxBufRemain(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetTxBufRemain!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetTxBufRemain = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

int  WINAPI SsmGetTxBufLen(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmGetTxBufLen(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return -1;

    if (!ValidateAppCh(ch)) return -1;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return -1; // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return -1;     // appended by cxg,02.20,2002 for API-DEBUG

// return HwGetTxBufLen( pCh->nBId, pCh->nBCh );     // masked by cxg,02.20,2002 for API-DEBUG
    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    int nResult = (int)HwGetTxBufLen(pCh->nBId, pCh->nBCh);

#ifdef SHP_A3_TRACE
	if(Cfg.bApiDbg ) //&& pCh->nSsmGetTxBufLen!=nResult) //Modify by pgy SC-2778 for Api log output every time,2009/04/28
    {
        pCh->nSsmGetTxBufLen = nResult;
        APIDEBUG_RETURN_INT(nResult);
    }

#endif
    return nResult;

    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG
}

void WINAPI SsmClearTxBuf(int ch)
{
    // appended by cxg,02.20,2002 for API-DEBUG
#ifdef SHP_A3_TRACE
	APIDEBUG_PROLOG();
	*DbgApiCh=ch;//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
    if (Cfg.bApiDbg) wsprintf(szDbgApi, "<API> SsmClearTxBuf(%d): ", ch);

#endif
    if (!SsmApiIsOpen()) return;

    if (!ValidateAppCh(ch)) return;

    PCH_INFO pCh = &Board[pAppCh[ch].nBId].pCh[pAppCh[ch].nBCh];

// if( ! HwQueryOpSerialIo( pCh->nBId, pCh->nBCh ) ) return;  // masked by cxg,02.20,2002 for API-DEBUG
    if (!QueryOpSerialIo(pCh, TRUE)) return;     // appended by cxg,02.20,2002 for API-DEBUG

    HwClearTxBuf(pCh->nBId, pCh->nBCh);

    APIDEBUG_RETURN_OK // appended by cxg,02.20,2002 for API-DEBUG
}

//soft-fax 2002.08.14
//在软传真时，清除12个EOL和DLE ETX 之间的冗余数据
void FaxAuxProcess(HANDLE hFile)
{
    //add by mjb 2002.11.06 处理不对，先不处理
    return;

    int i, j, old_i, old_j;
    DWORD dw;
    int nEol = 0;

    BYTE ucTmp;
    WORD wAux = 0;
    LONG lSize = SetFilePointer(hFile, 0, NULL, FILE_END);//_llseek( hFile, 0, FILE_END );

    LPBYTE lpBuf = (LPBYTE)GlobalAlloc(GPTR,  lSize);

    if (lpBuf == NULL)  return;

    SetFilePointer(hFile, 0, NULL, FILE_BEGIN);

    //_llseek( hFile, 0, FILE_BEGIN );
    ReadFile(hFile, lpBuf, lSize, &dw, NULL);

    //_lread( hFile, lpBuf, lSize);

    old_i = 128;

    old_j = 0;

    for (i = 128; i < lSize; i++)
    {
        if (nEol == 6) break;

        ucTmp = lpBuf[i];

        for (j = 0; j < 8; j++)
        {
            wAux <<= 1;
            wAux |= (ucTmp >> j) & 0x1;
            wAux &= 0x0fff;

            if (wAux == 1)
            {
                if ((i*8 + j - old_i*8 - old_j) == 12)
                    nEol++;
                else nEol = 0;

                old_i = i;

                old_j = j;
            }
        }
    }

    if ((lSize - 2 - i) > 0)
    {
        memset(lpBuf, 0xff, lSize - 2 - i);
        SetFilePointer(hFile, i, NULL, FILE_BEGIN);
        //_llseek( hFile, i, FILE_BEGIN );
        WriteFile(hFile, lpBuf, lSize - 2 - i, &dw, NULL);
        //_lwrite( hFile, (const char *)lpBuf,  lSize-2-i );
    }

    GlobalFree(lpBuf);

    return;
}

//add by mjb 2002.11.13  support_tiff
void HaltTxFaxProcess(PFAX_OP pFaxOp) //注意ECM和数据流方式的共同点
{
    HANDLE hFile;
    PIMAGTAG pImagTag;
    hFile = pFaxOp->fax_handle;
    pImagTag = &pFaxOp->ImagTag;

    //add by mjb 2002.11.11  support_tiff

    if (pFaxOp->bFlag == TIFF)
    {
        if (pImagTag->pvImagBuf != NULL) //added by xxh for fax send speed, 2005.6.15
            pImagTag->pvImagBuf = (PVOID)GlobalFree((HGLOBAL)pImagTag->pvImagBuf); //added by xxh for 10f Fax, 2005.6.27

        //free( pImagTag->pvImagBuf );  //masked by xxh for 10f Fax, 2005.6.27
        pImagTag->pvImagBuf = NULL;
    }

	//+++start+++ added by netwolf for 容错，2010.09.09
    if (pImagTag->pdwStripOff)  pImagTag->pdwStripOff  = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripOff);

    if (pImagTag->pdwStripByteCnt) pImagTag->pdwStripByteCnt = (PDWORD)GlobalFree((HGLOBAL)pImagTag->pdwStripByteCnt);
	//+++ end +++ added by netwolf for 容错，2010.09.09
    //++start+++ added by xxh for support ECM
    //if(pFaxOp->EcmTab.pucRSBuf != NULL)
    //{
    // pFaxOp->EcmTab.pucRSBuf = (PUCHAR)GlobalFree((HGLOBAL)pFaxOp->EcmTab.pucRSBuf);
    /// pFaxOp->EcmTab.pucRSBuf = NULL;
    // pFaxOp->EcmTab.nRSBufLen = 0;
    //}
    //if(pFaxOp->EcmTab.pRSEcm != NULL) ReleaseRSEcm(&pFaxOp->EcmTab, pFaxOp->EcmTab.nRSMaxFrame);
    //ResetEcmSendPara(pFaxOp, pFaxOp->EcmTab.nRSMaxFrame);
    //+++end+++  added by xxhfor support ECM
    //_lclose(hFile); //masked by xxh for 文件句柄, 2003.7.17
    //+++start+++added by xxh for 文件句柄, 2003.7.17
    if (pFaxOp->fax_handle  != INVALID_HANDLE_VALUE)
    {
        CloseHandle(hFile);
        //_lclose(hFile);
        pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
    }

    //+++end+++//added by xxh for 文件句柄, 2003.7.17

    //add by mjb 2001.11.15
    while (pFaxOp->opPnt != pFaxOp->addPnt)
    {
        if (pFaxOp->ucMultiFax)
        {
            hFile = pFaxOp->fmPool[pFaxOp->opPnt].FaxHandle;
            CloseHandle(hFile);
        }
        else
        {
            hFile = pFaxOp->faxpool[pFaxOp->opPnt];
            CloseHandle(hFile);
        }

        pFaxOp->opPnt++;

        if (pFaxOp->opPnt == SIZE) pFaxOp->opPnt = 0;
    }

    pFaxOp->PageSendStat = 0;

    pFaxOp->curpagelen = 0;
    pFaxOp->pagelen  = 0;
    pFaxOp->UserStop = 0; //added by xxh for Debug_Fax, 2003.6.23
	pFaxOp->ucStopLink = 0;
    return;
}


//+++start+++ added by xxh for xp fax, 2004.5.31
int f_get_eol(UCHAR * p, DWORD dwLen, UCHAR ** pNowPoint, UCHAR *pucBit,DWORD * pdwCurPnt,short *pw,short * pc)  //获得
{
    short a, b;
    DWORD dw;
    dw = 0;

    for (a = 0xfff; a != 1;)
    {
        if ((b = f_get_bit(p, dwLen, &dw, pucBit,pdwCurPnt,pw,pc)) == -1)
            return -1;

        a = ((a << 1) | b) & 0xfff;
    }

    *pNowPoint = (p + dw);

    return 1;
}

//解码行程编码
//返回:-2 行结束;-1未找到匹配;N为码字为位数
int f_search(short int typea, short int l, short int a)
{

    struct  code_entry   *e;

    if (l == 12 && a == 1)
        return(-2);

    if ((e = code_table[l - 1][typea]) != 0)
    {
        for (; e->code; e++)
            if (e->code == a)
                return(e->value);
    }

    if (l == 13)
        return(-2);
    else
        return(-1);
}

int f_get_code(int typea, int *len, UCHAR*p, DWORD dwlen, DWORD *pdw, UCHAR *pucBit,DWORD * pdwCurPnt,short *pw,short * pc)
{
    short int a = 0, b, l = 0;

    while (1)
    {
        if ((b = f_get_bit(p, dwlen, pdw, pucBit,pdwCurPnt,pw,pc)) == -1)
            return(-1);   //all data

        a = (a << 1) | b;

        l++;

        switch (*len = f_search(typea, l, a))
        {
        case -2:
            return(1);

        case -1:
            break;

        default:
            return(0);
        }
    }
}


//从G3文件中取出一组完整的原子编码
//返回: 0 OK;1出错或行结束
int f_get_pels(int typea, int *len , UCHAR *p, DWORD dwLen, DWORD *pdw, UCHAR *pucBit,DWORD * pdwCurPnt,short *pw,short * pc)
{
    short int a = 0;
    int nRet;

    while (1)
    {
        nRet = f_get_code(typea, len, p, dwLen, pdw, pucBit,pdwCurPnt,pw,pc);

        if (nRet == -1)
            return 2;  // all data
        else if (nRet == 1)
            return(1);  //1 --eol

        if (*len > 63)
            a = *len;
        else
        {
            *len += a;
            return(0);    //0 --get len
        }
    }
}

//+++start+++ added by xxh for Fax Support MH, 2006.4.17
int MHFixData(PCHAR pSource, DWORD dwSourceLen, PCHAR pTarget, DWORD * pDataLen, int nLineLen)
{
    UCHAR ucBit, ucPreBit;
    DWORD dwByteCnt, dwSize;
    int  nRet, nPels, nlen, typea;
    int  nGetLen = 0;
    PCHAR pcStripBasePnt, pTrack, pcPreBase;
    int  nAdd0Len, nInLen;

	DWORD dwCurPnt=0;
	short w=0;
	short c=0;

    pcStripBasePnt  = pSource;
    pcPreBase  = pSource;
    pTrack   = pTarget;
    nAdd0Len  = 0;
    nGetLen   = 0;
    dwByteCnt  = dwSourceLen;
    nlen  = 0;

    ucBit  = 0;
    ucPreBit = 0;
    memset(pTrack, 0, 2);
    pTrack  += 2;
    *pTrack  = (char)0x80;
    pTrack++;

    while (1)
    {
        for (nPels = 0, typea = 0; nPels < 1728;)
        {
            nRet = f_get_pels(typea, &nlen, (PUCHAR)pcStripBasePnt, dwByteCnt, &dwSize, &ucBit,&dwCurPnt,&w,&c);

            if (nRet == 1)
            {
                break;
            }
            else if (nRet == 2)
            {
                break;
            }

            nPels += nlen;

            nlen = 0;
            typea = typea + 1;
            typea &= 1;
        }

        if (nRet == 2)
        {
            break;
        }

        if (nPels == 1728)
        {
            nInLen = pcStripBasePnt + dwSize - pcPreBase + 1;

            if (nInLen > 0)
            {
                memcpy(pTrack,  pcPreBase, nInLen);
                pTrack += nInLen;
                pcPreBase = pcStripBasePnt + dwSize + 1;
                ucBit = 0xFF;

                if (nLineLen > nInLen)
                {
                    nAdd0Len = nLineLen - nInLen;
                    memset(pTrack, 0, nAdd0Len);
                    pTrack += nAdd0Len;
                }

                memset(pTrack, 0, 2);

                pTrack += 2;

                *pTrack = (char)0x80;
                pTrack++;
            }
            else
            {
                break;
            }
        }
        else
        {
            //pcPreBase = pcStripBasePnt + dwSize;
        }
    }

    *pDataLen = pTrack - pTarget;

    return 1;
}

//+++end+++  added by xxh for Fax support MH, 2006.4.17

int FixFaxPageData(UCHAR *pBuf, PPAGEINFO pPageInfo)
{
    UCHAR *pPreEol, *pNextEol, *pcStripBasePnt;
    UCHAR   *pTempBuf, *pTrack, ucBit, ucPreBit;
    DWORD dwByteCnt, dwSize;
    int  nRet, nPels, nlen, typea;
    int  nEndEop, nDelLen, nGetLen;
    DWORD dwErrLen = 0; //added by xxh for RTN
	DWORD dwCurPnt=0;
	short w=0;
	short c=0;
    //pTempBuf = (UCHAR *) malloc(pPageInfo->dwDataLen + 10000); //masked by xxh for 10f Fax, 2005.7.12
    pTempBuf = (UCHAR *)GlobalAlloc(GMEM_FIXED, pPageInfo->dwDataLen + 10000); //added by xxh for 10f Fax, 2005.7.12

    if (pTempBuf == NULL)
        return -1;

    pTrack   = pTempBuf;

    nDelLen  = 0;

    pcStripBasePnt = pBuf;

    dwByteCnt  = pPageInfo->dwDataLen;

    pPreEol   = pcStripBasePnt;

    memcpy(pTempBuf, pcStripBasePnt, dwByteCnt);

    f_get_eol(pcStripBasePnt, dwByteCnt, &pPreEol, &ucBit,&dwCurPnt, &w,&c); //得到第一个eol部分

    memset(pcStripBasePnt, 0, pPreEol - pcStripBasePnt); //设置 0

    memset(pTempBuf, 0, 2);

    pTrack  += 2;

    nGetLen  = 2;

    nDelLen = pPreEol - pcStripBasePnt - 2;

    nEndEop  = 0;

    ucBit  = 0;

    ucPreBit = 0;

    while (1)
    {
        for (nPels = 0, typea = 0; nPels < 1728;)
        {
            nRet = f_get_pels(typea, &nlen, pcStripBasePnt, dwByteCnt, &dwSize, &ucBit,&dwCurPnt,&w,&c);

            if (nRet == 1)
            {
                nEndEop = 1; //eol
                break;
            }
            else if (nRet == 2)
            {
                nEndEop = 2;  // all data
                break;
            }

            nPels += nlen;

            nlen = 0;
            typea = typea + 1;
            typea &= 1;
        }

        if (nEndEop == 2)
        {
            nDelLen = pcStripBasePnt + dwByteCnt - pPreEol;
            break;
        }

        if (nPels == 1728)
        {
            if (pcStripBasePnt + dwSize - pPreEol > 0)
            {
                memcpy(pTrack, pPreEol, pcStripBasePnt + dwSize - pPreEol);
                pTrack += pcStripBasePnt + dwSize - pPreEol;
                nGetLen += pcStripBasePnt + dwSize - pPreEol;
                pPreEol += pcStripBasePnt + dwSize - pPreEol;
                ucPreBit = 0xFF;
                ucPreBit = ucPreBit >> ucBit;
                *pTrack = *pTrack & ucPreBit;
                nEndEop = f_get_eol(pcStripBasePnt, dwByteCnt, &pNextEol, &ucBit,&dwCurPnt,&w,&c);  //得到下一个eol的指针
                ucPreBit = ucBit;

                if (nEndEop == -1 || pNextEol <= pPreEol)
                {
                    nDelLen = pcStripBasePnt + dwByteCnt - pPreEol;
                    break;
                }

                memset(pPreEol + 1, 0, pNextEol - pPreEol - 1);

                memcpy(pTrack, pPreEol, pNextEol - pPreEol);
                pTrack += pNextEol - pPreEol;
                nGetLen += pNextEol - pPreEol;

            }
            else
            {
                nDelLen = pcStripBasePnt + dwByteCnt - pPreEol;
                break;
            }
        }
        else
        {
            nEndEop =  f_get_eol(pcStripBasePnt, dwByteCnt, &pNextEol, &ucBit,&dwCurPnt,&w,&c);  //得到下一个eol的指针

            if (nEndEop == -1 || pNextEol <= pPreEol)
            {
                nDelLen = pcStripBasePnt + dwByteCnt - pPreEol;
                break;
            }

            memset(pPreEol , 0, pNextEol - pPreEol);

            memcpy(pTrack, pPreEol, pNextEol - pPreEol);
            pTrack += pNextEol - pPreEol;
            nGetLen += pNextEol - pPreEol;
            dwErrLen += pNextEol - pPreEol; //added by xxh for RTN
        }

        if (pNextEol <= pPreEol)
        {
            nDelLen = pcStripBasePnt + dwByteCnt - pPreEol;
            break;
        }

        pPreEol = pNextEol;
    }

    //+++start+++ added by xxh for RTN
    if (((dwByteCnt * Cfg.nFlowPercentForRTN / 100) + 100) < dwErrLen) nRet = 0;
    else       nRet = 1;

    //+++end+++  added by xxh for RTN
    dwByteCnt = nGetLen;

    memcpy(pBuf, pTempBuf, dwByteCnt);

    pPageInfo->dwDataLen = dwByteCnt;

    //free(pTempBuf); //masked by xxh for 10f Fax, 2005.7.12
    pTempBuf = (UCHAR *)GlobalFree((HGLOBAL)pTempBuf); //added by xxh for 10f Fax, 2005.7.12

    //return 1;  //masked by xxh for RTN
    return nRet; //added by xxh for RTN
}

//+++end+++  added by xxh for xp fax, 2004.5.31


//+++start+++ added by xxh for support ECM, 2006.11.29
void EcmAnalyzePPR(PFAX_OP pFaxOp) //计算ECM重发的起始帧号
{
    PUCHAR  p;
    int  i, j, nLen, n;
    UCHAR ucFlag;
    memset(pFaxOp->EcmTab.ucErrFrameNO, 0, 256);
    pFaxOp->EcmTab.nErrFrame = 0;
    ucFlag = 1;
    p = pFaxOp->msg.hmsg.data;
    nLen = 32; //pFaxOp->msg.hmsg.len - 5;

    for (i = 0; i < nLen;  i++, p++)
    {
        if (*p != 0)
        {
            ucFlag = 1;

            for (j = 0; j < 8; j++)
            {
                n = i * 8 + j;
                //if(n >= pFaxOp->EcmTab.nFrameNO) break;

                if (n >= pFaxOp->EcmTab.nRSMaxFrame) break;

                if ((*p & ucFlag))
                {
                    pFaxOp->EcmTab.ucErrFrameNO[n] = 1;
                    pFaxOp->EcmTab.nErrFrame++;
                }

                ucFlag = ucFlag << 1;

            }
        }
    }

}


//+++end+++  added by xxh for support ECM, 2006.11.29


//+++start+++ added by xxh for finish flag
int EcmFinishRxPage(PFAX_OP pFaxOp)
{
    HANDLE  hFile;
    PUCHAR  DataBuf;
    PPAGEINFO pPageInfo;
    int   nLen, l, nFlag;
    int   nStartFrame = -1;
    DWORD  dw;
    PFAX_ECM  pFaxEcm  = &pFaxOp->EcmTab;  //Ecm数据结构
    PECM_RCVDATA pEcmRcv  = &pFaxOp->EcmRcv;
    hFile  = pFaxOp->fax_handle;
    pPageInfo = pFaxOp->PageInfo;

    if (pFaxOp->pagelen < 10)  //文件中的数据长度明显不够，数据处理失败
    {
        l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);
        return 0; //要求重新发送
    }

    DataBuf = (unsigned char*)GlobalAlloc(GMEM_FIXED, pFaxOp->pagelen);

    if (DataBuf == NULL)
    {
        return -1;
    }

    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);

    ReadFile(hFile, DataBuf, pFaxOp->pagelen, &dw, NULL);
    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT); //把文件索引回到Tag后

	//+++start+++ added by netwolf for v.34,2010.11.05
	if(pFaxOp->ucFaxType == 1)
		//AnalyzeV34PageData(DataBuf, pFaxOp->pagelen,&pPageInfo[pFaxOp->byPageNum]); 
		pPageInfo[pFaxOp->byPageNum].dwDataLen = pFaxOp->pagelen;
	else
	//+++ end +++ added by netwolf for v.34,2010.11.05
		AnalyzePageData(DataBuf, pFaxOp->pagelen, &pPageInfo[pFaxOp->byPageNum]); //xuxyaoxuxyao
    nLen = (int)pPageInfo[pFaxOp->byPageNum].dwDataLen;  //取到有效数据

    nLen = AnalyzeEcmCode(pFaxOp, (PUCHAR)DataBuf, nLen, &nStartFrame, &nFlag); //数据Ecm解码处理，放入缓存DataBuf
    pPageInfo[pFaxOp->byPageNum].dwDataLen = nLen;

    DataBuf = (PUCHAR)GlobalFree((HGLOBAL)DataBuf);
    DataBuf = NULL;
    pEcmRcv->ucRcvFrame = (UCHAR)pEcmRcv->nActRcvFrame;
    WriteEcmToFile(pFaxOp);
    return 1; //ok
}

//+++end+++  added by xxh for finish flag

//+++start+++ added by xxh for support Ecm, 2009.1.29
int WriteEcmToFile(PFAX_OP pFaxOp)
{
    HANDLE  hFile;
    PUCHAR  DataBuf, pT;
    PPAGEINFO pPageInfo;
    int   l;
    int   nStartFrame = -1;
    DWORD  dw, dwAddr;
    PFAX_ECM  pFaxEcm  = &pFaxOp->EcmTab;  //Ecm数据结构
    PECM_RSDATA  pEcmRSData;
    PECM_RCVDATA pEcmRcv  = &pFaxOp->EcmRcv;
    hFile  = pFaxOp->fax_handle;
    pPageInfo = pFaxOp->PageInfo;

    if (!pFaxOp->ucTagReady)
    {
        pFaxOp->ucTagReady = 1; //表示Tag已经ok
        InitFaxFileTag(pFaxOp); //初始化Tag
    }

	//DbgPrint("Code M = %d", pFaxOp->n2Dimensional);
    pEcmRSData = pFaxEcm->pRSEcm;

	if(pFaxOp->EcmTab.ucPartialFlag == For_Page && pPageInfo[pFaxOp->byPageNum].dwNextLen
		/*&& pFaxOp->n2Dimensional == MMR_CODE*/ //marsked by netwolf for MH 多块传输块间数据出错，2010.11.29
		)
 	{
		dw = pFaxEcm->nEcmPackSize * pEcmRcv->ucRcvFrame + 500 + pPageInfo[pFaxOp->byPageNum].dwNextLen;
		DataBuf = (PUCHAR)GlobalAlloc(GMEM_FIXED, dw);
		if (DataBuf == NULL) return 0;
		l = (int)pPageInfo[pFaxOp->byPageNum].dwNextLen;
		SetFilePointer(hFile, -l, NULL, FILE_CURRENT);
		ReadFile(hFile, DataBuf, l, &dw, NULL);
		l = SetFilePointer(hFile, -l, NULL, FILE_CURRENT);
		pT = DataBuf + dw;
		for (l = 0; l <= pEcmRcv->ucRcvFrame; l++)
		{
			memcpy(pT, pEcmRSData->pReSend, pEcmRSData->nDataLen);
			pT += pEcmRSData->nDataLen;
			pEcmRSData++;
		}
		
		pPageInfo[pFaxOp->byPageNum].dwDataLen = pT - DataBuf;
		pPageInfo[pFaxOp->byPageNum].dwNextLen = 0;
		pPageInfo[pFaxOp->byPageNum].dwNextRow = 0;
	}
	else
	{
		dw = pFaxEcm->nEcmPackSize * pEcmRcv->ucRcvFrame + 500;
		
		DataBuf = (PUCHAR)GlobalAlloc(GMEM_FIXED, dw);
		if (DataBuf == NULL) return 0;
		
		pT = DataBuf;
		
		for (l = 0; l <= pEcmRcv->ucRcvFrame; l++)
		{
			memcpy(pT, pEcmRSData->pReSend, pEcmRSData->nDataLen);
			pT += pEcmRSData->nDataLen;
			pEcmRSData++;
		}
		
		pPageInfo[pFaxOp->byPageNum].dwDataLen = pT - DataBuf;
 	}
    //FixFaxPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]);
    //AnalyzePageDataRow(DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen, &pPageInfo[pFaxOp->byPageNum]); //added by xxh for 驱除页面下面的黑线, 2005.11.21
//	DbgPrint("2d code %d", pFaxOp->n2Dimensional);
	switch(pFaxOp->n2Dimensional)	//这里需要计算tif各个编码的行数，以及保证数据的正确性，防止图形显示不正常
	{
	case MH_CODE:
		FixFaxPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]);	//正确把本函数合并到下面的函数里，节约CPU //marsked by netwolf for MH 多块传输块间数据出错，2010.11.29
		if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
			Analyze2DPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]);
		break;
	case MR_CODE:
		if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
			Analyze2DPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]);
		break;
	case MMR_CODE:
		//说明有上次页面数据
		if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
			AnalyzeG4PageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]);
		break;
	}    

	if(Cfg.nV34OutputG3 == 2 && pFaxOp->ucFaxType == 1 && pFaxOp->EcmTab.ucPartialFlag == For_Page
		&&(pFaxOp->n2Dimensional == MMR_CODE || pFaxOp->n2Dimensional == MR_CODE))
	{	//需要转换MMR-->MH 为了兼容老客户
		dw = TiffConvert(&DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen, pFaxOp->n2Dimensional, MH_CODE, pFaxOp->is_fine, pFaxOp->wB4Flag);
		if(dw != 0)
			pPageInfo[pFaxOp->byPageNum].dwDataLen = dw;
		pPageInfo[pFaxOp->byPageNum].wCompress = 3; //这个先放在这里
		pPageInfo[pFaxOp->byPageNum].wT4Option = 4;
	}
	
	WriteFile(hFile, DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen, &dw, NULL);
    //_lwrite(hFile,(const char *)DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen);
    DataBuf = (unsigned char *)GlobalFree(DataBuf);
    dwAddr = SetFilePointer(hFile, 0, NULL, FILE_CURRENT);

    pPageInfo[pFaxOp->byPageNum].dwDataLen += pPageInfo[pFaxOp->byPageNum].dwNextLen;
    pPageInfo[pFaxOp->byPageNum].dwRowNum += pPageInfo[pFaxOp->byPageNum].dwNextRow;
    pPageInfo[pFaxOp->byPageNum].dwNextLen = pPageInfo[pFaxOp->byPageNum].dwDataLen;
    pPageInfo[pFaxOp->byPageNum].dwNextRow = pPageInfo[pFaxOp->byPageNum].dwRowNum;

    UpdateFaxFileTag(pFaxOp); //每次刷新Tag，确保tif能看到收到的数据
    SetFilePointer(hFile, dwAddr, NULL, FILE_BEGIN);
	
    if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
    {
//		DbgPrint("Finish Rcv File");
        //pFaxOp->byPageNum++; //masked by xxh for finish flag
        AddRcvPageNO(pFaxOp);
        pFaxOp->ucTagReady = 0;
    }

    return 1;
}
int EcmRxG3G4Page(PFAX_OP pFaxOp)
{
    HANDLE  hFile;
    PUCHAR  DataBuf;
    PPAGEINFO pPageInfo;
    int   nLen, l, nFlag;
    int   nStartFrame = -1;
    DWORD  dw;
    PFAX_ECM  pFaxEcm  = &pFaxOp->EcmTab;  //Ecm数据结构
    PECM_RCVDATA pEcmRcv  = &pFaxOp->EcmRcv;
    hFile  = pFaxOp->fax_handle;
    pPageInfo = pFaxOp->PageInfo;

    if (pFaxOp->pagelen < 50)  //文件中的数据长度明显不够，数据处理失败
    {
        l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);
        if (pFaxOp->EcmRcv.ucReRcvTimes == 0 && pFaxOp->EcmRcv.ucRcvFrame == 0)
            pFaxOp->EcmRcv.ucRcvFrame = pFaxOp->msg.hmsg.data[3];
		pFaxOp->nPageRcvOk = Page_Rcv_Error;//added by xxh for T6
        return 0; //要求重新发送
    }
//	DbgPrint("Rcv GetSize %d", pFaxOp->pagelen);
    DataBuf = (unsigned char*)GlobalAlloc(GMEM_FIXED, pFaxOp->pagelen);

    if (DataBuf == NULL)
    {
        return -1;
    }
    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);
    ReadFile(hFile, DataBuf, pFaxOp->pagelen, &dw, NULL);
    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT); //把文件索引回到Tag后
	//+++start+++ added by netwolf for v.34,2010.11.05
	if(pFaxOp->ucFaxType == 1)
		//AnalyzeV34PageData(DataBuf, pFaxOp->pagelen,&pPageInfo[pFaxOp->byPageNum]);//为什么不用AnalyzePageData，多了10 03的处理，没仔细验证，不敢动
		pPageInfo[pFaxOp->byPageNum].dwDataLen = pFaxOp->pagelen;
	else
	//+++ end +++ added by netwolf for v.34,2010.11.05
		AnalyzePageData(DataBuf, pFaxOp->pagelen, &pPageInfo[pFaxOp->byPageNum]); //xuxyaoxuxyao
    nLen = (int)pPageInfo[pFaxOp->byPageNum].dwDataLen;  //取到有效数据
    //==================================================================================================================
    //sprintf(sz, "EcmRx%d.bin", mm++);
    //hHandle = CreateFile(sz, GENERIC_WRITE, FILE_SHARE_READ|FILE_SHARE_WRITE, NULL, OPEN_ALWAYS, 0, NULL);
    //WriteFile(hHandle, DataBuf, nLen, &dwWrite, NULL);
    //CloseHandle(hHandle);
    //===================================================================================================================

    //if(pFaxEcm->pRSEcm == NULL)
    //{
    // AllocMemForRSEcm(pFaxEcm, 256, pFaxEcm->nEcmPackSize); //为ECM接收准备256帧空间
    //}
    //+++start+++ added by xxh for support ECM, 2006.12.29
    nLen = AnalyzeEcmCode(pFaxOp, (PUCHAR)DataBuf, nLen, &nStartFrame, &nFlag); //数据Ecm解码处理，放入缓存DataBuf
    pPageInfo[pFaxOp->byPageNum].dwDataLen = nLen;

    DataBuf = (PUCHAR)GlobalFree((HGLOBAL)DataBuf);
    DataBuf = NULL;

    nFlag = AnalyzeEcmRcvPage(pFaxOp);

    if (nFlag) //接收数据校验成功
    {
        WriteEcmToFile(pFaxOp);
        //ReleaseRSEcm(pFaxEcm, 256);
        pFaxOp->nPageRcvOk = Page_Rcv_Ok;//added by xxh for t6
        return 1; //ok
    }
    else
    {
		pFaxOp->nPageRcvOk = Page_Rcv_Error;
        return 0;
    }
    pFaxOp->nPageRcvOk = Page_Rcv_Ok;//added by xxh for t6
    return 1;
}

//add by mjb 2002.11.13 support_tiff
//void RxPageEndProcess(PFAX_OP pFaxOp) //masked by xxh for RTN
int RxG31DPage(PFAX_OP pFaxOp) //added by xxh for RTN
{
    HANDLE   hFile;
    unsigned char *DataBuf;
    PPAGEINFO  pPageInfo;
    //int    nLen;
    LONG   l;
    int    nStartFrame = -1;
    //HAR   ucFlag;
    DWORD   dw;
    BOOL   bRet;
    int    nRet = 1; //added by xxh for RTN

    hFile = pFaxOp->fax_handle;
    pPageInfo = pFaxOp->PageInfo;
	pFaxOp->nPageRcvOk = Page_Rcv_Ok;
    if (pFaxOp->pagelen < 10)
    {
        l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT); //added by xxh for Ganada Fax, 2008.2.18
		pFaxOp->nPageRcvOk = Page_Rcv_Error;
		return 0;
    }

    //DataBuf = (unsigned char*)malloc(pFaxOp->pagelen); //111
    DataBuf = (unsigned char*)GlobalAlloc(GMEM_FIXED, pFaxOp->pagelen);

    if (DataBuf == NULL) return -1;

    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);

    //l = _llseek(hFile, -pFaxOp->pagelen, SEEK_END);
    bRet = ReadFile(hFile, DataBuf, pFaxOp->pagelen, &dw, NULL);

    //l = _lread(hFile, DataBuf, pFaxOp->pagelen);
    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);

    //InitFaxFileTag(pFaxOp); //masked by xxh for RTN

    //l = _llseek(hFile, -pFaxOp->pagelen, SEEK_END);
    AnalyzePageData(DataBuf, pFaxOp->pagelen, &pPageInfo[pFaxOp->byPageNum]);

    //+++start+++ added by xxh for support ECM, 2006.12.29
    //nLen = (int)pPageInfo[pFaxOp->byPageNum].dwDataLen;

    //+++end+++  added by xxh for support ECM, 2006.12.29
    //+++start+++ added by xxh for RTN
    if (!FixFaxPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]))
    {
        nRet = 0;
		pFaxOp->nPageRcvOk = Page_Rcv_Error;
        if (!Cfg.nFlowKpPageForRTN) //此页不保留
        {
            pFaxOp->PageInfo[pFaxOp->byPageNum].dwFinishFlag = 0;
            pFaxOp->PageInfo[pFaxOp->byPageNum].dwStartFlag  = 0;

            if (DataBuf != NULL)  DataBuf = (unsigned char *)GlobalFree(DataBuf);
			pFaxOp->nPageRcvOk = Page_Rcv_Error;
            return 0; //数据出错率过大
        }
    }
	
    InitFaxFileTag(pFaxOp);

    //+++end+++  added by xxh for RTN

    Analyze1DPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]); //added by xxh for 驱除页面下面的黑线, 2005.11.21
    //_llseek(hFile, -pFaxOp->pagelen, SEEK_END);

    WriteFile(hFile, DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen, &dw, NULL);
    //_lwrite(hFile,(const char *)DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen);
    dw = SetFilePointer(hFile, 0, NULL, FILE_CURRENT);
    UpdateFaxFileTag(pFaxOp);
    SetFilePointer(hFile, dw, NULL, FILE_BEGIN);
    //pFaxOp->byPageNum++; //masked by xxh for finish flag
    AddRcvPageNO(pFaxOp); //added by xxh for finish flag

    if (DataBuf != NULL)  DataBuf = (unsigned char *)GlobalFree(DataBuf);

    //free( DataBuf );//111
    //return;  //masked by xxh for RTN
    return nRet; //added by xxh for RTN
}


int RxG32DPage(PFAX_OP pFaxOp) //added by xxh for RTN
{
    HANDLE   hFile;
    unsigned char *DataBuf;
    PPAGEINFO  pPageInfo;
    int    nLen;
    long   l;
    int    nStartFrame = -1;
    //HAR   ucFlag;
    DWORD   dw;
    BOOL   bRet;
    int    nRet = 1; //added by xxh for RTN

    hFile = pFaxOp->fax_handle;
    pPageInfo = pFaxOp->PageInfo;
	pFaxOp->nPageRcvOk = Page_Rcv_Ok;
    if (pFaxOp->pagelen < 10)
    {
        l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT); //added by xxh for Ganada Fax, 2008.2.18
		pFaxOp->nPageRcvOk = Page_Rcv_Error;
		return 0;
    }

    //DataBuf = (unsigned char*)malloc(pFaxOp->pagelen); //111
    DataBuf = (unsigned char*)GlobalAlloc(GMEM_FIXED, pFaxOp->pagelen);

    if (DataBuf == NULL) return -1;

    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);

    //l = _llseek(hFile, -pFaxOp->pagelen, SEEK_END);
    bRet = ReadFile(hFile, DataBuf, pFaxOp->pagelen, &dw, NULL);

    //l = _lread(hFile, DataBuf, pFaxOp->pagelen);
    l = SetFilePointer(hFile, -pFaxOp->pagelen, NULL, FILE_CURRENT);

    //InitFaxFileTag(pFaxOp); //masked by xxh for RTN

    //l = _llseek(hFile, -pFaxOp->pagelen, SEEK_END);
    AnalyzePageData(DataBuf, pFaxOp->pagelen, &pPageInfo[pFaxOp->byPageNum]);

    //+++start+++ added by xxh for support ECM, 2006.12.29
    nLen = (int)pPageInfo[pFaxOp->byPageNum].dwDataLen;

    //+++end+++  added by xxh for support ECM, 2006.12.29
    //+++start+++ added by xxh for RTN
    if (!FixFaxPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]))
    {
        nRet = 0;
		pFaxOp->nPageRcvOk = Page_Rcv_Error;
        if (!Cfg.nFlowKpPageForRTN) //此页不保留
        {
            pFaxOp->PageInfo[pFaxOp->byPageNum].dwFinishFlag = 0;
            pFaxOp->PageInfo[pFaxOp->byPageNum].dwStartFlag  = 0;

            if (DataBuf != NULL)  DataBuf = (unsigned char *)GlobalFree(DataBuf);
			pFaxOp->nPageRcvOk = Page_Rcv_Error;
            return 0; //数据出错率过大
        }
    }

    InitFaxFileTag(pFaxOp);

    //+++end+++  added by xxh for RTN

    Analyze2DPageData(DataBuf, &pPageInfo[pFaxOp->byPageNum]); //added by xxh for 驱除页面下面的黑线, 2005.11.21
    //_llseek(hFile, -pFaxOp->pagelen, SEEK_END);

    WriteFile(hFile, DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen, &dw, NULL);
    //_lwrite(hFile,(const char *)DataBuf, pPageInfo[pFaxOp->byPageNum].dwDataLen);
    dw = SetFilePointer(hFile, 0, NULL, FILE_CURRENT);
    UpdateFaxFileTag(pFaxOp);
    SetFilePointer(hFile, dw, NULL, FILE_BEGIN);
    //pFaxOp->byPageNum++; //masked by xxh for finish flag
    AddRcvPageNO(pFaxOp); //added by xxh for finish flag

    if (DataBuf != NULL)  DataBuf = (unsigned char *)GlobalFree(DataBuf);

    //free( DataBuf );//111
    //return;  //masked by xxh for RTN
    return nRet; //added by xxh for RTN
}

//add by mjb  2002.11.13 support_tiff
void RxFaxEndProcess(PFAX_OP pFaxOp)
{
    //HANDLE hFile;
    //RD i;
    //ORD dwTemp;
    PPAGEINFO pPageInfo;

    if (pFaxOp->fax_handle == INVALID_HANDLE_VALUE) return;

    //+++start+++ added by xxh for finish flag
    pPageInfo = pFaxOp->PageInfo;

    if (!pPageInfo[pFaxOp->byPageNum].dwFinishFlag
            && pPageInfo[pFaxOp->byPageNum].dwStartFlag
            && pFaxOp->pagelen)
    {
        if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
        {
            EcmFinishRxPage(pFaxOp);
        }
        else
        {
            RxG31DPage(pFaxOp);
        }
    }

    //+++end+++  added by xxh for finish flag

    //soft-fax 2002.08.14
    FlushFileBuffers(pFaxOp->fax_handle);   //added by xxh for 10 copy tif, 2004.12.8

    if (pFaxOp->fax_handle != INVALID_HANDLE_VALUE)
    {
        //+++start+++ added by xxh for delete file, 2004.4.3
        if (GetFileSize(pFaxOp->fax_handle, NULL) < 1000)
            pFaxOp->bDeleteFile = 1;
        else
            pFaxOp->bDeleteFile = 0;

        //+++end+++  added by xxh for delete file, 2004.4.3
        CloseHandle(pFaxOp->fax_handle);

        pFaxOp->fax_handle = INVALID_HANDLE_VALUE;
    }

    //+++end+++added by xxh for 文件句柄, 2003.7.17
}

//+++start+++ added by xxh for SC-1435
void PrepareTxFaxPage(PFAX_OP pFaxOp)
{
    char * szBuf;
    DWORD dw;
    BOOL bFlag;

    pFaxOp->ImagTag.dwImagSize = pFaxOp->pagelen;
    szBuf = (PCHAR)GlobalAlloc(GMEM_FIXED,  pFaxOp->pagelen);

    if (szBuf == NULL)
    {
        pFaxOp->pagelen = 0;
        return;
    }

    bFlag = ReadFile(pFaxOp->fax_handle, szBuf, pFaxOp->pagelen, &dw, NULL);

    if (!bFlag)
    {
        pFaxOp->pagelen = 0;
        return;
    }

    pFaxOp->ImagTag.pvImagBuf = (PVOID)szBuf;
}

//+++end+++ added by xxh for SC-1435
//add by mjb 2002.11.13 support_tiff
int PrepareTifTxPage(PFAX_OP pFaxOp)
{
    int  nRet;
    HANDLE hFile;
    WORD i, wDirEntryNum;
    IFDENTRY ifdEntry;
    PIMAGTAG pImagTag;
    LONG l;
    BOOL bRet;
    DWORD dw;
	int nSrcType;
    hFile  = pFaxOp->fax_handle;
    pImagTag = &pFaxOp->ImagTag;

    l = SetFilePointer(hFile, pImagTag->dwIfdOff, NULL, FILE_BEGIN);
    bRet = ReadFile(hFile, &wDirEntryNum, sizeof(WORD), &dw, NULL);
    
    if (pImagTag->bEndian == BIG_ENDIAN) wDirEntryNum = btol(wDirEntryNum);

    pImagTag->wFillOrder = 1; //默认为1

    for (i = 0; i < wDirEntryNum; i++) //directory entry
    {
        // proceed every directory entry
        bRet = ReadFile(hFile, &ifdEntry, sizeof(IFDENTRY), &dw, NULL);
        nRet = analyzeDirectoryEntry(hFile, &ifdEntry, pImagTag);
        if (nRet == 0)
		{
#ifdef _DEBUG
			OutputDebugString("****occur error!****");
#endif
			//+++start+++ added by netwolf for 容错,2010.09.09
			pFaxOp->FaxStat = S_FAX_Reset;
			pFaxOp->nFaxEndReason = Fax_End_Page_Error;
			pFaxOp->bFaxToPhone=1;
			return -1;
			//+++ end +++ added by netwolf for 容错,2010.09.09
		}

    }
	
	//+++start+++ added by netwolf for 容错，2011.07.29
    //获取本页数据的总字节数
	if(pImagTag->dwStripNum <= 0
		|| pImagTag->cStripByteCnttype == 2 && (pImagTag->pwStripByteCnt == NULL || pImagTag->pwStripOff == NULL)
		|| pImagTag->cStripByteCnttype == 4 && (pImagTag->pdwStripByteCnt == NULL || pImagTag->pdwStripOff == NULL)
		)
	{
		OutputDebugString("****occur error!****");
		pFaxOp->bFaxToPhone = 1;
		pFaxOp->nFaxEndReason = Fax_End_Page_Error;		
		return -1;
	}
	//+++ end +++ added by netwolf for 容错，2011.07.29
	
    pImagTag->dwProIdfOff		= pImagTag->dwnextReadAddr; //保留上页数据的地址
    pImagTag->dwnextReadAddr	= _TELL(hFile); //11111
    //pImagTag->wFaxMaxSpeed		= Cfg.nFaxMaxSpeed;//added by xxh for 扫描速度, 2003.8.25 //masked by xxj for MN-556 通道速度分开设置 2012.09.18
	pImagTag->wFaxMaxSpeed		= pFaxOp->nFaxMaxSpeedPerCh; //added by xxj for MN-556 通道速度分开设置 2012.09.18


    //pImagTag->wCompress = 2;  //added by xxh for Fax Support MH, 2006.4.17
    //+++start+++ added by xxh for support ECM, 2006.11.23

//	DbgPrint("Ecm %d 2d %d wCompress %d T4 %d  B4Flag %d", 
//		pFaxOp->EcmTab.bEcmConnect, pFaxOp->n2Dimensional, pImagTag->wCompress, pImagTag->wT4Option, pImagTag->wB4Flag);

	if(pImagTag->wCompress == 3 && pImagTag->wT4Option == 4)
		nSrcType = MH_CODE;
	else if(pImagTag->wCompress == 2)
		nSrcType = MH2_CODE;
	else if(pImagTag->wCompress == 3 && pImagTag->wT4Option == 0)
		nSrcType = MH0_CODE;
	else if(pImagTag->wCompress == 3 && pImagTag->wT4Option == 1)
		nSrcType = MR0_CODE;
	else if(pImagTag->wCompress == 3 && pImagTag->wT4Option == 5)
		nSrcType = MR_CODE;
	else if(pImagTag->wCompress == 4)
		nSrcType = MMR_CODE;
	else if(pImagTag->wCompress == 3) //有可能tif没有option参数
		nSrcType = MH_CODE;

    if (pFaxOp->EcmTab.bEcmConnect && pFaxOp->EcmTab.bEcmOp)
    {
//        nRet = EcmCombine(hFile, pFaxOp); //本函数只能实现老的模式的转换

		//+++start+++ changed by netwolf for 统一内存大小,2010.12.02
#ifndef CODEC_WITH_BLOCKS
		EcmConvertTif(pFaxOp,nSrcType,pFaxOp->n2Dimensional);
#else
		EcmPreparData(pFaxOp,nSrcType,pFaxOp->n2Dimensional);
#endif
		//+++ end +++ changed by netwolf for 统一内存大小,2010.12.02
    }

    //+++end+++  added by xxh for support ECM, 2006.11.23
    else	//这里也需要相应处理，在数据流模式下，只支持MH、MR编码
    {

     //   if (pImagTag->wCompress == 2) nRet = MHCombine(hFile, pImagTag); //added by xxh for Fax Support MH, 2006.4.17 //nRet = //changed by netwolf for 容错,2010.09.09
     //   else       nRet = combine(hFile, pImagTag); //nRet = //changed by netwolf for 容错,2010.09.0
      	combine(pFaxOp, nSrcType,pFaxOp->n2Dimensional);
    }

    pImagTag->pcImagPnt = (PCHAR)pImagTag->pvImagBuf;

    pFaxOp->pagelen = pImagTag->dwImagSize;

	//+++start+++ added by netwolf for 容错,2010.09.09
	if(!nRet || !pImagTag->pvImagBuf)
	{
		pFaxOp->FaxStat = S_FAX_Reset;
		pFaxOp->nFaxEndReason = Fax_End_Page_Error;
		pFaxOp->bFaxToPhone=1;
	}
	//+++ end +++ added by netwolf for 容错,2010.09.09
    return 0;
}

//+++start+++ added by netwolf for v.34,2010.05.20

void ReceiveFax_V34(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    int stat;
	//+++start+++ added by netwolf for v34 调试用，等成型后这里需要删除，2010.05.20
	//方便获取当前状态
//	static int nState[16] = {0}, nSubState[16] = {0};
//	if(nState[pCh->nBCh] != pFaxOp->FaxStat || nSubState[pCh->nBCh] != pFaxOp->SubStat)
//	{
//		FaxPrintf("ch %d,FaxStat %d,SubStat %d",pCh->nBCh,pFaxOp->FaxStat,pFaxOp->SubStat);
//		nState[pCh->nBCh] = pFaxOp->FaxStat;
//		nSubState[pCh->nBCh] = pFaxOp->SubStat;
//  	}
	//+++ end +++ added by netwolf for v34 调试用，等成型后这里需要删除，2010.05.20
    switch (pFaxOp->FaxStat)
    {
    case S_FAX_Wait:                break;
	case S_FAX_Init:	//初始化DCE，写ATA开启接收功能
		if ((stat = Init_modem_rcv_v34(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;	

	case S_FAX_V34_PhaseV8:	//V8训练，这里主要是DSP处理，上层只接收处理数据，没有操作命令
		if ((stat = Fax_V34_PhaseV8(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

	case S_FAX_PhaseB:	//发送CSI & DIS
		if ((stat = Fax_V34_Send_DIS(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_RcvDCS://rcv DCS TSI NSS
        if ((stat = Fax_V34_Rcv_DCS(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_SendCFR://发送CFR，报文前向证实消息.CFR & MCF的发送一定要注意时机
		 if ((stat = Fax_V34_SendCfr(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_PhaseC: //enter data mode
		  if ((stat = Fax_V34_RcvPage(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_NextPage://接收下一份文档
        if ((stat = Fax_V34_Rcv_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_AllSent://发送MCF等消息
        if ((stat = Fax_V34_Send_MCF(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;

    case S_FAX_SendPPR:
        if ((stat = Fax_V34_Send_PPR(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;

	//在 V.34  ECM协议中不能使用 CTR/CTC帧，而要使用 EOR/ERR或 DCN信号   
	//case S_FAX_CTC_CTR: break;

    case S_FAX_EOR_ERR:
        if ((stat = Fax_V34_Send_ERR(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;
		
    case S_FAX_Reset: //reset modem
        if ((stat = Reset_Modem(pCh)) != S_FAX_ROUND) next_stat(pCh, stat);  break;
    }
}

void SendFax_V34(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    int stat;
	//+++start+++ added by netwolf for v34 调试用，等成型后这里需要删除，2010.05.20
	//方便获取当前状态
//	static int nSndState[16] = {0}, nSndSubState[16] = {0};
//	if(nSndState[pCh->nBCh] != pFaxOp->FaxStat || nSndSubState[pCh->nBCh] != pFaxOp->SubStat)
//	{
//		FaxPrintf("ch %d,FaxStat %d,SubStat %d",pCh->nBCh,pFaxOp->FaxStat,pFaxOp->SubStat);
//		nSndState[pCh->nBCh] = pFaxOp->FaxStat;
//		nSndSubState[pCh->nBCh] = pFaxOp->SubStat;
//  	}
	//+++ end +++ added by netwolf for v34 调试用，等成型后这里需要删除，2010.05.20
    switch (pFaxOp->FaxStat)
    {
    case S_FAX_Wait:                break;
    case S_FAX_Init: //init modem  & get connect
        if ((stat = Init_Modem_Send_V34(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

	case S_FAX_V34_PhaseV8:
		if ((stat = Fax_V34_PhaseV8(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat);  break;
		
    case S_FAX_PhaseB: //recieve NSF CSI DIS
        if ((stat = Fax_V34_Rcv_DIS(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_SendDCS://send TSI DCS
        if ((stat = Fax_V34_Send_DCS(pCh)) != S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_PhaseC: //enter data mode
        if ((stat = Fax_V34_PhaseC(pCh)) !=  S_FAX_ROUND)   next_stat(pCh, stat); break;

    case S_FAX_NextPage://send MPS
        if ((stat = Fax_V34_Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_AllSent://send EOP
        if ((stat = Fax_V34_Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_SendPPS: //send PPS
        if ((stat = Fax_V34_Send_PPS(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

    case S_FAX_RepeatECMPage:
        if ((stat = Fax_V34_RepeatData(pCh)) !=  S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_EOR_ERR:
        if ((stat = Fax_V34_Send_EOR(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

    case S_FAX_RNR_RR:
        if ((stat = Fax_V34_Send_RR(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;

    case S_FAX_PhaseE://send DCN
        if ((stat = Fax_V34_Send_MPS_FAX_EOP_DCN(pCh)) != S_FAX_ROUND) next_stat(pCh, stat); break;

    case S_FAX_Reset: //reset modem
        if ((stat = Reset_Modem(pCh)) != S_FAX_ROUND)  next_stat(pCh, stat); break;
    }
}
//+++start+++ for receive v34
int Init_modem_rcv_v34(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
	//DWORD dwReset;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
	DWORD dwReset;
    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
		//相关变量的初始化和发送ATE0
		//ATE0: 关闭DCE的消息反馈功能，否则写什么它回什么，很麻烦。
        HwClearTxBuf(pCh->nBId, pCh->nBCh); //清理传真数据传输管道
        HwClearRxBuf(pCh->nBId, pCh->nBCh); //清理传真数据传输管道
        Display_Msg(pFaxOp, 1);    // show message

        pFaxOp->EcmTab.bEcmOp = 1;
        pFaxOp->EcmTab.bEcmConnect = TRUE; 

        InitFaxPara(pFaxOp);

        pFaxOp->nMCFTimes = 0; 

        pFaxOp->ucFaxEnd = 0; 

        pFaxOp->bGetDis  = 0;

        dwReset = 0x5678;
		
		//+++start+++ changed by netwolf for SHF卡没有真实的传真通道，需要找到对应的语音通道，2011.04.05
		if(pCh->nBoardModel != SSM_SHF_4D_PCI)
			HwSendMsgToSys(DLLCMD_SetFaxChReset, pCh->nBId, pCh->nBCh,
						   4, (PUCHAR)(&dwReset), &csThreadLock);
		else
		{
			if(pCh->BusOp.nBindCh != -1)
			HwSendMsgToSys(DLLCMD_SetFaxChReset, pCh->nBId, pCh->BusOp.nBindCh,
 						   4, (PUCHAR)(&dwReset), &csThreadLock);
		}
		//+++ end +++ changed by netwolf for SHF卡没有真实的传真通道，需要找到对应的语音通道，2011.04.05

 		strcpy(pFaxOp->msgbuf,V34_ATE0);
  		HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
		//检查DCE ATE0的处理情况，成功后发送AT+A8E=,5
		//AT+A8E=,5 == AT+A8E=6,5,81
		//6: 打开DCE控制开始V8协商功能(主要用作主叫方)，发出+A8x指令(见V8处理阶段的Step0)
		//5: 打开DCE控制回答V8协商功能(主要用作被叫方)，发出+A8x指令(见V8处理阶段的Step0)
		//0x81: V8 CI信号的octet(不知如何翻译)
		//CI: 10个1 + 10个同步信号 + octet 见ITU-T V.8 7.1
       rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

		if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {            
            strcpy(pFaxOp->msgbuf,V34_A8E);	//added by netwolf for v.34    
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
         }

        return S_FAX_ROUND;

	case Fax_Step_2:
		//检查AT+A8E=,5的处理情况，成功后发送AT+FCLASS=1.0
		//AT+FCLASS=1.0: 指定DCE的用class1 fax 交流
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
            strcpy(pFaxOp->msgbuf,V34_FCLASS);	//added by netwolf for v.34 
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
         }

        return S_FAX_ROUND;	
		
	case Fax_Step_3:
		//检查AT+FCLASS=1.0的处理情况，成功后发送AT+F34=14
		//AT+F34=14 == AT+F34=14,1,1
		//14: 传真支持的最大速率为33.6K，13则为31.2K以此类推递减
		//1: 传真支持的最大速率为1200，2则为2400以此类推递增
		//1: DCE优先选择的传真速率，速率换算方式同上，但不知道为啥选1(1200)？
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
			char szFaxSpeed[256];
			//这里改成可配置的，同V.17的速率设置方法
			//sprintf(szFaxSpeed,"AT+F34=%d\r",Cfg.nFaxMaxSpeed/2400); //masked by xxj for MN-556 通道速度分开设置 2012.09.18
			sprintf(szFaxSpeed,"AT+F34=%d\r",pFaxOp->nFaxMaxSpeedPerCh/2400); //added by xxj for MN-556 通道速度分开设置 2012.09.18
            strcpy(pFaxOp->msgbuf,szFaxSpeed);	//added by netwolf for v.34
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
            next_substat(pFaxOp);
			pFaxOp->bFaxToPhone = 0;
            return S_FAX_ROUND;
         }

        return S_FAX_ROUND;	

    case Fax_Step_4:
		//检查AT+FCLASS=1.0的处理情况，成功后告诉DCE启动振铃
		//这是gao要求的，他们需要写RING后才能进入传真流程
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
			//改变通道状态，向DSP写1代表振铃
            HwSetChState(pCh->nBId, pCh->nBCh,1);   
			next_substat(pFaxOp);
			pFaxOp->bFaxToPhone = 0;
            return S_FAX_ROUND;
         }
		
        return S_FAX_ROUND;                         // .. kill any receive messages

    case Fax_Step_5:
		//检查是否有RING回复，有则进入下一步
        rc = wait_for(pCh, NULL, FAX_RING, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc != S_FAX_OK && rc != S_FAX_Reset)
			return S_FAX_ROUND;
	
		 next_substat(pFaxOp);
         return S_FAX_ROUND;     

	case Fax_Step_6:
		//向DCE写写入ATA
		//ATA: DCE启动传真接收功能
		//这里Step5、6、7其实可以合并成一步完成
        Display_Msg(pFaxOp, 22);

        PageRcvHandler(pCh, Fax_Page_Init); //added by xxh for support ECM
		strcpy(pFaxOp->msgbuf,V34_ATA);	//changed by netwolf for v.34
		HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);

		next_substat(pFaxOp);
        return  S_FAX_ROUND;
		 
	case Fax_Step_7:
		//初始化相关变量，进入V8
		//这里的变量都为V17时留下的，需要修改
		pFaxOp->bFaxToPhone = 0; //added by xxh for Fax Fail Reason, 2008.1.4
		pFaxOp->EcmRcv.ucGetCTC = 0;
		pFaxOp->ucEopReceived = 0; //added by xxh for 软传真收DCN, 2004.3.4
		pFaxOp->connected = 0;
		pFaxOp->waittimes = 0;
		pFaxOp->dis_received = 0;
		pFaxOp->ImagTag.nPrintTime = 40;
		Fax_SetStartTime(pFaxOp, ClockCount);//for support ECM //restart timeout
		Display_Msg(pFaxOp, 58);
		return S_FAX_V34_PhaseV8;
  
    }

    return S_FAX_ROUND;
}
//处理V8过程，这里只作接收，未对数据作处理
//发送和接收共用该过程函数
int Fax_V34_PhaseV8(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
	DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
	char szRtStr[40] = "";
	switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
		//接收DCE的+A8*消息，这里的+A8*消息是初始化时的step1(AT+A8E=,5或AT+A8E=6,,)造成的
		//+A8A:1 : 目前只有发送阶段才有，表示开始检测ANSam信号
		//+A8M:*****: 表示开始检测V8菜单信号，CM或JM的信号数据，具体数据含义参照ITU-T V.8的表格1~4
		//+A8J:1 : 发送出CJ信号或检测到CJ信号
		//rc = wait_for_DCEData(pCh,"+A8*", "NO CARRIER",szRtStr, FAX_TimeOut32000);
		if(pFaxOp->issend)
			rc = wait_for_DCEData(pCh,"+A8*", "NO CARRIER",szRtStr, FAX_TimeOut9000);
		else
			rc = wait_for_DCEData(pCh,"+A8*", "NO CARRIER",szRtStr, FAX_TimeOut6000);

		if(ClockCount - pFaxOp->dwStartTime > FAX_TimeOut500   && pFaxOp->wV8Flag)
		{
			pFaxOp->wV8Flag = 0;
			HwSetChV8Speed(pCh->nBId, pCh->nBCh,1);
		}

		if (rc == S_FAX_OK)
        {   
			Fax_SetStartTime(pFaxOp, ClockCount);
			//FaxPrintf(szRtStr);
			if(strstr(szRtStr,"A8A"))	//目前只有A8A才会回OK
			{
				if(pFaxOp->issend)	//detect ANSam
					Display_Msg(pFaxOp, 49);
				else				//send ANSam
					Display_Msg(pFaxOp, 53);
				
				//next_substat(pFaxOp);
			}
			else if(strstr(szRtStr,"A8M"))
			{
				if(pFaxOp->issend)	//detect JM
					Display_Msg(pFaxOp, 50);
				else				//send JM
					Display_Msg(pFaxOp, 55);
			}
			else if(strstr(szRtStr,"A8J"))	//收到A8J:1，进入Step2
			{
				if(pFaxOp->issend)	//send CJ
					Display_Msg(pFaxOp, 51);
				else				//detect CJ
					Display_Msg(pFaxOp, 56);
				Set_SubStat(pFaxOp,Fax_Step_2);
			}
			pFaxOp->SubSubStat = 0;	//需置位，否则前面的信息不会被清除
            return S_FAX_ROUND;
         }
		//+++start+++ added by netwolf for v.8,2010.11.11
		//测试发现DCE在V.8阶段有时不完全按逻辑来，只有判断CONNECT才是最可靠的
		//如果返回CONNECT，则立即进入接收或发送DIS状态
		else if(rc == 2)
		{
			Display_Msg(pFaxOp, 52);
			Set_SubStat(pFaxOp,Fax_Step_4);
			Fax_SetStartTime(pFaxOp, ClockCount);
			//FaxPrintf("pre pre CONNECT");
			HwSetChV8Speed(pCh->nBId, pCh->nBCh,1);
			return S_FAX_ROUND;
		}
		//+++ end +++ added by netwolf for v.8,2010.11.11
		else if(rc == S_FAX_Reset)
		{
			HwSetChV8Speed(pCh->nBId, pCh->nBCh,1);
			pCh->FaxOp.SubStat = 0;
			pFaxOp->bFaxToPhone = 2;
			pFaxOp->ucFaxType = 2;
			HwSetChType(pCh->nBId,pCh->nBCh,2);
		}
		return rc;
	case Fax_Step_1:
		//是否检测到Step0的信号，检测到则进入下一步
       rc = wait_for_DCEData(pCh,"OK*", "NO CARRIER",szRtStr, FAX_TimeOut12000);

		if (rc == S_FAX_OK)
        {    
			Fax_SetStartTime(pFaxOp, ClockCount);
			//FaxPrintf("OK");
		
			Set_SubStat(pFaxOp,Fax_Step_0);	//重新回到Step0,接收A8*信号
            return S_FAX_ROUND;
         }
		else if(rc == 2)
		{
			Display_Msg(pFaxOp, 52);
			Set_SubStat(pFaxOp,Fax_Step_4);
			Fax_SetStartTime(pFaxOp, ClockCount);
			//FaxPrintf("pre pre CONNECT");
			return S_FAX_ROUND;
		}
		return rc;

	case Fax_Step_2:
		//接收+F34*,判断DCE指定的V34能力
		//+F34:14,2 : 默认的接收端的数据
		//+F34=14,2 : 默认的发送端的数据
		rc = wait_for_DCEData(pCh,"+F34*", "NO CARRIER",szRtStr, FAX_TimeOut12000);
		if (rc == S_FAX_OK)
        {   
			Display_Msg(pFaxOp, 57);
            next_substat(pFaxOp);
			//FaxPrintf(szRtStr);
			Fax_SetStartTime(pFaxOp, ClockCount);
            return S_FAX_ROUND;
         }
		else if(rc == 2)
		{
			Display_Msg(pFaxOp, 52);
			Set_SubStat(pFaxOp,Fax_Step_4);
			Fax_SetStartTime(pFaxOp, ClockCount);
			//FaxPrintf("pre pre CONNECT");
			return S_FAX_ROUND;
		}
		return rc;

	case Fax_Step_3:
		//获取CONNECT，
		//CONNECT: 判断传真是否连接上，若连接上则准备进入下一阶段
       //rc = wait_for(pCh, NULL, FAX_CONN, FAX_NO_CARR, FAX_TimeOut32000);
		rc = wait_for_DCEData(pCh,"CONNECT*", "NO CARRIER",szRtStr, FAX_TimeOut12000);

		if (rc == S_FAX_OK || rc == 2)
        {   
			Display_Msg(pFaxOp, 52);
			Fax_SetStartTime(pFaxOp, ClockCount);
			//FaxPrintf("CONNECT");
			next_substat(pFaxOp);
            return S_FAX_ROUND;
         }
		return rc;

	case Fax_Step_4:
		//初始化变量，这是原先V17留下的，需要作修改
		pFaxOp->bFaxToPhone = 0;		//added by xxh for Fax Fail Reason, 2008.1.4
		pFaxOp->EcmRcv.ucGetCTC = 0;
		pFaxOp->ucEopReceived = 0;		//added by xxh for 软传真收DCN, 2004.3.4
		pFaxOp->connected = 1;
		pFaxOp->waittimes = 0;
		pFaxOp->dis_received = 0;
		pFaxOp->ImagTag.nPrintTime = 40;
		pFaxOp->nHighSpeed = 0;
		pFaxOp->nLowSpeed = 0;

		return S_FAX_PhaseB;
	}
	return S_FAX_ROUND;
}
//接收DCE发出的通道控制信号(只有半双工的情况下有效)，和传真速度的上下限
//发送CSI
//发送DIS
int Fax_V34_Send_DIS(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
	DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
    int     i, j;
	//if(pFaxOp->SubStat == Fax_Step_0 && pFaxOp->nTrain == 2222)
	//	pFaxOp->SubStat = Fax_Step_1;
    switch (pFaxOp->SubStat)
    {
	case Fax_Step_0:
		//接收<DLE><CTRL><DLE><prate><DLE><crate>
		//prate: p24--p336 2400--33.6k
		//crate: c12--c24 1200--2400
		//详看T31(07/96)介绍
		{
			unsigned char cPairCmd;
			char cRtn = -1;
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);

			//超时/没有取到有效数据
			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;
				return S_FAX_Reset;
			}
			else if(cRtn == 1 || cRtn == 3)
				return S_FAX_ROUND;

			if(pFaxOp->nHighSpeed == 0)
				pFaxOp->nHighSpeed = AnalyzeSpeed(cPairCmd);
			else
			{
				pFaxOp->nLowSpeed = AnalyzeSpeed(cPairCmd);
				next_substat(pFaxOp);
				return S_FAX_ROUND;
			}

		}
		return S_FAX_ROUND;
    case Fax_Step_1:	
		//发送CSI，如被叫号码这些，这跟老的传真上处理的一模一样，都是T30老的东西
        memset(pFaxOp->msg.hmsg.data, ' ', 20);

        if (pFaxOp->station != NULL)                        // q. station ID set?
        {             // a. yes ..
            i = strlen(pFaxOp->station);                    // get station ID length
            i = i > 20 ? 20 : i;							// max ID length = 20

            for (j = 0; i--;)  pFaxOp->msg.hmsg.data[j++] =  pFaxOp->station[i];
        }

        pFaxOp->msg.hmsg.addr   = FAX_ADDR;					// set the address field

        pFaxOp->msg.hmsg.ctl_fld  = FAX_CTL | NON_FINAL;    // .. and the control field
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_CSI;			// .. and fax control field
        pFaxOp->msg.hmsg.data[20]  = DLE;					// .. add DLE
        pFaxOp->msg.hmsg.data[21]  = ETX;					// .. and ETX

        Reverse_Bytes(pFaxOp->msg.cmsg, 3);                 // reverse the bits
		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 25, (char*)pFaxOp->msg.cmsg);
		start_wait(pFaxOp, ClockCount, 12);
        next_substat(pFaxOp);

    case Fax_Step_2:	
		//发送DIS，这跟老的传真上也一样的，都是T30的东西，只是DIS里的值得加上V34的参数
		//这些参数是从FaxLab上一次发送成功的DIS上抄过来的，以后需要完善
		if (Fax_TimeOut(pFaxOp, ClockCount))
		{
			return S_FAX_ROUND;     // a. yes .. exit now
		}


        Display_Msg(pFaxOp, 5);								// update status again

		pFaxOp->dcs_msg[0] = 0x04;	//00000100	6:	V.8能力
		pFaxOp->dcs_msg[1] = 0x43;	//01000011	10:	接收机传真操作
									//			15:	R8×7.7线/mm 和/或200×200像素/25.4 mm 
									//			16:	二维编码能力 
		if(Cfg.nV34OutputG3 == 1)	//          16：取消二维编码能力
			pFaxOp->dcs_msg[1] = pFaxOp->dcs_msg[1] & 0xFE;

		pFaxOp->dcs_msg[2] = 0x9f;	//10011111	17,18       具备B4 A4能力
									//			19,20:		记录长度能力不限制
									//			21,22,23:	接收机的最小扫描线时间能力3.85线/mm上0 ms:T7.7=T3.85  
									//			24:	扩充字段
		pFaxOp->dcs_msg[3] = 0x23;	//00100011	27:	误码纠错方式
									//			31:	T.6编码能力
									//			32:	扩充字段
		if(Cfg.nV34OutputG3 == 1)	//          31：取消T.6编码能力
			pFaxOp->dcs_msg[3] = pFaxOp->dcs_msg[3] & 0xFD;

		for (i = 9; i>=0; pFaxOp->msg.hmsg.data[i] = pFaxOp->dcs_msg[i],i--);

		pFaxOp->msg.hmsg.addr        = FAX_ADDR;			// set the address field

		pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;		// .. and the control field
		pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_DIS;			// .. and fax control field

		pFaxOp->msg.hmsg.data[4] = DLE;
		pFaxOp->msg.hmsg.data[5] = ETX;
		Reverse_Bytes(pFaxOp->msg.cmsg, 7);
		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 9, (char*) pFaxOp->msg.cmsg);

		pFaxOp->waittimes = 0;

		return S_FAX_RcvDCS;
    }

    return S_FAX_ROUND;
}

int Fax_V34_Rcv_DCS(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {

    case Fax_Step_0:
        pFaxOp->msg.hmsg.len = 0;							// initialize length
        pFaxOp->nxtchar  = (char *) pFaxOp->msg.cmsg;		// .. and next receive pointer
        pFaxOp->chDleFlag = FALSE;
		start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

	case Fax_Step_1:
		{
			rc= Read_Hmsg( pCh);
			if(rc == -1)
				return Fax_RcvDcsTimes(pFaxOp);
			else if(rc == S_FAX_OK)
			{
				rc=Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);// reverse the bits
				switch(rc & 0x7f)							// process based on message type
				{
				char dcs;
				//+++start+++	added by xxh for Fax Fail Reason, 2008.1.4
				case FAX_FCF_CRP:
					return Fax_RcvDcsTimes(pFaxOp);
				case FAX_FCF_DIS:
					pFaxOp->nFaxEndReason = Fax_End_Rcv_Dis;//标明对方弄错了，双方都成了接收方
					pFaxOp->bFaxToPhone   = 1;
 					return S_FAX_Reset;
				//+++end+++		added by xxh for Fax Fail Reason, 2008.1.4
				case FAX_FCF_TSI:							// called subscriber ID
					Display_Msg(pFaxOp, 6);					// update the status
					char i;
					pFaxOp->msg.hmsg.data[20] = 0;
					for(i = 0; i < 20; i++)
						pFaxOp->callid[i] = pFaxOp->msg.hmsg.data[19-i];
					pFaxOp->callid[20] = 0;
					
					Set_SubStat(pFaxOp,Fax_Step_0);
					return S_FAX_RcvDCS;

				case FAX_FCF_NSF:							// Non-standard facilities
					Display_Msg( pFaxOp,8);					// update the status
					break;

				case FAX_FCF_DCS:							// diwital information signal
					Display_Msg( pFaxOp,7);				// update the status
					dcs=Reverse_Byte(pFaxOp->msg.hmsg.data[1]);
					pFaxOp->EcmTab.bEcmConnect	= TRUE;
					pFaxOp->EcmTab.nEcmPackSize = 256;
					pFaxOp->dcs_received = 1;

					if(dcs&0x02)	pFaxOp->rcv_fine = 1;
					else			pFaxOp->rcv_fine = 0;
					
					if(dcs & 0x1)	pFaxOp->n2Dimensional = MR_CODE;
					else			pFaxOp->n2Dimensional = MH_CODE;					
					
					dcs = pFaxOp->msg.hmsg.data[3];
					
					if(pFaxOp->msg.hmsg.data[3] & 0x40)
						pFaxOp->n2Dimensional = MMR_CODE;					
					//pFaxOp->n2Dimensional = MMR_CODE;	//不能无条件认为是MMR，这个需要判断的

					if(dcs & 0x4)	pFaxOp->EcmTab.bEcmConnect	= TRUE;
					else			
					{//V.34 只支持误码纠错模式，否则就有问题了。
						pFaxOp->EcmTab.bEcmConnect	= FALSE;
						pFaxOp->bFaxToPhone = 1;
						pFaxOp->nFaxEndReason = Fax_End_Wrong_DCS;	
						return S_FAX_Reset;
					}
				
					//if(dcs & 0x8)	pFaxOp->EcmTab.nEcmPackSize = 64;
					//else
					dcs=Reverse_Byte(pFaxOp->msg.hmsg.data[2]);
					if((dcs >> 6) != 0)	pFaxOp->wB4Flag = 1;
					else				pFaxOp->wB4Flag = 0;


					pFaxOp->EcmTab.nEcmPackSize = 256;
					
					if(pFaxOp->EcmTab.bEcmConnect)
					{
						AllocMemForRSEcm(&pFaxOp->EcmTab, 256, pFaxOp->EcmTab.nEcmPackSize);
					}

					return S_FAX_SendCFR;
				default :
					pFaxOp->bFaxToPhone = 1;	
					pFaxOp->nFaxEndReason = Fax_End_Unknown_Frame;
					return S_FAX_Reset;
				}

				rc = Reverse_Byte(pFaxOp->msg.hmsg.ctl_fld);	// reverse the bits
				
				if(rc==FAX_CTL_FF)    // q. final frame?
				{
					if(!pFaxOp->dcs_received )
					{
						pFaxOp->bFaxToPhone = 1;				
						pFaxOp->nFaxEndReason = Fax_End_No_Dcs;	
						return S_FAX_Reset;
					}
					else
					{
						return S_FAX_SendCFR;
					}
				}
				else
					return S_FAX_RcvDCS;
				
			}
			else 
			{
				return S_FAX_ROUND;
			}

			return S_FAX_ROUND;
		}

	}
	return S_FAX_ROUND;
}

//发送CFR，报文前响应信号，切记在接收到明确是DCS后发送，否则主叫方不认账
int Fax_V34_SendCfr(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; 

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:

        Display_Msg(pFaxOp, 28);
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_CFR;
        pFaxOp->msg.hmsg.addr        = FAX_ADDR;					// set the address field
        pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;				// .. and the control field
		Reverse_Bytes(pFaxOp->msg.cmsg, 3);							// reverse the bits

        pFaxOp->msg.hmsg.data[0] =   DLE;							// .. add DLE
        pFaxOp->msg.hmsg.data[1] =   ETX;							// .. and ETX
        next_substat( pFaxOp );      
        start_wait(pFaxOp, ClockCount, FAX_TimeOut72); 
        return S_FAX_ROUND;

    case Fax_Step_1:
		//稍微的等待下
        if (!Fax_TimeOut(pFaxOp, ClockCount))
            return S_FAX_ROUND;
		     
		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*) pFaxOp->msg.cmsg);

		ResetEcmRcvPara(pFaxOp, 256);

        if (InitFaxFileHead(pFaxOp) == 0)
        {
            pFaxOp->nFaxEndReason = Fax_Write_File_Error;
            pFaxOp->bFaxToPhone  = 1; //目前先把bFaxToPhone定为出错标志
            return S_FAX_Reset; // return S_FAX_PhaseE;
        }

		//只有进入主信道后才知道真正的传输速度
		pFaxOp->nextspeed = 0;
		pFaxOp->speed = 0;

        PageRcvHandler(pCh, Fax_Page_Start); //support ECM //added by xxh for SC-1435

		return S_FAX_PhaseC;
		
    default :
        return S_FAX_ROUND;
    }
}

//接收第一页传真，
int Fax_V34_RcvPage(PCH_INFO pCh)
{
    unsigned char cPairCmd;
	char cRtn;
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
	const char szNoCarrier[] = "\r\nNO CARRIER\r\n";
    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
		//开始新的一页传真钱都要先确定传真速率，这个就是当前传真速率。
		{
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);

			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Unknown_Frame;
				return S_FAX_Reset;
			}
			else if(cRtn == 1)
				return S_FAX_ROUND;
			else if(cRtn == 3)
			{
				if(cPairCmd == 0x13)//其实现在的逻辑就只有这一个选择
					return S_FAX_NextPage;

				return S_FAX_ROUND;
			}


			if(cPairCmd == T31_RTNC)				//read retrain informatioin
				return S_FAX_SendCFR;
			if(cPairCmd >= T31_C12 && cPairCmd <= T31_P336)
			{
				pFaxOp->speed = AnalyzeSpeed(cPairCmd);

				sprintf(pFaxOp->MsgBuf, "Start Rcv Page %d", pFaxOp->speed);
				//FaxPrintf(pFaxOp->MsgBuf);
				pFaxOp->chDleFlag = 0;
				pFaxOp->chDlePairFlag = 0;	//帮助解析随页面数据传过来的控制命令对（pair commond）
											//主要是为了区分接收几次错误帧后主动要求页面重传
				pFaxOp->nNoDataCnt = 0;
				pFaxOp->ucDcnReady  = 0; 
				pFaxOp->page_end = 0;
				pFaxOp->dwRcvBreakCnt = 0; 
				pFaxOp->page_offset = 0;
				pFaxOp->ucHitNum = 0;
				
				//判断是否需要主动降速，需要则降速，
				//否则（对方已经造成降速、速度达到4800无法再降速、还没到需要降速的重传次数）不需要降速
				if(pFaxOp->nextspeed != AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed)) || pFaxOp->speed == 4800)
				{
					pFaxOp->nextspeed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
				}
				else if(pFaxOp->EcmRcv.ucReRcvTimes % 3 == 2 && pFaxOp->speed > 4800)
				{
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,DLE);						
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,GetNextSpeed_T31(pFaxOp->speed));
					pFaxOp->speed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
					pFaxOp->nextspeed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,DLE);					
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,T31_PPH);
				}
				start_wait(pFaxOp, ClockCount, FAX_TimeOut60000); 				
				next_substat(pFaxOp);
				return S_FAX_ROUND;
			}


			return S_FAX_ROUND;
		}

    case Fax_Step_1:
		//开始传真页面接收，这里的控制指令判断方式还有待商榷，还有错帧重传等功能都需要在这里完成
        int  i, j;
        char RxBuf[1000];

		//用来防止数据过多读取造成接下来的HDLC无法解析的问题
		//先获取数据，在数据判断后将文件数据弹出，保留文件数据后的数据
        i = HwTryReadRxBuf(pCh->nBId, pCh->nBCh, 990, RxBuf);
		if(i != 0)
			start_wait(pFaxOp, ClockCount, FAX_TimeOut60000);

        for (j = 0; j < i; j++)
        {
			//+++start+++ added by netwolf for 数据流中可能存在NO CARRIER,2010.11.10
			//用计算与特定字符串的命中次数来判断数据流中是否存在该特定字符串
			if(szNoCarrier[pFaxOp->ucHitNum] == RxBuf[j])
				pFaxOp->ucHitNum++;
			else
				pFaxOp->ucHitNum = 0;
		
			if(pFaxOp->ucHitNum == 14)
			{
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_No_Carrier;
                return S_FAX_Reset;				
			}
			//+++ end +++ added by netwolf for 数据流中可能存在NO CARRIER,2010.11.10
			
            //+++start+++ added by xxh for Rcv Page 0, 2005.6.27
            if (RxBuf[j] == 0) pFaxOp->nNoDataCnt ++;
            else    pFaxOp->nNoDataCnt = 0;

            if (pFaxOp->nNoDataCnt >= 10000 && (!pFaxOp->EcmTab.bEcmConnect)) //传真接收到不正常数据，退出传真
            {
                strcpy(pFaxOp->MsgBuf, "Receive Data 0");
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_Page_Error;
                return S_FAX_Reset;
            }

            //+++end+++  added by xxh for Rcv Page 0, 2005.6.27
			
			pFaxOp->page_buf[ pFaxOp->page_offset ] = RxBuf[j];
            pFaxOp->page_offset++;

            if (pFaxOp->page_offset == BUF_SIZE)  PageRcvHandler(pCh, Fax_Page_DoI); //缓存数据满，写文件

			//需要通过Asterisk模拟差环境下的多页传输情况进行确认
            if (pFaxOp->chDleFlag)			// q. previous char DLE?
            {								// a. yes ..
				pFaxOp->chDleFlag = 0;	
				switch(pFaxOp->chDlePairFlag)
				{
				case 0:	//just need one pair commond,like ETX
					{
						switch(RxBuf[j])
						{
						case ETX:	//新的一帧接收结束
							pFaxOp->chDlePairFlag = 0;
							break;
						case T31_FERR:	//接收到错误帧
							pFaxOp->chDlePairFlag = 1;
							//FaxPrintf("get bad frame in case 0");
							break;
						case T31_CTRL:	//切换通道类型，表示当前页/块传输结束
							pFaxOp->chDlePairFlag = 3;
							break;
						}
					}
					break;
				case 1:	//get one ferr
					{
						switch(RxBuf[j])
						{
						case ETX:	//错误的一帧传输结束
							strcpy(pFaxOp->MsgBuf, "error fcm rcved");
							pFaxOp->chDlePairFlag = 0;
							//PPS_NULL or PPS_EOP
							//pFaxOp->page_end = 1;
							break;
						case T31_FERR:	//接收到连续两次帧传输错误，要求降速重传
							pFaxOp->chDlePairFlag = 2;
							//FaxPrintf("get bad frame in case 1");

							break;
						case T31_CTRL:	//切换通道类型，表示当前页/块传输结束
							pFaxOp->chDlePairFlag = 3;
							break;
						}
					}
					break;
				case 2:
					{//如果需要降速，则等DLE FERR控制指令接收完之后，
					//否则假如无数个DLE FERR连着过来，那不是要降速无数次了。
						if(RxBuf[j] != T31_FERR)
						{

							if(pFaxOp->speed > 4800)
							{
								HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,DLE);						
								HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,GetNextSpeed_T31(pFaxOp->speed));
								pFaxOp->speed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
								pFaxOp->nextspeed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
								HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,DLE);					
								HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,T31_PPH);
								start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
 								//FaxPrintf("ask to nextspeed %d in rcv page case 2",pFaxOp->speed);
 								//FaxPrintf("real speed down");								
 							}			
							pFaxOp->chDlePairFlag = 0;
						}
					}
					break;
				case 3:	//get ctrl
					{
						if(RxBuf[j] >= T31_C12 && RxBuf[j] <= T31_P336)
							pFaxOp->chDlePairFlag = 4;
						else
							pFaxOp->chDlePairFlag = 0;

						break;
					}
				case 4:	//get first p/crate
					{
						if(RxBuf[j] >= T31_C12 && RxBuf[j] <= T31_P336)
						{
							pFaxOp->chDlePairFlag = 5;
							pFaxOp->page_end = 1;
							//next_substat(pFaxOp);
							break;
						}	
						else
							pFaxOp->chDlePairFlag = 0;

						break;
					}
				default:
					pFaxOp->chDlePairFlag = 0;
					break;
				}
				//OutputDebugString(pFaxOp->MsgBuf);
            }
            else if (RxBuf[j] == DLE)	// q. char a DLE?
                pFaxOp->chDleFlag = 1;	// a. yes .. show true


			//将已经判断过的数据弹出
			if(pFaxOp->page_end == 1) 
			{
				HwReadRxBuf(pCh->nBId, pCh->nBCh, j+1, RxBuf);
				break;
			}

        }

		//将已经判断过的数据弹出
		if(pFaxOp->page_end != 1)
			HwReadRxBuf(pCh->nBId, pCh->nBCh, i, RxBuf);

        //接收数据写文件,3个周期共72ms写一次
        //96写1.2/ms=86.4/72ms，144写,1.8/ms=129.6/72ms，336下4.2/ms=302.4/72ms
        if ((ClockCount % 3) == 0 && pFaxOp->page_offset)
            PageRcvHandler(pCh, Fax_Page_DoI); //added by xxh for support ECM
		
        if (i) pFaxOp->dwRcvBreakCnt = 0;  //added by xxh for Ganada Fax, 2008.2.18
        else pFaxOp->dwRcvBreakCnt ++;

        //added by xxh for 40ms to 24ms, 2005.12.07
        //if( i == 0 && pFaxOp->pagelen && pFaxOp->ucRcvBreakCnt > (20 * 5 / FAX_IntTime) )//end of page
        if (i == 0 && pFaxOp->pagelen && pFaxOp->dwRcvBreakCnt > 125*5/3) //added by xxh for Ganada Fax, 2008.2.18
        {
            strcpy(pFaxOp->MsgBuf, "OUT TIME PAGE END");
            pFaxOp->page_buf[pFaxOp->page_offset] = DLE;
            pFaxOp->page_offset++;
            pFaxOp->page_buf[pFaxOp->page_offset] = ETX;
            pFaxOp->page_offset++;
            pFaxOp->page_end = 1;
        }

        sprintf(pFaxOp->MsgBuf, "page%d  paglen=%d speed=%d", pFaxOp->page_count, pFaxOp->pagelen,pFaxOp->speed);

		if(pFaxOp->page_end == 1)
		{
			next_substat(pFaxOp);
			return S_FAX_ROUND;
		}
		
		if(Fax_TimeOut(pFaxOp,ClockCount))
		{
			strcpy(pFaxOp->MsgBuf, "Receive Data 0");
			pFaxOp->bFaxToPhone = 1;
			pFaxOp->nFaxEndReason = Fax_End_Page_Error;
			return S_FAX_Reset;		
		}
        return S_FAX_ROUND;

	case Fax_Step_2:
	
		if (pFaxOp->page_offset) PageRcvHandler(pCh, Fax_Page_DoI);
            
		pFaxOp->waittimes = 0;  

        pFaxOp->nMCFTimes = 0;

        Display_Msg(pFaxOp, 12);

        pFaxOp->ucDcnReady = 2; 

		pFaxOp->chDlePairFlag = 0;
		
		return S_FAX_NextPage;
		
    default :
        return S_FAX_ROUND;
    }
}

//发送页面证实信号MCF,还有PPR等信号没处理，现在暂时假设收到的数据都是好的。
int Fax_V34_Send_MCF(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;   

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
		pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_MCF;
		pFaxOp->msg.hmsg.addr        =   FAX_ADDR;			// set the address field
		pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;	// .. and the control field
		Reverse_Bytes(pFaxOp->msg.cmsg, 3);					// reverse the bits

		pFaxOp->msg.hmsg.data[0] =   DLE;					// .. add DLE
		pFaxOp->msg.hmsg.data[1] =   ETX;					// .. and ETX

		start_wait(pFaxOp,ClockCount, FAX_TimeOut72);
		next_substat(pFaxOp);
		return S_FAX_ROUND;
	
	case Fax_Step_1:
		if (!Fax_TimeOut(pFaxOp, ClockCount))
			return S_FAX_ROUND;

		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
		
		next_substat(pFaxOp);
		start_wait(pFaxOp,ClockCount, FAX_TimeOut72);
		return S_FAX_ROUND;

	case Fax_Step_2:
		if(!Fax_TimeOut(pFaxOp,ClockCount))
			return S_FAX_ROUND;

		if (pFaxOp->mps_received == 0)
        {
             return S_FAX_NextPage;
        }
		else if(pFaxOp->mps_received == 2)
		{
			pFaxOp->nTrain = 2222;
			pFaxOp->connected = 0;
			//return S_FAX_PhaseB;	
			return S_FAX_RcvDCS;
		}
        else
        {
            pFaxOp->mps_received = 0;

           return S_FAX_PhaseC;
        }
		return S_FAX_ROUND;
    default:
        return S_FAX_ROUND;
    }
}

//发送PPR信号
int Fax_V34_Send_PPR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
    int  i;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_PPR;
        pFaxOp->msg.hmsg.addr        = FAX_ADDR;			// set the address field
        pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;		// .. and the control field

		//+++start+++ 错误帧所在的位置用1表示
        for (i = 0,pFaxOp->nMsgLen = 0; i < 32; i++)
        {
            pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = pFaxOp->EcmRcv.ucCRC[i];
			if(pFaxOp->EcmRcv.ucCRC[i] == 0x10)
 				pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = pFaxOp->EcmRcv.ucCRC[i];
        }
		//+++ end +++ 错误帧所在的位置用1表示
        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++]  =   DLE;					// .. add DLE

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++]  =   ETX;					// .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);					// reverse the bits

        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut400); 
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:

        HwWriteTxBuf(pCh->nBId, pCh->nBCh, 3 + pFaxOp->nMsgLen, (char*)pFaxOp->msg.cmsg);
		


		//if(pFaxOp->speed == 4800)	return S_FAX_NextPage;

		pFaxOp->EcmRcv.ucReRcvTimes++;

//		if (pFaxOp->EcmRcv.ucReRcvTimes >= 18)
//        {
//             return S_FAX_NextPage;
//        }
//        else
        {
            return S_FAX_PhaseC;
        }
	
    default :
        return S_FAX_ROUND;
    }
}

int Fax_V34_Rcv_MPS_FAX_EOP_DCN(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->msg.hmsg.len = 0;                               // initialize length
        pFaxOp->nxtchar   = (char*)pFaxOp->msg.cmsg;                    // .. and next receive pointer
        pFaxOp->chDleFlag  = 0;
		
		//专门为EOR做的判断，在read_pair_commond跳转过来会碰到该情况
		if(pFaxOp->len == 2 && (unsigned char)pFaxOp->b[0] == 0xFF && pFaxOp->b[1] == 0x13)
		{
			*pFaxOp->nxtchar++ = (char)0xFF;
			*pFaxOp->nxtchar++ = (char)0x13;
			pFaxOp->msg.hmsg.len += 2;

			//FaxPrintf("already has data ");
		}
	
		start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
        next_substat(pFaxOp);
		next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = Read_Hmsg(pCh);
 
        if (rc == -1)
        {
            sprintf(pFaxOp->MsgBuf, "Read Hmsg Error");
            return Fax_RcvWaitTimes(pCh, Fax_Step_0, S_FAX_Reset);
        }
        else return S_FAX_ROUND;

    case Fax_Step_3:

        pFaxOp->waittimes = 0; //added by xxh for support ECM
        rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

        if((rc & 0x7f) != FAX_FCF_DCN)
		{
			pFaxOp->ucDcnReady = 0;		//added by xxh for support 16C/Fax, 2007.11.2
			if(pFaxOp->ucFaxEnd)
			{
				pFaxOp->mps_received = 0;
				pFaxOp->ucEopReceived = 1;
				return S_FAX_AllSent;
			}
		}

		switch (rc & 0x7f)          // process based on message type
		{
            case FAX_FCF_PRI_EOM:
			case FAX_FCF_EOM:		//接收到不同页
                Display_Msg(pFaxOp, 13);            // update the status

                pFaxOp->mps_received = 1;

                //PageRcvHandler(pCh, Fax_Page_PlusPage);
				pFaxOp->nPageStep = Fax_Page_Done;
				Set_SubStat(pFaxOp, Fax_Step_7);
				return S_FAX_ROUND;


            case FAX_FCF_DCN:              // diwital information signal
                Display_Msg(pFaxOp, 16);            // update the status
                pFaxOp->fax_error = 0;
                pFaxOp->ucFaxEnd = 1;
                if (pFaxOp->ucDcnReady)
                {
                    pFaxOp->ucDcnReady = 1;
                    
                    PageRcvHandler(pCh, Fax_Page_Done);
                    PageRcvHandler(pCh, Fax_Page_End);
					PageRcvHandler(pCh, Fax_Page_PlusPage);
                }
                return S_FAX_Reset;

                //+++start+++ added by xxh for support ECM, 2006.12.29
            case FAX_FCF_PPS: //接收数据部分的内容，包括是EOP、MPS、页、块、帧
                rc = Reverse_Byte(pFaxOp->msg.hmsg.data[0]);
                CheckEcmPartialPage(pFaxOp, rc); //确定partial page 是否结束
                Display_Msg(pFaxOp, 42); //显示收到PPS消息
                //进行数据处理和检验处理
				//++start++	added by xxh for T6
				pFaxOp->nPageStep = Fax_Page_Done;
				Set_SubStat(pFaxOp, Fax_Step_6);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				return S_FAX_ROUND;
			
			//V.34阶段不容许用CTC来协商降速重传
            case FAX_FCF_CTC:  
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_DCN_CTC;				
                return S_FAX_Reset;

            case FAX_FCF_EOR:
                Display_Msg(pFaxOp, 45); //显示收到PPS消息
                //进行数据处理和检验处理
                
                WriteEcmToFile(pFaxOp);
                rc = Reverse_Byte(pFaxOp->msg.hmsg.data[0]);
                CheckEcmPartialPage(pFaxOp, rc);

                if ((rc & 0x7F) == FAX_FCF_EOP)
                {
                    pFaxOp->mps_received = 0;
                    pFaxOp->ucEopReceived = 1;
                    PageRcvHandler(pCh, Fax_Page_End);
                }
                else// if((rc & 0x7f) == FAX_FCF_MPS)
                {
                    PageRcvHandler(pCh, Fax_Page_Start);
                    pFaxOp->mps_received = 1;
                    pFaxOp->ucEopReceived = 0;
                }

                ResetEcmRcvPara(pFaxOp, 256); //清除所有EcmRcv的参数
				PageRcvHandler(pCh, Fax_Page_PlusPage); //增加接收的页数
                return S_FAX_EOR_ERR;
                //+++end+++  added by xxh for support ECM, 2006.12.29

            default :
                //+++start+++ added by xxh for Fax Fail Reason, 2008.1.4
                pFaxOp->bFaxToPhone = 1;
                pFaxOp->nFaxEndReason = Fax_End_Unknown_Frame;
                //+++end+++  added by xxh for Fax Fail Reason, 2008.1.4
                return S_FAX_Reset;
        }

        return rc;
 
    case Fax_Step_6: //added by xxh for support ECM, 2007
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			rc = Reverse_Byte(pFaxOp->msg.hmsg.data[0]);
			if (pFaxOp->nPageRcvOk == Page_Rcv_Ok)
			{
				//if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
				//	PageRcvHandler(pCh, Fax_Page_PlusPage); //增加接收的页数
				if ((rc & 0x7F) == FAX_FCF_EOP)
				{
					pFaxOp->mps_received  = 0;
					pFaxOp->ucEopReceived = 1;
					PageRcvHandler(pCh, Fax_Page_End);
					pFaxOp->ucFaxEnd = 1;
					pFaxOp->fax_error = 0;
				}
				else if((rc & 0x7F) == FAX_FCF_EOM)
				{
					PageRcvHandler(pCh, Fax_Page_Start);
					pFaxOp->mps_received  = 2;
					pFaxOp->ucEopReceived = 0;
				}
				else
				{
					PageRcvHandler(pCh, Fax_Page_Start);
					pFaxOp->mps_received  = 1;
					pFaxOp->ucEopReceived = 0;
				}
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				ResetEcmRcvPara(pFaxOp, 256);	
				if (pFaxOp->EcmTab.ucPartialFlag == For_Page)
					PageRcvHandler(pCh, Fax_Page_PlusPage); //增加接收的页数				
				return S_FAX_AllSent;
			}
			else
			{
				if ((rc & 0x7F) == FAX_FCF_EOP)
				{
					pFaxOp->mps_received  = 1;
					pFaxOp->ucEopReceived = 0;
				}
				else
				{
					pFaxOp->mps_received  = 0;
					pFaxOp->ucEopReceived = 0; //modified by xxh for Canada Fax OK, 2008.2.29
				}
				PageRcvHandler(pCh, Fax_Page_Start);
				pFaxOp->nPageRcvOk = Page_Rcv_Idle;
				return S_FAX_SendPPR;
			}
		}
		return S_FAX_ROUND;
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			PageRcvHandler(pCh, Fax_Page_Start);
			pFaxOp->waittimes = 0;
			PageRcvHandler(pCh, Fax_Page_PlusPage);
			return S_FAX_PhaseB;
		}
		return S_FAX_ROUND;
    default:
        return S_FAX_ROUND;
    }
}

int Fax_V34_Send_ERR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;   //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 46);
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_ERR;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut400); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (!Fax_TimeOut(pFaxOp, ClockCount)) 
			return S_FAX_ROUND;

		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
		
		next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_2:
       if (pFaxOp->ucEopReceived)
		   return S_FAX_NextPage;
	   else
		   return S_FAX_PhaseC;

    default:
        return S_FAX_ROUND;
    }
}
//+++ end +++ for receive v34

//+++start+++ for send v34
int Init_Modem_Send_V34(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD dwReset;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
		//详见Init_modem_rcv_v34上Step0的注释
        HwClearTxBuf(pCh->nBId, pCh->nBCh); //清理传真数据传输管道
        HwClearRxBuf(pCh->nBId, pCh->nBCh); //清理传真数据传输管道
        Display_Msg(pFaxOp, 1);    // show message

        pFaxOp->EcmTab.bEcmOp = 1;
        pFaxOp->EcmTab.bEcmConnect = TRUE; 

        InitFaxPara(pFaxOp);

        pFaxOp->ucFaxEnd = 0; 

        pFaxOp->bGetDis  = 0;

        dwReset = 0x5678;

		//+++start+++ changed by netwolf for SHF卡没有真实的传真通道，需要找到对应的语音通道，2011.04.05
		if(pCh->nBoardModel != SSM_SHF_4D_PCI)
			HwSendMsgToSys(DLLCMD_SetFaxChReset, pCh->nBId, pCh->nBCh,
						   4, (PUCHAR)(&dwReset), &csThreadLock);
		else
		{
			if(pCh->BusOp.nBindCh != -1)
				HwSendMsgToSys(DLLCMD_SetFaxChReset, pCh->nBId, pCh->BusOp.nBindCh,
 						   4, (PUCHAR)(&dwReset), &csThreadLock);
		}
		//+++ end +++ changed by netwolf for SHF卡没有真实的传真通道，需要找到对应的语音通道，2011.04.05		

 		strcpy(pFaxOp->msgbuf,V34_ATE0);
  		HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
		//详见Init_modem_rcv_v34上Step1的注释
       rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

		if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {            
            strcpy(pFaxOp->msgbuf,"AT+A8E=6,,\r");	//added by netwolf for v.34    
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
         }

        return S_FAX_ROUND;

	case Fax_Step_2:
		//详见Init_modem_rcv_v34上Step2的注释
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
            strcpy(pFaxOp->msgbuf,V34_FCLASS);	//added by netwolf for v.34 
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
         }

        return S_FAX_ROUND;	
		
	case Fax_Step_3:
		//详见Init_modem_rcv_v34上Step3的注释
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {
			char szFaxSpeed[256];
			//通道的发送上限改为可配置的，配置项 & 方法同V.17
			//sprintf(szFaxSpeed,"AT+F34=%d,1,1\r",Cfg.nFaxMaxSpeed/2400); //masked by xxj for MN-556 通道速度分开设置 2012.09.18
            sprintf(szFaxSpeed,"AT+F34=%d,1,1\r",pFaxOp->nFaxMaxSpeedPerCh/2400); //added by xxj for MN-556 通道速度分开设置 2012.09.18
			strcpy(pFaxOp->msgbuf,szFaxSpeed);	//added by netwolf for v.34
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);
            next_substat(pFaxOp);
			pFaxOp->bFaxToPhone = 0;
            return S_FAX_ROUND;
         }

        return S_FAX_ROUND;	

    case Fax_Step_4:
		//检查AT+F34=*,*,*的回复情况，成功后写ATX0
		//ATX0: 取消对拨号音、忙音的检测，
		//		否则写ATD进入传真发送后它就会进入等待拨号音的状态，然后给你回个NO DIALTONE，一直停在那
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc == S_FAX_OK || rc == S_FAX_Reset)
        {  
            strcpy(pFaxOp->msgbuf,"ATX0\r");	//added by netwolf for v.34
			HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);			
			next_substat(pFaxOp);
			pFaxOp->bFaxToPhone = 0;
            return S_FAX_ROUND;
         }
		
        return S_FAX_ROUND;                         // .. kill any receive messages

    case Fax_Step_5:
		//检查ATX0的回复情况，成功后进入Step6
        rc = wait_for(pCh, NULL, FAX_OK, FAX_NO_CARR, FAX_TimeOut2000);

        if (rc != S_FAX_OK && rc != S_FAX_Reset)
			return S_FAX_ROUND;


		 next_substat(pFaxOp);
         return S_FAX_ROUND;     

	case Fax_Step_6:
		//写ATD
		//ATD*: 拨号并进入传真发送状态，若不需拨号则不用写拨号号码，直接ATD就可以，
		//注意写ATX0，否则会等待拨号音，无法进入下一步流程
		//这里同Init_modem_rcv_v34，Step5、6、7都可以合并成一步
		Display_Msg(pFaxOp, 22);

		PageSendHandler(pCh, Fax_Page_Init); //added by xxh for support ECM
		strcpy(pFaxOp->msgbuf,"ATD\r");	//changed by netwolf for v.34
		HwWriteTxBuf_S(pCh->nBId, pCh->nBCh,pFaxOp->msgbuf);

		next_substat(pFaxOp);
		HwSetChV8Speed(pCh->nBId, pCh->nBCh, 4);
        return  S_FAX_ROUND;
		 
	case Fax_Step_7:
		//初始化相关变量，都是老的传真里的变量，需要改变
		pFaxOp->bFaxToPhone = 0;
		pFaxOp->EcmRcv.ucGetCTC = 0;
		pFaxOp->ucEopReceived = 0; 
		pFaxOp->connected = 0;
		pFaxOp->waittimes = 0;
		pFaxOp->dis_received = 0;
		pFaxOp->ImagTag.nPrintTime = 40;
		Fax_SetStartTime(pFaxOp, ClockCount);//for support ECM //restart timeout
		Display_Msg(pFaxOp, 58);
		pFaxOp->wV8Flag = 1;
		return S_FAX_V34_PhaseV8;
  
    }

    return S_FAX_ROUND;
}

//接收DIS，包括CSI等等，报文前的东西都在这里接收
int Fax_V34_Rcv_DIS(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; //added by xxh for 40ms to 24ms, 2005.12.07

    switch (pFaxOp->SubStat)
    {
	case Fax_Step_0:
		//<DLE><CTRL><DLE><prate><DLE><crate>
		//与Fax_V34_Send_DIS里的Step0一样
		{
			unsigned char cPairCmd;
			char cRtn;
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);

			//没有收到有效的命令对
			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;	
				return S_FAX_Reset;
			}
			else if(cRtn == 1)
				return S_FAX_ROUND;
			else if(cRtn == 3)
			{
				next_substat(pFaxOp);
				pFaxOp->chDleFlag = FALSE;						// dle not seen yet
				pFaxOp->msg.hmsg.len = 0;						// initialize length
				pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;		// .. and next receive pointer
				*pFaxOp->nxtchar++ = (char)0xff;
				*pFaxOp->nxtchar++ = cPairCmd;
				pFaxOp->msg.hmsg.len += 2;
				start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);			
			}


			if(pFaxOp->nHighSpeed == 0)
				pFaxOp->nHighSpeed = AnalyzeSpeed(cPairCmd);
			else
			{
				pFaxOp->nLowSpeed = AnalyzeSpeed(cPairCmd);
				next_substat(pFaxOp);
				pFaxOp->chDleFlag = FALSE;						// dle not seen yet
				pFaxOp->msg.hmsg.len = 0;						// initialize length
				pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;		// .. and next receive pointer
				start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
				return S_FAX_ROUND;				
			}
		}
		return S_FAX_ROUND;

    case Fax_Step_1:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
            return Fax_DisTimes(pFaxOp, Fax_End_No_Dis);
        else 
			return S_FAX_ROUND;
	case Fax_Step_2:
		rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);        // reverse the bits

		switch (rc & 0x7f)										// process based on message type
		{
			char dis;
		case FAX_FCF_CSI:										// called subscriber ID
			Display_Msg(pFaxOp, 23);							// update the status
			{
				char i;
				pFaxOp->msg.hmsg.data[20] = 0;

				for (i = 0; i < 20; i++)
					pFaxOp->callid[i] = pFaxOp->msg.hmsg.data[19-i];

				pFaxOp->callid[20] = 0;
			}
			pFaxOp->chDleFlag = FALSE;							// dle not seen yet
			pFaxOp->msg.hmsg.len = 0;							// initialize length
			pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;			// .. and next receive pointer
			Set_SubStat(pFaxOp,Fax_Step_1);
			return S_FAX_ROUND;

		case FAX_FCF_NSF:										// Non-standard facilities
			Display_Msg(pFaxOp, 8);								// update the status
			pFaxOp->chDleFlag = FALSE;							// dle not seen yet
			pFaxOp->msg.hmsg.len = 0;							// initialize length
			pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;			// .. and next receive pointer
			Set_SubStat(pFaxOp,Fax_Step_1);
			return (int)S_FAX_ROUND;											// .. we don't process these

		case FAX_FCF_DIS:										// diwital information signal			

			dis = Reverse_Byte(pFaxOp->msg.hmsg.data[1]);
			if(dis & 1)	pFaxOp->n2Dimensional = MR_CODE;
			else		pFaxOp->n2Dimensional = MH_CODE;
			dis = Reverse_Byte(pFaxOp->msg.hmsg.data[3]);
			dis = Reverse_Byte(pFaxOp->msg.hmsg.data[2]);
			
			if((dis>>6) == 0 && pFaxOp->wB4Flag)	//对方不具备B4接收能力
			{
				pFaxOp->nFaxEndReason	= Fax_End_SendB4_NoMatch; //对方不具备B4格式接收能力
				pFaxOp->bFaxToPhone		= 1;
				return S_FAX_Reset;	
			}
			if(pFaxOp->msg.hmsg.data[3] & 0x40)
				pFaxOp->n2Dimensional = MMR_CODE;
			//pFaxOp->n2Dimensional = MMR_CODE;

            //if ((dis >> 3) & 1)  pFaxOp->EcmTab.nEcmPackSize = 64;
            //else
			pFaxOp->EcmTab.nEcmPackSize = 256;
			
			return S_FAX_SendDCS;
               

		default :
			break;
		}

		rc = Reverse_Byte(pFaxOp->msg.hmsg.ctl_fld);           // reverse the bits

		if (rc == FAX_CTL_FF)									// q. final frame?
		{
			if (!pFaxOp->dis_received)							
				return Fax_DisTimes(pFaxOp, Fax_End_No_Dis); 
			else return S_FAX_SendDCS;
		}
		else
		{
			Set_SubStat(pFaxOp,Fax_Step_1);
			return S_FAX_ROUND;
		}

        return S_FAX_ROUND;
    }

    return S_FAX_ROUND;
}

//发送DCS和TSI，等等其他报文前的东西，需要完善
int Fax_V34_Send_DCS(PCH_INFO pCh)
{
    int     i,j;
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
   case Fax_Step_0:
	   //发送TSI
        memset(pFaxOp->msg.hmsg.data, ' ', 20);

        if (pFaxOp->station != NULL)							// q. station ID set?
        {														// a. yes ..
            i = strlen(pFaxOp->station);						// get station ID length
            i = i > 20 ? 20 : i;								// max ID length = 20

            for (j = 0; i--;)									// for each char in station ID
            {
                pFaxOp->msg.hmsg.data[j++] =  pFaxOp->station[i];
            }
        }

        pFaxOp->msg.hmsg.addr   = FAX_ADDR;						// set the address field

        pFaxOp->msg.hmsg.ctl_fld  = FAX_CTL | NON_FINAL;		// .. and the control field
        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_TSI | 0x80;      // .. and fax control field
        pFaxOp->msg.hmsg.data[20]  = DLE;						// .. add DLE
        pFaxOp->msg.hmsg.data[21]  = ETX;						// .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);						// reverse the bits
		Display_Msg(pFaxOp, 25);								// update the status
        HwWriteTxBuf(pCh->nBId, pCh->nBCh, 25, (char*) pFaxOp->msg.cmsg);
		start_wait(pFaxOp, ClockCount, FAX_TimeOut72);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
		//发送DCS，先缓一下，万一DSP处理不过来呢
        if (!Fax_TimeOut(pFaxOp, ClockCount))
        {
            return S_FAX_ROUND;
        }

		pFaxOp->chDleFlag = FALSE;								// dle not seen yet
		pFaxOp->msg.hmsg.len = 0;								// initialize length
		pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;				// .. and next receive pointer

        pFaxOp->dcs_msg[0] = 0x04;		//00000100	6:	无效(不能理解)
		pFaxOp->dcs_msg[1] = 0x40;		//01000010	10:	接收机传真操作
		if (pFaxOp->is_fine)
			pFaxOp->dcs_msg[1] |= 0x02;	//			15:	R8×7.7线/mm 和/或200×200像素/25.4 mm 

		//pFaxOp->dcs_msg[1] |= 0x01;  //16:MR能力 这里不需要MR能力，可能会引发不严格的传真机的误判

		pFaxOp->dcs_msg[2] = 0x1f;		//00011111	
										//			19,20:		记录长度不限制
										//			21,22,23:	最小扫描线时间0ms
										//			24:	扩充字段
		if(pFaxOp->wB4Flag)
			pFaxOp->dcs_msg[2] = 0x9f;  //10011111  17,18       宽度为b4标准

		pFaxOp->dcs_msg[3] = 0x20;		//00100010	27:	误码纠错方式
										//			31:	使用 T.6编码
		if(pFaxOp->n2Dimensional == MMR_CODE)	
			pFaxOp->dcs_msg[3] = 0x22;	//00100010 31设置T.6编码能力
		else if(pFaxOp->n2Dimensional == MR_CODE) 
			pFaxOp->dcs_msg[1] |= 0x01;	//设置二维编码能力

		for (i = 4; i>=0; pFaxOp->msg.hmsg.data[i] = pFaxOp->dcs_msg[i],i--);

		pFaxOp->msg.hmsg.addr        = FAX_ADDR;                // set the address field

		pFaxOp->msg.hmsg.ctl_fld     = FAX_CTL | FINAL;			// .. and the control field
		pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_DCS;             // .. and fax control field


		pFaxOp->msg.hmsg.data[4] = DLE;
		pFaxOp->msg.hmsg.data[5] = ETX;
		Reverse_Bytes(pFaxOp->msg.cmsg, 7);
		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 9, (char*) pFaxOp->msg.cmsg);
		AllocMemForRSEcm(&pFaxOp->EcmTab, 256, pFaxOp->EcmTab.nEcmPackSize);
		start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
		next_substat(pFaxOp);		
        return S_FAX_ROUND;

    case Fax_Step_2:	
		//获取CFR，有可能还有其他的值吧，目前假设都回CFR,不是CFR则重新发送DCS
		rc = Read_Hmsg(pCh);

		if (rc == -1)
            return Fax_DcsTimes(pFaxOp);		
		else 
			return S_FAX_ROUND;

	case Fax_Step_3:	
		rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);		// reverse the bits
		switch (rc & 0x7f)										// process based on message type
		{
		case FAX_FCF_CFR:										//获取证实信息，进入传真页发送阶段
			Display_Msg(pFaxOp, 28);
            //准备一页数据的发送
            ResetEcmSendPara(pFaxOp, 256);

            if (PageSendHandler(pCh, Fax_Page_HaveNextPage))
            {
                PageSendHandler(pCh, Fax_Page_Start);
				//+++start+++	added by xxh for T6
				pFaxOp->nPageStep = Fax_Page_LoadPage;
				next_substat(pFaxOp);
				return S_FAX_ROUND;	

            }
            else
            {
                return S_FAX_PhaseE;
            }			
		default:
			return Fax_DcsTimes(pFaxOp);	
			//Set_SubStat(pFaxOp,Fax_Step_0);	//这里存在状态死循环
			//return S_FAX_ROUND;
		}
        return S_FAX_ROUND;
		
	//+++start+++	added by xxh for T6
	case Fax_Step_4:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			//DbgPrint("#%d LoadOk", pCh->nAppCh);
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6

    }

    return S_FAX_ROUND;
}

//进入页面发送阶段，多页、单页、错误帧重传都得在这里完成
//目前只有单页发送功能，多页和错误重传需要后期完善
int Fax_V34_PhaseC(PCH_INFO pCh)
{
    int i;
	DWORD k=0;
    PFAX_OP pFaxOp = &pCh->FaxOp;
	DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
		//更改状态信息，不是必须是否与Step1合并
        Display_Msg(pFaxOp, 29);								// update the status
        pFaxOp->page_offset = 0;

        next_substat(pFaxOp);

        return S_FAX_ROUND;
   case Fax_Step_1:

		//<DLE><pri>让DCE转到主信道的命令，一定要写
		{
			//切换DCE的工作模式，发送普通的握手信号和发送文件数据两个是完全不同的
			//一定要区分开来
			HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, DLE);
			HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, T31_PRI);

			start_wait(pFaxOp, ClockCount, FAX_TimeOut4000);
			next_substat(pFaxOp);
			return S_FAX_ROUND;
		}

    case Fax_Step_2:
		//读取DCE的回复消息，<DLE><pri><DLE><p/crate>
		//<p/crate>是真正开始传真的传输速率
		{
       		unsigned char cPairCmd;
			char cRtn;
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);

			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;
				return S_FAX_Reset;
			}
			else if(cRtn == 1 || cRtn == 3)
				return S_FAX_ROUND;

			if(cPairCmd >= T31_C12 && cPairCmd <= T31_P336)
			{
				//这里speed跟V17里不一样，V17是速率的代号，这里直接就是速率'
				//如果降速，则重发次数清0
				if(AnalyzeSpeed(cPairCmd) != pFaxOp->speed)
					pFaxOp->EcmTab.nRSTimes = 0;
				pFaxOp->speed = AnalyzeSpeed(cPairCmd);
				pFaxOp->nextspeed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
				//FaxPrintf("Current page send speed %d",pFaxOp->speed);
				next_substat(pFaxOp);
				next_substat(pFaxOp);
			}
            return S_FAX_ROUND;
		}
    case Fax_Step_3:
		//初始化一些参数，显示传输速率，专门一步是不是很必要？
		pFaxOp->bFaxToPhone = 0; 

		sprintf(pFaxOp->msgbuf,"V.34 speed %d",pFaxOp->speed); 

		next_substat(pFaxOp);
		//DbgPrint("SCh=%04d V34_PhaseC In", pCh->nAppCh);
		return S_FAX_ROUND;


    case Fax_Step_4:
		//保留14个字节，防止将管道写满无法进行下一步操作
        if ((i = HwGetTxBufRemain(pCh->nBId, pCh->nBCh)) < 14) 
		{
			break;
		}

		i = pFaxOp->pagelen > (i - 12) ? (i - 12) : pFaxOp->pagelen;
		
        HwWriteTxBuf(pCh->nBId, pCh->nBCh, i, (PCHAR)pFaxOp->ImagTag.pvImagBuf + pFaxOp->page_offset);

        pFaxOp->pagelen  -= i;

        pFaxOp->page_offset += i;

        sprintf(pFaxOp->MsgBuf, "file%d  page%d  paglen=%d speed=%d", pFaxOp->curFileNum, pFaxOp->page_count, pFaxOp->pagelen,pFaxOp->speed);

        if (pFaxOp->pagelen == 0)
        {
            pFaxOp->waittimes = 0;

			HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, 0x10);
			HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, 0x03);	

			start_wait(pFaxOp, ClockCount, FAX_TimeOut300);
			next_substat(pFaxOp);
//			DbgPrint("SCh=%04d V34_PhaseC Out", pCh->nAppCh);
            return S_FAX_ROUND;

        }

        return S_FAX_ROUND;

	case Fax_Step_5:
		if (!Fax_TimeOut(pFaxOp, ClockCount))
  			return S_FAX_ROUND;

		//切换DCE的工作模式，发送普通的握手信号和发送文件数据两个是完全不同的
		//一定要区分开来
		HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)DLE);
		HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, T31_CTRL);	

		pFaxOp->nHighSpeed = 0;
		pFaxOp->nLowSpeed = 0;

		next_substat(pFaxOp);
		return S_FAX_ROUND;				

	
	case Fax_Step_6:
		//读取DCE的回复消息
		//数据组合: <DLE><CTRL><DLE><prate><DLE><crate>
		//下面的判断是否太过简单了？
		{
			unsigned char cPairCmd;
			char cRtn;
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);

			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;
				return S_FAX_Reset;
			}
			else if(cRtn == 1)
				return S_FAX_ROUND;
			else if(cRtn == 3)
			{
				PageSendHandler(pCh, Fax_Page_End);
				
				return S_FAX_SendPPS;			
			}

			if(pFaxOp->nHighSpeed == 0)
				pFaxOp->nHighSpeed = AnalyzeSpeed(cPairCmd);
			else 
			{
				pFaxOp->nLowSpeed = AnalyzeSpeed(cPairCmd);

				PageSendHandler(pCh, Fax_Page_End);
				
				return S_FAX_SendPPS;
			}	
			return S_FAX_ROUND;
		}
    }

    return S_FAX_ROUND;
}

//发送PPS，告诉接收端这一页传输完了，是否需要重传某些帧，是否需要转到下一页，
//还是传输结束都由这里控制
int Fax_V34_Send_PPS(PCH_INFO pCh)
{
	int i;
	UCHAR uc[10];
    PFAX_OP pFaxOp = &pCh->FaxOp;
    PFAX_ECM pFaxEcm = &pFaxOp->EcmTab;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
    //int nFrame;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag = FALSE;        // dle not seen yet
        pFaxOp->msg.hmsg.len = 0;        // initialize length
        pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;    // .. and next receive pointer

        Display_Msg(pFaxOp, 40);

        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_PPS | 0x80;

        if (pFaxOp->EcmTab.ucPartialFlag == For_Page) //表示
        {
            ClearPartialMem(pFaxOp);
            PageSendHandler(pCh, Fax_Page_DoI);

            if (PageSendHandler(pCh, Fax_Page_HaveNextPage))
			{
				if(pFaxOp->bNextPageDif)
					pFaxOp->msg.hmsg.data[0] = FAX_FCF_MPS | 0x80; //由是否有下一页来决定
				else
					pFaxOp->msg.hmsg.data[0] = FAX_FCF_EOM | 0x80; //由是否有下一页来决定
			}
            else
                pFaxOp->msg.hmsg.data[0] = FAX_FCF_EOP | 0x80;
        }
        else
        {
            pFaxOp->msg.hmsg.data[0] = 0;
        }

        uc[1] = pFaxOp->page_count;       //一共只有1也页，而且没有超过255包数据

        uc[2] = pFaxOp->EcmTab.nBlockNO;

        uc[3] = (pFaxOp->EcmTab.nFrameNO == 0) ? 0 : (pFaxOp->EcmTab.nFrameNO - 1); //这里需要做文章

        pFaxOp->nMsgLen = 1;

        for (i = 1; i < 4; i++)
        {
            pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = uc[i];

			//所有的HDLC在碰到数据内容为0x10时需要补上一个0x10
            if (uc[i] == 0x10)
            {
                pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = 0x10;
            }
        }

        pFaxOp->msg.hmsg.addr  = FAX_ADDR;     // set the address field

        pFaxOp->msg.hmsg.ctl_fld = FAX_CTL | FINAL;    // .. and the control field

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = DLE;

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = ETX;


        Reverse_Bytes(pFaxOp->msg.cmsg, 4);

		start_wait(pFaxOp, ClockCount, FAX_TimeOut400);

        next_substat(pFaxOp);

        return S_FAX_ROUND;
	case Fax_Step_1:
		if (!Fax_TimeOut(pFaxOp, ClockCount))
			return S_FAX_ROUND;
		HwWriteTxBuf(pCh->nBId, pCh->nBCh,3 + pFaxOp->nMsgLen,(char *)pFaxOp->msg.cmsg);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
		next_substat(pFaxOp);
		return S_FAX_ROUND;
    case Fax_Step_2:	
        rc = Read_Hmsg(pCh);
        if (rc == -1)
        {
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        }
		else
			return S_FAX_ROUND;

	case Fax_Step_3:		
        //if (rc == S_FAX_OK)
        {
            pFaxOp->waittimes = 0; //clear resend timer
            rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

            switch (rc & 0x7f)   // process based on message type
            {
            case FAX_FCF_RNR:  //added by xxh for song yao qiu gai de
                pFaxOp->nMCFTimes = 0; //三次重发
                pFaxOp->dwRRT5 = ClockCount; //added by xxh for 240D for Fax, 2008.2.28
                return S_FAX_RNR_RR;
            case FAX_FCF_MCF:  // message confirmation
            case FAX_FCF_PIP:
                ResetEcmSendPara(pFaxOp, 256);

                if (pFaxEcm->ucPartialFlag == For_Page)
                {
                    PageSendHandler(pCh, Fax_Page_PlusPage);
					if(!pFaxOp->bNextPageDif)
						//return S_FAX_PhaseB;
						return S_FAX_SendDCS;
						//return S_FAX_V34_PhaseV8;
                    if (PageSendHandler(pCh, Fax_Page_Start))
                    {
						pFaxOp->nPageStep = Fax_Page_LoadPage;
						Set_SubStat(pFaxOp,Fax_Step_7);
						return S_FAX_ROUND;
                    }
                    else
                    {
                        pFaxOp->ucFaxEnd = 1;
                        pFaxOp->fax_error = 0;
                        PageSendHandler(pCh, Fax_Page_Reset);
                        return S_FAX_PhaseE; //发送 EOP 后，报文证实
                    }
                }
                else
                {
					//+++start+++ changed by netwolf for 统一内存大小,2010,12.03
#ifdef CODEC_WITH_BLOCKS
					if (pFaxOp->bFlag == FAX)
					{
#endif
						if (!PartialPageHandle(pFaxOp))
						{
							return S_FAX_Reset;
						}
						return S_FAX_PhaseC;
#ifdef CODEC_WITH_BLOCKS
					}
					else
					{
						pFaxOp->nPageStep = Fax_Page_LoadBlock;
						Set_SubStat(pFaxOp,Fax_Step_7);
						return S_FAX_ROUND;	
					}
#endif
					//+++ end +++ changed by netwolf for 统一内存大小,2010,12.03
                }

                break;

            

            case FAX_FCF_PPR:
                EcmAnalyzePPR(pFaxOp);  //分析对方的反馈

				//V.34只存在ERR，无CTR，当速度降到最低无法再降时才会发ERR
				//重传次数过多或已经降到4800还需要重传时，需要发送ERR

				pFaxOp->EcmTab.nRSTimes++;

                if (pFaxOp->speed == 4800 && pFaxOp->EcmTab.nRSTimes >= 3)
                {
                    pFaxOp->waittimes  = 0;

                    return S_FAX_EOR_ERR;
                }
                return S_FAX_RepeatECMPage; //进行数据重发

            default:
                return S_FAX_Reset;
            }
            
        }

		return S_FAX_ROUND;
		
	//+++start+++	added by xxh for T6
	case Fax_Step_7:		//by xxh for T6
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }


    return S_FAX_ROUND;
}

int Fax_V34_RepeatData(PCH_INFO pCh)
{
    int i;
    PUCHAR puc = NULL;
	
    PFAX_OP pFaxOp = &pCh->FaxOp;
	DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
    
	switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 41);                   // update the status
        pFaxOp->page_offset = 0;
        next_substat(pFaxOp);
        return S_FAX_ROUND;

	case Fax_Step_1:
		//write <DLE><pri>
		{
			HwWriteTxBuf_C(pCh->nBId,pCh->nBCh,DLE);
			HwWriteTxBuf_C(pCh->nBId,pCh->nBCh,T31_PRI);

			next_substat(pFaxOp);
			return S_FAX_ROUND;
		}
	case Fax_Step_2:
		{
			unsigned char cPairCmd;
			char cRtn;
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);
			
			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;
				return S_FAX_Reset;
			}
			else if(cRtn == 1 || cRtn == 3)
				return S_FAX_ROUND;

			if(cPairCmd >= T31_C12 && cPairCmd <= T31_P336)
			{
				rc = S_FAX_OK; 
				pFaxOp->speed = AnalyzeSpeed(cPairCmd);
				//FaxPrintf("Current page send speed %d",pFaxOp->speed);
				//如果下一个速度与预设的不一致，则说明速度已经有改变过了，不需要另外改变
				if(pFaxOp->nextspeed != AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed)) || pFaxOp->speed == 4800)
				{
					pFaxOp->nextspeed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
				}//否则需要设置速率
				else if(pFaxOp->EcmTab.nRSTimes % 3 == 2 && pFaxOp->speed > 4800)
				{
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,DLE);						
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,GetNextSpeed_T31(pFaxOp->speed));
					//pFaxOp->speed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
					//pFaxOp->nextspeed = AnalyzeSpeed(GetNextSpeed_T31(pFaxOp->speed));
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,DLE);					
					HwWriteTxBuf_C(pCh->nBId, pCh->nBCh,T31_PPH);	
				}

				next_substat(pFaxOp);
				return S_FAX_ROUND;
			}
			
			return S_FAX_ROUND;
		}
    case Fax_Step_3:
        {
            next_substat(pFaxOp);            

            EcmMoveRsPack(pFaxOp);
            pFaxOp->EcmTab.nRSOffset = 0;
            pFaxOp->pagelen = pFaxOp->EcmTab.nRSBufLen;
            return S_FAX_ROUND;
        }
		
    case Fax_Step_4:

        if ((i = HwGetTxBufRemain(pCh->nBId, pCh->nBCh)) < 14) break;

        i = pFaxOp->pagelen > (i - 14) ? (i - 14) : pFaxOp->pagelen;

        HwWriteTxBuf(pCh->nBId, pCh->nBCh, i, (PCHAR)pFaxOp->EcmTab.pucRSBuf + pFaxOp->page_offset);

        pFaxOp->page_offset += i;

        pFaxOp->pagelen  -= i;

        sprintf(pFaxOp->MsgBuf, "file%d page%d resend len=%d",
                pFaxOp->curFileNum, pFaxOp->page_count, pFaxOp->pagelen);

        if (pFaxOp->pagelen == 0)
        {
            pFaxOp->waittimes = 0;
            ClearEcmRSBuf(pFaxOp);//销毁重发队列数据

            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)DLE);
            HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, ETX);


			start_wait(pFaxOp, ClockCount, FAX_TimeOut300);

			next_substat(pFaxOp);
            return S_FAX_ROUND;

        }

        return S_FAX_ROUND;

	case Fax_Step_5:
		if (!Fax_TimeOut(pFaxOp, ClockCount))
  			return S_FAX_ROUND;

		//切换DCE的工作模式，发送普通的握手信号和发送文件数据两个是完全不同的
		//一定要区分开来
		HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, (char)DLE);
		HwWriteTxBuf_C(pCh->nBId, pCh->nBCh, T31_CTRL);	

		pFaxOp->nHighSpeed = 0;
		pFaxOp->nLowSpeed = 0;

		next_substat(pFaxOp);
		return S_FAX_ROUND;	
		
	case Fax_Step_6:
		{
			unsigned char cPairCmd;
			char cRtn;
			cRtn = read_pair_commond(pCh,FAX_TimeOut32000,cPairCmd);

			if(cRtn == 0)
			{
				pFaxOp->bFaxToPhone = 1;
				pFaxOp->nFaxEndReason = Fax_End_Dsp_Fail;
				return S_FAX_Reset;
			}
			else if(cRtn == 1)
				return S_FAX_ROUND;
			else if(cRtn == 3)
			{
				PageSendHandler(pCh, Fax_Page_End);
				
				return S_FAX_SendPPS;
			}
		
			if(pFaxOp->nHighSpeed == 0)
				pFaxOp->nHighSpeed = AnalyzeSpeed(cPairCmd);
			else 
			{
				pFaxOp->nLowSpeed = AnalyzeSpeed(cPairCmd);

				PageSendHandler(pCh, Fax_Page_End);
				
				return S_FAX_SendPPS;
			}

			return S_FAX_ROUND;
		}
    }

    return S_FAX_ROUND;
}
int Fax_V34_Send_EOR(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
	UCHAR uc[10];
	int i;
    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        Display_Msg(pFaxOp, 44);
        ResetEcmSendPara(pFaxOp, 256);

        pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_EOR | 0x80;  // .. and fax control field
		pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;    // .. and next receive pointer

		//V.34情况下一帧错，整页错，所以没必要判断是否该页有多块
        if (PageSendHandler(pCh, Fax_Page_HaveNextPage))
            pFaxOp->msg.hmsg.data[0] = FAX_FCF_MPS | 0x80; //由是否有下一页来决定
        else
            pFaxOp->msg.hmsg.data[0] = FAX_FCF_EOP | 0x80;


        uc[1] = pFaxOp->page_count;       //一共只有1也页，而且没有超过255包数据

        uc[2] = pFaxOp->EcmTab.nBlockNO;

        uc[3] = (pFaxOp->EcmTab.nFrameNO == 0) ? 0 : (pFaxOp->EcmTab.nFrameNO - 1); //这里需要做文章

        pFaxOp->nMsgLen = 1;

        for (i = 1; i < 4; i++)
        {
            pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = uc[i];

			//所有的HDLC在碰到数据内容为0x10时需要补上一个0x10
            if (uc[i] == 0x10)
            {
                pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = 0x10;
            }
        }

        pFaxOp->msg.hmsg.addr  = FAX_ADDR;     // set the address field

        pFaxOp->msg.hmsg.ctl_fld = FAX_CTL | FINAL;    // .. and the control field

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = DLE;

        pFaxOp->msg.hmsg.data[pFaxOp->nMsgLen++] = ETX;

		Reverse_Bytes(pFaxOp->msg.cmsg, 4);
		
        start_wait(pFaxOp, ClockCount, FAX_TimeOut400);

        next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_1:
        if (!Fax_TimeOut(pFaxOp, ClockCount))  
			return S_FAX_ROUND;

		HwWriteTxBuf(pCh->nBId, pCh->nBCh, 3 + pFaxOp->nMsgLen, (char*) pFaxOp->msg.cmsg);

		start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);

		next_substat(pFaxOp);

        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
            return Fax_WaitTimes(pFaxOp, Fax_Step_0, Fax_End_Send_Frame, S_FAX_Reset);
        else 
            return S_FAX_ROUND;

    case Fax_Step_3:

		pFaxOp->waittimes = 0; //clear resend timer
		rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

		switch (rc)   // process based on message type
		{
			case FAX_FCF_ERR:
				ResetEcmSendPara(pFaxOp, 256);


				ClearPartialMem(pFaxOp);
				PageSendHandler(pCh, Fax_Page_PlusPage);

				if (PageSendHandler(pCh, Fax_Page_Start))
				{
					//+++start+++	added by xxh for T6
					pFaxOp->nPageStep = Fax_Page_LoadPage;
					Set_SubStat(pFaxOp,Fax_Step_7);
					return S_FAX_ROUND;		
					//+++end+++		added by xxh for T6
				}
				else
				{
					pFaxOp->ucFaxEnd = 1;
					PageSendHandler(pCh, Fax_Page_Reset);
					return S_FAX_PhaseE; //发送 EOP 后，报文证实
				}


			default:

				ResetEcmSendPara(pFaxOp, 256);


				ClearPartialMem(pFaxOp);
				PageSendHandler(pCh, Fax_Page_PlusPage);
				if (PageSendHandler(pCh, Fax_Page_Start))
				{
					pFaxOp->nPageStep = Fax_Page_LoadPage;
					Set_SubStat(pFaxOp,Fax_Step_7);
					return S_FAX_ROUND;		

				}
				else
				{
					pFaxOp->ucFaxEnd = 1;
					PageSendHandler(pCh, Fax_Page_Reset);
					return S_FAX_PhaseE; //发送 EOP 后，报文证实
				}

		}

	//+++start+++	added by xxh for T6
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    }

	return S_FAX_ROUND;
}
int Fax_V34_Send_RR(PCH_INFO pCh)
{
    PFAX_OP  pFaxOp = &pCh->FaxOp;
    PFAX_ECM pFaxEcm = &pFaxOp->EcmTab;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag = FALSE;        // dle not seen yet
        pFaxOp->msg.hmsg.len = 0;        // initialize length
        pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;    // .. and next receive pointer

        Display_Msg(pFaxOp, 40);
        pFaxOp->msg.hmsg.fax_ctl_fld =   FAX_FCF_RR;
        pFaxOp->msg.hmsg.addr        =   FAX_ADDR;                // set the address field
        pFaxOp->msg.hmsg.ctl_fld     =   FAX_CTL | FINAL;   // .. and the control field
        pFaxOp->msg.hmsg.data[0]  =   DLE;     // .. add DLE
        pFaxOp->msg.hmsg.data[1]  =   ETX;     // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);      // reverse the bits
        next_substat(pFaxOp);
        start_wait(pFaxOp, ClockCount, FAX_TimeOut280); //added by xxh for 40ms to 24ms, 2005.12.07
        return S_FAX_ROUND;

    case Fax_Step_1:

        if (!Fax_TimeOut(pFaxOp, ClockCount))
			return S_FAX_ROUND;

        HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
		start_wait(pFaxOp, ClockCount, FAX_TimeOut6000);
        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_2:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            if (pFaxOp->nMCFTimes++ < 3)
            {
                pFaxOp->SubStat = 0;
                pFaxOp->bFaxToPhone = 0;
                return S_FAX_ROUND;
            }

            pFaxOp->bFaxToPhone  = 1;

            pFaxOp->nFaxEndReason = Fax_End_Send_RR; //added by xxh for 240D for Fax, 2008.2.28
            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

    case Fax_Step_3:

		pFaxOp->waittimes = 0; //clear resend timer
		rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

		switch (rc & 0x7f)   // process based on message type
		{
			case FAX_FCF_RNR:  //added by xxh for song yao qiu gai de
				pFaxOp->nMCFTimes = 0; //三次重发
				//+++start+++ added by xxh for 240D for Fax, 2008.2.28

				if ((DWORD)(ClockCount - pFaxOp->dwRRT5) > FAX_TimeOut60000)
				{
					pFaxOp->bFaxToPhone  = 1;
					pFaxOp->nFaxEndReason = Fax_End_RR_T5;
					return S_FAX_Reset;
				}

				//+++end+++  added by xxh for 240D for FAx, 2008.2.28
				return S_FAX_RNR_RR;

			case FAX_FCF_MCF:  // message confirmation
			case FAX_FCF_PIP:
			case FAX_FCF_ERR:
			case FAX_FCF_PIN:
				ResetEcmSendPara(pFaxOp, 256);

				if (pFaxEcm->ucPartialFlag == For_Page)
				{
					PageSendHandler(pCh, Fax_Page_PlusPage);                    

					if (PageSendHandler(pCh, Fax_Page_Start))
					{
						//+++start+++	added by xxh for T6
						pFaxOp->nPageStep = Fax_Page_LoadPage;		//by xxh for T6
						Set_SubStat(pFaxOp,Fax_Step_7);
						return S_FAX_ROUND;	
					}
					else
					{
						pFaxOp->ucFaxEnd = 1;
						pFaxOp->fax_error = 0;
						PageSendHandler(pCh, Fax_Page_Reset);
						return S_FAX_PhaseE; //发送 EOP 后，报文证实
					}
				}
				else
				{
					//+++start+++ changed by netwolf for 统一内存大小,2010,12.03
#ifdef CODEC_WITH_BLOCKS
					if (pFaxOp->bFlag == FAX)
					{
#endif
						if (!PartialPageHandle(pFaxOp))
						{
							return S_FAX_Reset;
						}
						return S_FAX_PhaseC;
#ifdef CODEC_WITH_BLOCKS
					}
					else
					{
						pFaxOp->nPageStep = Fax_Page_LoadBlock;
						Set_SubStat(pFaxOp,Fax_Step_7);
						return S_FAX_ROUND;	
					}
#endif
					//+++ end +++ changed by netwolf for 统一内存大小,2010,12.03
				}
				break;
			default:
				return S_FAX_ROUND;
		}

		return S_FAX_ROUND;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:		//by xxh for T6
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6
    default:
        return S_FAX_ROUND;
    }
	return S_FAX_ROUND;
}
int Fax_V34_Send_MPS_FAX_EOP_DCN(PCH_INFO pCh)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;    
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime; 

    switch (pFaxOp->SubStat)
    {
    case Fax_Step_0:
        pFaxOp->chDleFlag = FALSE;        // dle not seen yet
        pFaxOp->msg.hmsg.len = 0;                               // initialize length
        pFaxOp->nxtchar = (char*) pFaxOp->msg.cmsg;             // .. and next receive pointer

        switch (pFaxOp->FaxStat)
        {
        case S_FAX_NextPage:
            Display_Msg(pFaxOp, 32);
            start_wait(pFaxOp, ClockCount, FAX_TimeOut800);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_MPS | 0x80;              // .. and fax control field
            break;

        case S_FAX_AllSent:
            Display_Msg(pFaxOp, 33);
            pFaxOp->fax_error = 0;
            pFaxOp->ucFaxEnd = 1; //added by xxh for 软传真支持4路, 2004.2.9
            start_wait(pFaxOp, ClockCount, FAX_TimeOut800);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_EOP | 0x80;              // .. and fax control field
            break;

        case S_FAX_PhaseE:
            Display_Msg(pFaxOp, 34);
            start_wait(pFaxOp, ClockCount, FAX_TimeOut280);//added by xxh for 40ms to 24ms, 2005.12.07
            pFaxOp->msg.hmsg.fax_ctl_fld = FAX_FCF_DCN | 0x80;              // .. and fax control field
            break;
        }

        pFaxOp->msg.hmsg.addr			= FAX_ADDR;             // set the address field
        pFaxOp->msg.hmsg.ctl_fld		= FAX_CTL | FINAL;		// .. and the control field
        pFaxOp->msg.hmsg.data[0]		= DLE;                  // .. add DLE
        pFaxOp->msg.hmsg.data[1]		= ETX;                  // .. and ETX
        Reverse_Bytes(pFaxOp->msg.cmsg, 3);						// reverse the bits

        next_substat(pFaxOp);
        return S_FAX_ROUND;

    case Fax_Step_1:
        if (Fax_TimeOut(pFaxOp, ClockCount))
        {
            next_substat(pFaxOp);
        }

        return S_FAX_ROUND;

    case Fax_Step_2:

        HwWriteTxBuf(pCh->nBId, pCh->nBCh, 5, (char*)pFaxOp->msg.cmsg);
        next_substat(pFaxOp);

        if (pFaxOp->FaxStat == S_FAX_PhaseE)
            Set_SubStat(pFaxOp,Fax_Step_5);
        else
        {
			start_wait(pFaxOp, ClockCount, FAX_TimeOut3600);
            next_substat(pFaxOp);
            return S_FAX_ROUND;
        }
		
        return S_FAX_ROUND;
        
	case Fax_Step_3:
        rc = Read_Hmsg(pCh);

        if (rc == -1)
        {
            //+++start+++ added by xxh for 软传真支持4路, 2004.2.9
            if (rc == S_FAX_Reset)
            {
                if (pFaxOp->FaxStat == S_FAX_AllSent)
                    return S_FAX_PhaseE;
                else if (pFaxOp->FaxStat == S_FAX_NextPage)
                {
                    if (pFaxOp->waittimes++ < 3)
                    {
                        pFaxOp->SubStat = 0;
                        return S_FAX_ROUND;
                    }
                }
            }

            //+++end+++   added by xxh for 软传真支持4路, 2004.2.9
            pFaxOp->bFaxToPhone = 1;

            pFaxOp->nFaxEndReason = Fax_End_Rcv_Frame;//added by xxh for Fax Fail Reason, 2008.1.4

            return S_FAX_Reset;
        }
        else
            return S_FAX_ROUND;

	case Fax_Step_4:
		rc = Reverse_Byte(pFaxOp->msg.hmsg.fax_ctl_fld);          // reverse the bits

		switch (rc & 0x7f)          // process based on message type
		{
		case FAX_FCF_MCF:              // message confirmation
		case FAX_FCF_PIP:

			if (pFaxOp->FaxStat == S_FAX_NextPage)
			{
				PageSendHandler(pCh, Fax_Page_Start);
				//++=start+++	added by xxh for T6
				pFaxOp->nPageStep = Fax_Page_LoadPage;
				Set_SubStat(pFaxOp,Fax_Step_7);
				return S_FAX_ROUND;
				//+++end+++		added by xxh for T6
			}
			else
			{
				//add by mjb 2001.11.14
				if (pFaxOp->bhangup)
					return S_FAX_PhaseE; //发送 EOP 后，报文证实
				else
				{
					Display_Msg(pFaxOp, 2);
					return S_FAX_Wait; //不挂机
				}
			}

        default:
            return S_FAX_PhaseE;
        }
		return S_FAX_ROUND;
    case Fax_Step_5:
        {
			char szCmdInfo[3];
			szCmdInfo[0] = DLE;
			szCmdInfo[1] = T31_EOT;
			szCmdInfo[2] = 0;
			rc = wait_for(pCh, szCmdInfo, FAX_OK, FAX_ERR, FAX_TimeOut2000);//detect terminal

			if (rc == S_FAX_OK)
			{
				next_substat(pFaxOp);
				return S_FAX_ROUND;
			}

			return S_FAX_ROUND;
		}

    case Fax_Step_6:
		rc = wait_for(pCh, "\r\nATH\r\n", FAX_OK, FAX_ERR, FAX_TimeOut2000);//hang up

		if (rc == S_FAX_OK)
			return S_FAX_Reset;
   
		return rc;
	//+++start+++	added by xxh for T6
	case Fax_Step_7:
		if(pFaxOp->nPageStep == Fax_Page_Idle)
		{
			return S_FAX_PhaseC;
		}
		return S_FAX_ROUND;
	//+++end+++		added by xxh for T6     
	default:
        return S_FAX_PhaseE;
    }

    return S_FAX_ROUND;
}
//+++ end +++ for send v34

char read_pair_commond(PCH_INFO pCh,int wait,unsigned char& cCmd)
{
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;
	WORD	wEndFlag = pFaxOp->chDlePairFlag;
	char c;
    switch (pFaxOp->SubSubStat)
    {
    case 0:
		start_wait(pFaxOp, ClockCount, wait);
	
		while (1)
		{
		   if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &c) == 0)
			  break;

		   if(wEndFlag == 1)
		   {
			   cCmd = c;
			   pFaxOp->chDlePairFlag = 0;
			   return 2;
		   }
			else  if(c == DLE)
			   wEndFlag = 1;
			else if(c != DLE && wEndFlag != 1)
			{
				if(wEndFlag == 2 && c == 0x13)
				{
					cCmd = c;
					pFaxOp->b[0] = (char)0xFF;
					pFaxOp->b[1] = c;
					pFaxOp->len = 2;
					pFaxOp->chDlePairFlag = 0;
					return 3;
				}
				if((unsigned char)c == 0xFF)
					wEndFlag = 2;
				else
					wEndFlag = 0;
			}

		}
		
		pFaxOp->chDlePairFlag = wEndFlag;
		
		pFaxOp->SubSubStat++;

		return 1;

	case 1:
		if (Fax_TimeOut(pFaxOp, ClockCount))
		{
			pFaxOp->chDlePairFlag = 0;
			return 0;
		}

		while (1)
		{
		   if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &c) == 0)
			  break;

		   if(wEndFlag == 1)
		   {
			   pFaxOp->SubSubStat = 0;
			   cCmd = c;
			   pFaxOp->chDlePairFlag = 0;
			   return 2;
		   }
			else  if(c == DLE)
			   wEndFlag = 1;
			else if(c != DLE && wEndFlag != 1)
			{
				if(wEndFlag == 2 && c == 0x13)
				{
					cCmd = c;
					pFaxOp->b[0] = (char)0xFF;
					pFaxOp->b[1] = c;
					pFaxOp->len = 2;
					pFaxOp->chDlePairFlag = 0;
					return 3;
				}
				if((unsigned char)c == 0xFF)
					wEndFlag = 2;
				else
					wEndFlag = 0;
			}
		}

		pFaxOp->chDlePairFlag = wEndFlag;

		return 1;
	}

	return 1;
}
int wait_for_DCEData(PCH_INFO pCh,char *s1, char *s2, char *pOutBuf,int wait, int nMaxLen)
{
    char    c;                               // modem and line status
    PFAX_OP pFaxOp = &pCh->FaxOp;
    DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;//added by xxh for 40ms to 24ms, 2005.12.07
	WORD	wEndFlag = 0;
	int		nStrStart = 0;
	char	*pStrDest = NULL;
	const char szConnect[] = "CONNECT";
	if(nMaxLen < 0 || nMaxLen > 40)
		return -1;

	//linux下修改常量参数会导致崩溃，所以这里复制一下。
	char szTemps1[100]="";
	strcpy(szTemps1,s1);
	s1=szTemps1;

	//修改提前
	if(strstr(s1,"*"))
		s1[(int)(strchr(s1,'*')-s1)] = 0;

    switch (pFaxOp->SubSubStat)
    {
    case 0:


        start_wait(pFaxOp, ClockCount, wait);

        pFaxOp->len = nMaxLen;					
		

        memset(pFaxOp->b, ' ', pFaxOp->len);                        // ..clear to blanks

        pFaxOp->b[pFaxOp->len] = 0;                                 // ..and make into a string

		
        while (1)
        {
            if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &c) == 0)
                break;

			if(pFaxOp->b[pFaxOp->len - 1] == ' ' && (c == 0x0d || c == 0x0a)) continue;

            memmove(pFaxOp->b, pFaxOp->b + 1, pFaxOp->len - 1);           // shift buffer up by one

            pFaxOp->b[pFaxOp->len - 1] = c;                         // put in new character
			
            if ((pStrDest = strstr(pFaxOp->b, s1)) && c == 0x0d)                      // q. find response string #1?
            {     
				nStrStart = pStrDest - pFaxOp->b;
				if(pOutBuf != NULL)
				{
					memmove(pOutBuf,pFaxOp->b + nStrStart,pFaxOp->len - nStrStart);
					pOutBuf[pFaxOp->len - nStrStart] = 0;
				}
				return 1;
            }

            if (strstr(pFaxOp->b, s2))                      // q. find response string #2?
            { 
                pFaxOp->bFaxToPhone = 1;

				pFaxOp->nFaxEndReason = Fax_End_No_Carrier;

                return  S_FAX_Reset;                             // a. yes .. quit and return                         // a. yes .. quit and return
            }

			//+++start+++ added by netwolf for v.8,2010.11.11
			//测试发现DCE在V.8阶段有时不完全按逻辑来，只有判断CONNECT才是最可靠的
			if(strstr(pFaxOp->b,szConnect))
			{
				return 2;
			}
			//+++ end +++ added by netwolf for v.8,2010.11.11
        }

        pFaxOp->SubSubStat++;

        return S_FAX_ROUND;

    case 1:
        //if(ClockCount-pFaxOp->start_time > pFaxOp->wait_time)

        if (Fax_TimeOut(pFaxOp, ClockCount)) //support ECM
        {

            pFaxOp->bFaxToPhone = 0;

            //+++end+++added by xxh for 软传真支持4路, 2004.2.9

			sprintf(pFaxOp->MsgBuf, "%d %d OutTime==%s ErrCode=%d",
					pFaxOp->FaxStat, pFaxOp->SubStat, pFaxOp->b, pFaxOp->bFaxToPhone);
			//FaxPrintf(pFaxOp->MsgBuf);
			//+++start+++ added by netwolf for test
			 if (pFaxOp->FaxStat == S_FAX_Init)
			 {
				 strcpy(pFaxOp->msgbuf,"");
				 pFaxOp->SubSubStat = 0;
				 return S_FAX_Init;
			 }
			 //+++ end +++ added by netwolf for test
            return S_FAX_Reset;
        }

        while (1)
        {
            if (HwReadRxBuf(pCh->nBId, pCh->nBCh, 1, &c) == 0)
                break;

			if(pFaxOp->b[pFaxOp->len - 1] == ' ' && (c == 0x0d || c == 0x0a)) continue;

            memmove(pFaxOp->b, pFaxOp->b + 1, pFaxOp->len - 1);           // shift buffer up by one

            pFaxOp->b[pFaxOp->len - 1] = c;									// put in new character

            if ((pStrDest = strstr(pFaxOp->b, s1)) && c == 0x0d)                      // q. find response string #1?
            {     
				nStrStart = pStrDest - pFaxOp->b;
				if(pOutBuf != NULL)
				{
					memmove(pOutBuf,pFaxOp->b + nStrStart,pFaxOp->len - nStrStart);
					pOutBuf[pFaxOp->len - nStrStart] = 0;
				}

				return 1;
            }

            if (strstr(pFaxOp->b, s2))                      // q. find response string #2?
            { 
                pFaxOp->bFaxToPhone = 1;

				pFaxOp->nFaxEndReason = Fax_End_No_Carrier;

                return  S_FAX_Reset;                             // a. yes .. quit and return                         // a. yes .. quit and return
            }

			//+++start+++ added by netwolf for v.8,2010.11.11
			//测试发现DCE在V.8阶段有时不完全按逻辑来，只有判断CONNECT才是最可靠的
			if(strstr(pFaxOp->b,szConnect))
			{
				return 2;
			}
			//+++ end +++ added by netwolf for v.8,2010.11.11

        }
    }

    return S_FAX_ROUND;
} 

//解析<DLE><xxx>命令对，主要是调试用，调试后将取消该函数
char* Fax_V34_AnalyzePairSymbols(PCH_INFO pCh,char cSymbol1,char cSymbol2)
{

	PFAX_OP pFaxOp = &pCh->FaxOp;
	DWORD ClockCount = *(pCh->pdwHwIntCnt) / FAX_IntTime;

	int nSpeed = 0;
	
	if(cSymbol1 != DLE)		//not pair symbols
		return NULL;

	sprintf(szRtStr,"Ch %d,State %d,Step %d :",pCh->nBCh,pFaxOp->FaxStat,pFaxOp->SubStat);
	switch(cSymbol2)
	{
	case DLE:				//<DLE><DLE> single <DLE> in data stream not commond
		strcat(szRtStr," DLE");
		break;
	case T31_SUB:			//26 <DLE><SUB> two <DLE> in data stream not commond
		break;
	case T31_DC1:			//17
		strcat(szRtStr,"enable flow control ");
		break;
	case T31_DC2:			//18
		break;
	case T31_DC3:			//19
		strcat(szRtStr,"disable flow control ");
		break;
	case ETX:				//<DLE><ETX>end of stream
		strcat(szRtStr,"End of HDLC frame w/o detected FCS error ");	
		break;
	case T31_FERR:			//7
		strcat(szRtStr,"End of HDLC frame with FCS error ");
		break;
	case T31_EOT:			//4
		strcat(szRtStr,"End transmission ");
		break;
	case T31_MARK:			//104
		strcat(szRtStr,"Initiate termination of send ");
		break;
	case T31_RTNC:			//105
		strcat(szRtStr,"Request control channel retrain ");
		break;
	case T31_RTN:			//106
		strcat(szRtStr,"Request duplex retrain ");
		break;
	case T31_PRI:			//107
		strcat(szRtStr,"Select primary channel ");
		break;
	case T31_PPH:			//108
		strcat(szRtStr,"Request primary rate renegotiation ");
		break;
	case T31_CTRL:			//109
		strcat(szRtStr,"Select control channel (half duplex only) ");
		break;
	case T31_C12:			//110
		strcat(szRtStr,"1200 bit/s ");
		nSpeed = 1200;
		break;
	case T31_C24:			//111
		strcat(szRtStr,"2400 bit/s ");
		nSpeed = 2400;
		break;
	case T31_P24:			//112
		strcat(szRtStr,"2400 bit/s ");
		nSpeed = 2400;
		break;
	case T31_P48:			//113
		strcat(szRtStr,"4800 bit/s ");
		nSpeed = 4800;
		break;
	case T31_P72:			//114
		strcat(szRtStr,"7200 bit/s ");
		nSpeed = 7200;
		break;
	case T31_P96:			//115
		strcat(szRtStr,"9600 bit/s ");
		nSpeed = 9600;
		break;
	case T31_P120:			//116
		strcat(szRtStr,"12000 bit/s ");
		nSpeed = 12000;
		break;
	case T31_P144:			//117
		strcat(szRtStr,"14400 bit/s ");
		nSpeed = 14400;
		break;
	case T31_P168:			//118
		strcat(szRtStr,"16800 bit/s ");
		nSpeed = 16800;
		break;
	case T31_P192:			//119
		strcat(szRtStr,"19200 bit/s ");
		nSpeed = 19200;
		break;
	case T31_P216:			//120
		strcat(szRtStr,"21600 bit/s ");
		nSpeed = 21600;
		break;
	case T31_P240:			//121
		strcat(szRtStr,"24000 bit/s ");
		nSpeed = 24000;
		break;
	case T31_P264:			//122
		strcat(szRtStr,"26400 bit/s ");
		nSpeed = 26400;
		break;
	case T31_P288:			//123
		strcat(szRtStr,"28800 bit/s ");
		nSpeed = 28800;
		break;
	case T31_P312:			//124
		strcat(szRtStr,"31200 bit/s ");
		nSpeed = 31200;
		break;
	case T31_P336:			//125
		strcat(szRtStr,"33600 bit/s ");
		nSpeed = 33600;
		break;
	default:
		strcat(szRtStr,"unknow ");
		break;
	}


	return szRtStr;
}

//解析速度，将T31值转化成相应的速度
int AnalyzeSpeed(char cPairCmd)
{
	if(cPairCmd < T31_C12 || cPairCmd > T31_P336)
		return 0;

	if(cPairCmd >= T31_P24)
		return (int)(((int)cPairCmd - T31_P24 + 1)*2400);
	else
		return (int)(((int)cPairCmd - T31_C12 + 1)*2400);
}

//从当前的速度获取下一个支持的速度
int GetNextSpeed_T31(int nSpeed)
{
	int nNextSpeed = (nSpeed / 2400) + T31_C12;

	if(nNextSpeed >= T31_C12 && nNextSpeed <= T31_P336)
		return nNextSpeed;

	return -1;
}

//DbgView的输出函数，调试用
void FaxPrintf(char* szMessage,...)
{
	va_list		ap;
	char szTempBuf[1024];
	va_start(ap, szMessage);

	vsprintf(szTempBuf, szMessage, ap);
	strcat(szTempBuf,"\n");
	OutputDebugString(szTempBuf);

	va_end(ap);
}
//+++ end +++ added by netwolf for v.34,2010.05.20


//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：ShSsm.h
//摘    要：Ssm核心变量声明
//

//*******************************************************************************
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//
// 2. BargIn录音回退,SsmRecToFileA回调时间可调.
//  标记: by xxb, for SsmRecToFileA回调时间可调, 2003.06.24
//     by xxb,for BargIn录音回退, 2003.06.24
//*******************************************************************************
#ifndef __SHSSM_H__
#define	__SHSSM_H__

#include "platform/compat.h"
#ifdef OS_MSWIN
#include <windows.h>
#endif

#ifndef MPC8309_LINUX
#define MPC8309_LINUX
#endif

#include "mcmmn/mCONST.h"
#include "event.h" //added by xxb,for 事件驱动,2004.05.14
#include "shpa3api.h"
#include "TcapSccp.h"

#include <vector>
#include <map>

#include "mcmmn/mDST.h" //added by yxh for DST, 2006.7.14

extern "C"
{
#include "mcmmn/mFIFO.h"
}

#ifndef MARVELL_LINUX
#define  MAX_SIP_TRUNKS	128
#else
#ifdef SBC_500
#define  MAX_SIP_TRUNKS	1024
#else
#ifdef SBC_1000
#define  MAX_SIP_TRUNKS	2048
#else
#define  MAX_SIP_TRUNKS	512
#endif
#endif
#endif

#define MAX_EM_CH 4
#define MAX_BOARD  22 //by xxb 10-->20,2005.05.27	//changed by netwolf for SynIPR from 20 to 22,2011.08.03
#define FAX_IntTime  3 //added by xxh for 40ms to 24ms, 2005.12.07
#define MAX_AUDIO_CODEC_COUNT 11 //added by sniffxu for SHN Card and update by zyq 2007.10.15

#ifdef OS_MSWIN
#define FILENAME_SHT_16A  "SHT-16A.dll"
#define FILENAME_SHP_8AIV  "SHP-8AIV.dll"
#define FILENAME_SHD_X0A_ST  "SHD-60A.dll"
#define FILENAME_SHD_X0A_CT  "ShdPci.dll"
#define FILENAME_ShT8AP   "ShT8AP.dll"
#define FILENAME_ShT16AP  "ShT16AP.dll"
#define FILENAME_shf8ap   "shf8ap.dll"
#define FILENAME_SHD_X0A_CPCI "ShdcPCI.dll" //add by wangjiang for cPCI 2003.5.13
#define FILENAME_SHT_XA_USB     "ShdUsb.dll"    //added by mengjin for USB 2005.5.25
#elif defined(OS_UNIX)
#define FILENAME_SHT_16A  "libsht16a.so"
#define FILENAME_SHP_8AIV  "libshp8aiv.so"
#define FILENAME_SHD_X0A_ST  "libshd60a.so"
#define FILENAME_SHD_X0A_CT  "libshdpci.so"
#define FILENAME_ShT8AP   "libsht8ap.so"
#define FILENAME_ShT16AP  "libsht16ap.so"
#define FILENAME_shf8ap   "libshf8ap.so"
#define FILENAME_SHD_X0A_CPCI  "libshdcpci.so"
#define FILENAME_SHT_XA_USB      "libshdusb.so"    //added by mengjin for USB 2005.5.25
#endif


#define RxPhoNumBUFSIZE  51
#define RxCallerIdBUFSIZE 255
#define RxCallerIdExBUFSIZE 255
#define AutoDialBUFSIZE  50
#define TxCallerIdBUFSIZE 51
#define TxRedirectingNumSIZE 50
#define TxTUPCallerIdBUFSIZE 16 //added by yjl for SC-1565,2008.9.4
#define TxISDNCallerIdBUFSIZE 21 //added by yjl for SC-1565,2008.9.4
#define AutoDialSubAddrSIZE 21 //add by wangjiang 2002.4.2
#define TxUserNameSIZE          50 /*UserName长度 SC-2117 qiweiguang 20081225*/

#define DEFAULT_PLAY_BUF_SIZE (32768*4)
#define DEFAULT_RECORD_BUF_SIZE 32768
#define DEFAULT_TXDTMF_BUF_SIZE 50
#define DEFAULT_RXDTMF_BUF_SIZE 200
#define DEFAULT_RECPLAY_TIMER "100ms"

#define PCM_LEN  192 // append by xxb,2002.4.3
#define ADPCM_LEN 768 // append by xxb,2002.4.3

#define MAX_CH_TIMER 10
#include "shpa3api.h"
#include "userch.h"
#include "recch.h"
#include "ss1.h"
#include "fsk.h"
#include "stbus.h"

#include "comfax.h" // appended by xxb 07.16.2001
#include "SS1Spy.h"  // appended by yxh 2003.06.17
#include "DigitalTelRec.h" //added by yxh for 2B+D, 2004.12.21

#include "DSTAnalyse.h"  //added by yxh for DST, 2006.6.26
#include "h323.h"  //added by wza for voip-group-h323 2006.06.26
#include "ip.h"    //added by helei, merged by jyp for voip-group,2006.12.25
#include "SipInterface.h" //added by sniffxu for SHN Card and update by zyq 2007.10.15
#include "../../protocol/voip.sip-synsip/SynStack.h" // added by wza for SHN-240B-CT/PCI+ VoIP卡 2007.11.12
#include "../ss7/server.impl-ss7server/TcpIp.h"
//+++START+++ added by sh for New Tone Detector, 2008-05-13.
#pragma warning (disable : 4786)
#include <list>

using namespace std;
//+++ END +++ added by sh for New Tone Detector, 2008-05-13.

#define PCM_8  1
#define PCM_16  -2 //added by xxh for support pcm16, 2005.6.23
#define A_LAW  6
#define U_LAW  7

//masked by xxb,for 增加放音格式23(vox), 2004.03.15
//#define VOX   10 //added by xxh for 支持vox格式, 2003.8.25
//added by xxb,for 增加放音格式23(vox), 2004.03.15
#define VOX   23 //WAVE_FORMAT_DIALOGIC_OKI_ADPCM 0x0017  /*  Dialogic Corporation  */

#define ADPCM  17
#define ADPCM_FRAME_LEN  256

#define GSM   49
#define GSM_FRAME_LEN  65

//+++START+++ added by yxh for 2B+D rec, 2004.12.20
#define G729A  131
#define G729A_EX 0xFF83  //added by lgj for Support G729A, 2006.11.13
#define G729A_FRAME_LEN  10
//+++ END +++ added by yxh for 2B+D rec, 2004.12.20

#define MP3    85
#define MP3_BPS   1000 // 1000*8 bps
#define MP3_COMPRATE 8  // 8000/1000

#define TRANS_OFF  0  //no need to transform CODEC format
#define TRANS_A_TO_U 1  //transform from A_LAW to U_LAW is needed
#define TRANS_U_TO_A 2  //transform from U_LAW to A_LAW is needed
#define TRANS_PCM8_TO_U 3  //transform from 8bit(unsigned) PCM to U_LAW is needed
#define TRANS_PCM8_TO_A 4  //transform from 8bit(unsigned) PCM to A_LAW is needed
//added by xxh for support pcm16, 2005.6.23
#define TRANS_PCM16_TO_A 8  //transform from 16Bit(signed) pcm to A_LAW is needed
//added by xxh for 支持vox格式, 2003.8.25
#define TRANS_VOX_TO_A 5  //transform from 4bit(unsigned) vox to A_LAW is needed 
//added by xxh for support pcm8, 2004.6.29
#define TRANS_A_TO_PCM8 6  //transform from A_LAW to 8bit(unsigned) PCM is needed

//added by xxh for support pcm16, 2005.6.23
#define TRANS_A_TO_PCM16 7  //transform From A law to 16 bit (singed) pcm is needed

//added by cy for suppport mp3,2011.11.1
#define TRANS_MP3_TO_U 9//transform From mp3 to u law is needed

#define A_LAW_ONLY 0
#define U_LAW_ONLY 1
#define A_U_ADPCM 2

#define A_U_VOX     3    //added by mengjin for VOX Play,2005.7.19

#define MAX_WAIT_DTMF_LEN 50
#define MAX_LIST   256

//+++START+++ added by zyq for 060905-bug-语音部-驱动没有对配置项MaxWaitDialToneTime和WaitAfterDialTime做检查, 2006.09.07
#define MAX_MAXWAITDIALTONETIME  30
#define MIN_MAXWAITDIALTONETIME  0
//#define MAX_WAITAFTERDIALTIME  20000 //masked by wangfeng for SC-927, 2008.5.5
#define MAX_WAITAFTERDIALTIME  60000 //added by wangfeng for SC-927, 2008.5.5
#define MIN_WAITAFTERDIALTIME  16
//+++ END +++ added by zyq for 060905-bug-语音部-驱动没有对配置项MaxWaitDialToneTime和WaitAfterDialTime做检查, 2006.09.07

#define TONE_ANALYZE_PERIOD  16  //tone analyzation period(ms)
#define BARGEIN_ANALYZE_PERIOD 16  //bargein analyzation period(ms)
#define RING_DETECT_PERIOD  8  //ring detecting process must be executed every 8ms

#define C_AUTOCALL_DISABLE 0
#define C_AUTOCALL_IN  1
#define C_AUTOCALL_OUT  2
#define C_AUTOCALL_INOUT 3

#define MAX_CONF_SPEAKER 65536 //add by wangjiang 2002.8.22. 放宽会议限制。

//added by xxh for 北京强讯, 2002.03.22
#define OEF_QUERY_TIME  16 //overall_energy_flag query time，16s执行一次ToneAnalyze()

//+++START+++ added by yxh for DST, 2006.6.15
#define CT 0x1   //支持与CyberTech兼容的API：CT-API
#define AL 0x2   //支持与Ai-Logix兼容的API：AL-API
#define S_CT 0x4  //用CT-API驱动状态机
#define S_AL 0x8  //用AL-API驱动状态机

#define DST_OUTPUTRAWDATA 1158
#define DST_DEBUG   38512
//+++ END +++ added by yxh for DST, 2006.6.15

//+++start+++	added by wangfeng synIPR, 2011.09.06
#define RTP_PCMU  0
#define RTP_PCMA  8
#define RTP_G729  18
//+++ end +++	added by wangfeng synIPR, 2011.09.06
#define NUM_OF_ADDED_FAX_PORT 0

#define PLAY_VOICE_FILE_LEN_PRE_SECOND 8000  //定义文件长度对应的放音时间
enum
{
    E_APP_CHRESERVE,   // 应用程序：    呼出保留命令
    E_APP_PICKUP,    // 应用程序：    摘机命令
    E_APP_HANGUP,    // 应用程序：    挂机命令
    E_APP_AUTODIAL,    // 应用程序：    自动拨号命令
    E_APP_APPENDPHONUM,   // 应用程序：    设置追加被叫号码
    E_APP_SETKB,    // 应用程序：    设置后向应答信号(被叫用户状态)命令

    E_HANDLER_ACTUALPICKUP,  // 事件处理模块：模拟通道实际摘机事件

    E_HANDLER_POLARRVRS,  // 事件处理模块：模拟通道检测到极性反转

    E_HANDLER_DIALTONE,   // 事件处理模块：检测到拨号音
    E_HANDLER_BUSYTONE,   // 事件处理模块：检测到忙音
    E_HANDLER_ECHOTONE,   // 事件处理模块：检测到回铃音
    E_HANDLER_ECHONOVOICE,  // 10 事件处理模块：检测到回铃音后出现无声
    E_HANDLER_NOVOICE,   // 事件处理模块：没有检测到回铃音时出现无声
    E_HANDLER_VOICE,   // 事件处理模块：检测到声音
    E_HANDLER_VOICEF1,   // 事件处理模块：检测到F1声音
    E_HANDLER_VOICEF2,   // 事件处理模块：检测到F2声音

    E_SS1_ENDOFSENDR2,   // 事件处理模块：SYS层完成脉冲形式R2信号的发送
    E_SS1_RCVR2,    // 事件处理模块：收到R2信号
    E_SS1_RCVR2STOP,   // 事件处理模块：收到R2停发信号
    E_SS1_CAS00,    // 事件处理模块：检测到CAS信令变化为00
    E_SS1_CAS01,    // 事件处理模块：检测到CAS信令变化为01
    E_SS1_CAS10,    // 20 事件处理模块：检测到CAS信令变化为10
    E_SS1_CAS11,    // 事件处理模块：检测到CAS信令变化为11
    E_SS1_MFC4DONE,    // 事件处理模块：发送一个MFC字符的4拍过程结束
    E_SS1_NOBWD,    // 事件处理模块：发送一个MFC字符后等待后向应答信号超时
    E_SS1_NOBWDSTOP,   // 事件处理模块：发送一个MFC字符后等待后向应答信号停发超时
    E_SS1_STARTSENDMFC,   // 事件处理模块：开始发送一个MFC字符的4拍过程
    E_SS1_STOPSENDMFC,   // 事件处理模块：终止发送一个MFC字符的4拍过程

    E_APP_STARTRCVFSK_II,
    E_APP_STARTRCVFSK,
    E_APP_STOPRCVFSK,
    E_APP_RCVFSKDATA,   //30
    E_APP_CLEARFSKBUF,
    E_APP_CHKFSKRCV,

    E_TIMER_8MS,    // 定时器：      8毫秒事件

    //appended by cxg for Ss1PcmSync->StateTrans, 2002.08.15
    E_PCM_SYNCOK,    // 事件处理模块：PCM链路同步建立
    E_PCM_SYNCLOS,    // 事件处理模块：PCM链路同步丢失

    E_APP_STOPTXDTMF,   // 应用程序：   终止发送DTMF字符
    E_SYS_TXDTMF_OK,   // SYS消息： 终止发送DTMF字符
    E_RCV_DTMFCHAR,    // SYS消息： 收到DTMF字符

    E_SYS_TA_Energy,   // SYS消息： 信号音分析所需能量值

    E_SYS_FLASH_OK,    //40

    E_HANDLER_SENDRING,   // 事件处理模块：发送振铃 added by ouyang for Magnet Module 2003.1.18
    E_HANDLER_STOPRING,   // 事件处理模块：停止发送振铃  added by ouyang for Magnet Module 2003.1.18

    E_HOOK_PICKUP,    // 坐席内线：    摘机
    E_HOOK_HANGUP,    // 坐席内线：    挂机
    E_SYS_RecPlayEnergy,  // SYS消息：  录音放音能量值
    E_RCVFSK_DATA,    // FSK接收到数据
    E_RCVFSK_100MS_TIMEOUT,  // FSK接收100ms超时
    E_SYS_TXDTMF_StopByLinkFrom,// SYS消息： LinkFrom终止发送DTMF字符
    E_APP_SET_ANALOG_TO_TALKING, //应用程序设置外线进入通话状态. //add by wangjiang 2003.6.13
    //+++START+++  added by yxh for 深圳海力邦, 2004.11.15
    E_TIMER_8MS_TONEANALYZE_NORMAL,  //50
    E_TIMER_8MS_TONEANALYZE_RCVFSK,
    //+++ END +++  added by yxh for 深圳海力邦, 2004.11.15
    E_SYS_RING_OK, //added by LCL for RingCounter, 2005.09.19
    //+++START+++ added by LCL for support CAS, 2006.01.05
    E_EM_CAS00,    // 事件处理模块：检测到CAS信令变化为00
    E_EM_CAS01,    // 事件处理模块：检测到CAS信令变化为01
    E_EM_CAS10,    // 事件处理模块：检测到CAS信令变化为10
    E_EM_CAS11,    // 事件处理模块：检测到CAS信令变化为11
    //+++ END +++ added by LCL for support CAS, 2006.01.05
    //+++Start+++ added by wza for voip-group-h323, 2006.7.5
    E_H323_OnReceivedSignalSetup,  //收到Setup消息
    E_H323_OnReceivedReleaseComplete, //收到ReleaseComplete消息
    E_H323_OnAlerting,     //收到Alerting消息
    E_H323_OnConnectEstablished,  //60通话建立
    E_H323_OnConnectCleared,   //通话清除完成
    E_H323_ClearCall,     //对端超时未接后挂机
    //+++ End +++ added by wza for voip-group-h323, 2006.7.5


    //add by JK for 支持ASB, begin
    E_ASB_CAS0,  // 事件处理模块：检测到CAS信令变化,0000
    E_ASB_CAS1,  //! 0001,
    E_ASB_CAS2,  //! 0010,
    E_ASB_CAS3,  //! 0011,

    E_ASB_CAS4,  //! 0100,
    E_ASB_CAS5,  //! 0101,
    E_ASB_CAS6,  //! 0110,
    E_ASB_CAS7,  //! 0111,

    E_ASB_CAS8,  //! 1000,
    E_ASB_CAS9,  //! 1001,
    E_ASB_CASa,  //! 1010,
    E_ASB_CASb,  //! 1011,

    E_ASB_CASc,  //! 1100,
    E_ASB_CASd,  //! 1101,
    E_ASB_CASe,  //! 1110,
    E_ASB_CASf,  //! 1111,
    //add by JK for 支持ASB, end

    E_APP_FLASH,  //added by lgr for sc533 lineside支持闪断

	E_HANDLER_KEWLSTART, //事件处理模块：检测到KewlStart(远端挂机) added by liuyong for os-176, 2011.7.21
};

enum
{
    DTMF_CALLERID,
    FSK_CALLERID
};

//enum{
// SPEAKER_ALWAYS,
// SPEAKER_DYNAMIC,
/// LISTENER,
// PLAY_VOICE,  //add by wangjiang 2002.11.30
// SPEAKER_ALWAYS_DYNAMIC,
//};



enum
{
    APPCH_UNDEFINED,
    APPCH_INIT_ERROR,
    APPCH_USABLE
};

enum
{
    BS_NOT_INIT,
    BS_USABLE,
    BS_STARTING, //Add by wangjiang for CPCI 2002.10.11
    BS_STOPPING, //Add by wangjiang for CPCI 2002.10.11
    BS_STOPPED,  //Add by wangjiang for CPCI 2002.10.11
};


//add by wangjiang for ISDN 2002.3.7--begin
enum
{
    USER_SIDE,
    NET_SIDE,
};

//+++Start+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06
typedef enum _SEARCH_MODE
{
	SEARCH_ALLPCM,			//search all ch
		SEARCH_SPECIFIEDPCM,	//search all ch of the specified pcm
		SEARCH_CHSECTION,		//search a section of two ch
}SEARCH_MODE;
//+++End+++ added by xxj for OS-2863 指定通道区间搜索空闲呼出通道 2012.11.06

/*enum{
 SSX_ISDN = 0,
 SSX_SS1 = 1,
 SSX_ISDN_NET = 2,
 SSX_SS7 = 7,
};*/

enum
{
    ISDN_CALL_IN_CH   = 1,
    ISDN_CALL_OUT_CH  = 2,
    ISDN_CALL_INOUT_CH  = 3,
    ISDN_DISABLE_CH   = 4,
};

//+++start+++ added by xxh for write api to log, 2006.12.11
enum
{
    OUTPUT_DEBUG_NULL  = 0,  //不输出信息
    OUTPUT_API_TO_DEBUGVIEW = 1,  //输出API到DebugView
    OUTPUT_API_TO_LOG  = 2,  //输出API到日志文件
    OUTPUT_MSG_TO_LOG  = 3,  //输出事件消息到日志文件
    OUTPUT_MSG_API_TO_LOG   = 4,  //同时输出API、事件到日志文件
	OUTPUT_MSG_API_TO_DEBUGVIEW   = 5,  //同时输出API、事件到DebugView
    OUTPUT_MSG_API_END  = 6,  //不输出信息，表示结尾
};
//+++end+++  added by xxh for write api to log, 2006.12.11
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//日志类型 nLogType
enum{
	SHCTI_API_LOG,						//记录API函数调用和驱动抛出的事件的相关信息
	SHCTI_SS1_LOG,						//记录接收和发送的ABCD位码和R2输出到日志文件
	//SHCTI_ISDN_NET_LOG,				//记录ISDN协议数据链路层网络侧1帧消息  //masked by gaoliang for ISDN接续日志网络侧和用户测试都合并到用户侧中 2009/12/02
	SHCTI_ISDN_USER_LOG,				//记录ISDN协议数据链路层用户侧1帧消息
	SHCTI_SPY_SS7_LOG,					//记录驱动程序收到的1帧消息
	SHCTI_SPY_SS1_LOG,					//记录驱动程序收到的一号信令相关的CAS和R2
	SHCTI_SPY_ISDN_LOG,					//记录驱动程序收到的1帧消息
	SHCTI_SYSTEM_INFO_LOG,				//记录系统运行信息，PCM信息，ISDN链路状态等信息
	SHCTI_DST_LOG,						//记录数字电话录音卡信令日志，added by wangfeng for os-545, 2011.12.08
	SHCTI_SIP_LOG,						//根据配置项SipLogLevel设置的等级，记录相关信息
	SHCTI_ALL_LOG						//包括上面的前六种日志API，SS1，ISDN_NET,ISDN_USER，SPY_SS7,SPY_SS1,SPY_ISDN
};
//输出日志方式 nLogEnable
enum{
	OUTPUT_DEBUG_NULL_EX,				//不输出信息
	OUTPUT_TO_LOG,						//输出到LOG文件
	OUTPUT_TO_DEBUGVIEW,				//输出到DebugView
	OUTPUT_TO_PCAPLOG					//输出到pcap文件
};
//日志创建方式 nLogCreatMode
enum{
	CREAT_ONE_LOG_FILE,					//所有通道的信息写入一个文件中
	CREAT_LOG_FILE_BY_CH				//每个通道单独生成一个日志文件
// 	CREAT_LOG_FILE_BY_LINK				//每个链路单独生成一个日志文件,不支持。//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
};
//根据日志类型对通道分类
enum{
	SS1_CH_FOR_LOG,
	ISDN_CH_FOR_LOG,
	SPYSS1_CH_FOR_LOG,
	SPYSS7_CH_FOR_LOG,
	SPYISDN_CH_FOR_LOG,
	SIP_CH_FOR_LOG,
	SS7_CH_FOR_LOG,			//标记7号信令通道，7号信令通道日志由7号信令服务器生成，这里只是标记
	DST_CH_FOR_LOG,		//added by wangfeng for os-545, 2011.12.08
};
//日志管理
typedef struct tagDEBUG_OP{
	int		nLogType;				// 日志类型，取值范围0~6
	// 设置是否输出信息,=0不输出,=1输出到LOG文件,=2输出到DebugView
	int		nSs1LogEnable;
	int		nSpySs7LogEnable;
	int		nSpySs1LogEnable;
	int		nSpyIsdnLogEnable;
	int		nSipLogEnable;
	int     nSystemInfoLogEnable;
	int		nDSTLogEnable;	//added by wangfeng for os-545, 2011.12.08
	//日志创建方式，只有nEnableLog设置为输出log时本参数才有效。
	int		nApiLogCreatMode;
	int		nSs1LogCreatMode;
	int		nSpySs1LogCreatMode;
	int		nDSTLogCreateMode;	//added by wangfeng for os-545, 2011.12.08
// 	int		nSpySs7LogCreatMode;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// 	int		nSpyIsdnLogCreatMode;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	
	int		nLogCreatPeriod;		//生成日志周期，单位小时，取值范围 >1,缺省值=24
	int		nLogMaxKeep;			//保留的最近生成日志文件数目，最先生成，超过参数设定值的日志将被驱动删除，缺省值=7
	int		nLogMaxPeriod;			//累计日志创建周期达到本参数设置的次数后，自动停止输出日志，缺省值n=-1，无限制
	char	szSetLogDirectory[MAX_PATH];	// 日志存放路径,缺省设置为NULL，即当前应用程序工作目录

	int     nApiLogMode;
	int		nApiLogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数
	int		nApiLogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nApiLogOldHour;		//记录当前日志文件被创建的时间，只记录小时

	int		nSs1LogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数
	int		nSs1LogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nSs1LogOldHour;		//记录当前日志文件被创建的时间，只记录小时

	int		nSpySs1LogPeriodCnt;	//记录创建日志文件的总数目，即经过的日志周期总数	
	int		nSpySs1LogHourCnt;	//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nSpySs1LogOldHour;	//记录当前日志文件被创建的时间，只记录小时

	int		nSpyIsdnLogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数
	int		nSpyIsdnLogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nSpyIsdnLogOldHour;		//记录当前日志文件被创建的时间，只记录小时

	int		nSpySs7LogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数
	int		nSpySs7LogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nSpySs7LogOldHour;		//记录当前日志文件被创建的时间，只记录小时

	int		nPcmLinkInfoLogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数
	int		nPcmLinkInfoLogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nPcmLinkInfoLogOldHour;		//记录当前日志文件被创建的时间，只记录小时

	int		nSipLogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数		
	int		nSipLogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nSipLogOldHour;		//记录当前日志文件被创建的时间，只记录小时

	//+++start+++	added by wangfeng for os-545, 2011.12.08
	int		nDSTLogPeriodCnt;		//记录创建日志文件的总数目，即经过的日志周期总数		
	int		nDSTLogHourCnt;		//记录一个日志文件被创建后，经过的时间总数，单位：小时
	int		nDSTLogOldHour;		//记录当前日志文件被创建的时间，只记录小时	
	//+++ end +++	added by wangfeng for os-545, 2011.12.08

	FILE *lpApiLogFileHandle;
	FILE *lpSs1LogFileHandle;	//所有通道信息写到一个日志时的日志文件句柄
	FILE *lpSpySs1LogFileHandle;
	FILE *lpSpySs7LogFileHandle;
	FILE *lpSpyIsdnLogFileHandle;
	FILE *lpPcmLinkInfoLogFileHandle;
	FILE *lpSipLogFileHandle;
	FILE *lpDSTLogFileHandle;	//added by wangfeng for os-545, 2011.12.08

	FILE **lpApiLogFileHandleList;
	FILE **lpSs1LogFileHandleList;	//按照通道生成日志文件，各个通道对应日志文件的句柄列表
	FILE **lpSpySs1LogFileHandleList;
	FILE **lpDSTLogFileHandleList;	//added by wangfeng for os-545, 2011.12.08
// 	FILE **lpSpySs7LogFileHandleList;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// 	FILE **lpSpyIsdnLogFileHandleList;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// 	FILE **lpSipLogFileHandleList;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

	char** lpApiLogFileList;
	char** lpSs1LogFileList; //所有通道信息写到一个文件的情况下，记录日志文件名字的列表，驱动自动删除日志文件时通过此列表查找相应文件
	char** lpSpySs1LogFileList;
	char** lpSpySs7LogFileList;
	char** lpSpyIsdnLogFileList;
	char** lpPcmLinkInfoLogFileList;
	char** lpSipLogFileList;
	char** lpDSTLogFileList;	//added by wangfeng for os-545, 2011.12.08

	char*** lpApiLogByChFileList;
	char*** lpSs1LogByChFileList; //按照通道生成日志文件的情况下，记录日志文件名字的列表，驱动自动删除日志文件时通过此列表查找相应文件
	char*** lpSpySs1LogByChFileList;
	char*** lpDSTLogByChFileList;	//added by wangfeng for os-545, 2011.12.08
// 	char*** lpSpySs7LogByChFileList;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// 	char*** lpSpyIsdnLogByChFileList;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
// 	char*** lpSipLogByChFileList;//当前不支持按照链路生成日志文件，masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
	
	CRITICAL_SECTION	csOpApiLogFile;//为API日志文件的句柄枷锁
	CRITICAL_SECTION	csOpSs1LogFile;
// 	CRITICAL_SECTION	csOpIsdnLogFile;
	CRITICAL_SECTION	csOpSpySs1LogFile;
	CRITICAL_SECTION	csOpSpySs7LogFile;
	CRITICAL_SECTION	csOpSpyIsdnLogFile;
	CRITICAL_SECTION	csOpPcmLinkInfoLogFile;
// 	CRITICAL_SECTION	csOpSipLogFile;
	CRITICAL_SECTION	csOpDSTLogFile;	//added by wangfeng for os-545, 2011.12.08

	int *nChTypeForLog;//根据信息写入日志的类型对通道分类
	BOOL bIsGetChType;//是否已经对各个通道的类型进行了标记
	BOOL bIsRead_bApiDbg;//是否已经读取配置项，为Cfg.bApiDbg赋值
	BOOL bCloseCti;//是否调用SsmCloseCti关闭驱动
	int  nChLowLimit;//API日志，按照通道生成日志文件时，为防止通道号越界无对应日志文件，对通道参数检查时的下界
	int  nChHighLimit;//API日志，按照通道生成日志文件时，为防止通道号越界无对应日志文件，对通道参数检查时的上界
	BOOL bLogOverWrite;//重启应用程序是否覆盖原有日志内容

	FILE*   pIsdnPcapFile[300];
	char***	lpIsdnPcapFileList;
	int nArrPcmMap[300];
	
	FILE*   pSS7PcapFile;
	char**	lpSS7PcapFileList;
}DEBUG_OP, *PDEBUG_OP;

//Pcap文件头结构体
struct  pcap_file_header
{
	DWORD	magic ;			//标识位
	WORD	version_major ;	//主版本号
	WORD	version_minor ;	//副版本号
	DWORD	thiszone ;		//区域时间
	DWORD	sigfigs ;		//精确时间戳
	DWORD	snaplen ;		//数据包长度
	DWORD	linktype ;		//链路层类型
};

//packet数据包头
struct tim                                  //时间戳
{											
DWORD       GMTtime;						//秒计时
DWORD       microTime;						//微秒计时
};
struct pcap_pkthdr
{
	  tim         ts;
      DWORD              caplen;			//数据包长度
      DWORD              len;				//数据包实际长度
};
struct pcap_pakect 
{
	pcap_pkthdr pcapPktHdr;
	BYTE*		pcapPktBody;
};

//为了写入日志PcmLinkInfoLog，而存放的配置信息
typedef struct tagPCMLINKINFO{
	int nPcmLinkType[256];
	int nCRC_4[256];
}PCMLINKINFO, *PPCMLINKINFO;

enum
{
	SET_LOG_ENABLE,
	SET_LOG_ATTRIBUTE,
	SET_API_LOG_RANGE
};
//共享内存传递的有关日志输出参数的结构体
typedef struct tagDEBUG_TRANF{
	//SsmSetLogEnable的参数
	int nLogType;
	int nLogEnable;
	int nLogCreatMode;
	//SsmSetLogAttribute的参数
	int nLogCreatPeriod;
	int nLogMaxKeep;
	int nLogMaxPeriod;
	char szLogFilePath[MAX_PATH];
	//SsmSetApiLogRange的参数
	int nChStart;
	int nChEnd; 
	int nEventStart; 
	int nEventEnd;
	//标记本次修改传递的是哪个函数的参数
	BOOL  bIsEnableOrAttribute;
	//标记A3是否运行
	BOOL A3IsRuning;	//added by wangfeng for sc-4127, 2010.06.01
} DEBUG_TRANF,*PDEBUG_TRANF;
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

typedef struct
{
	bool bSendInviteComplete;
	bool bConnect;
	bool bModifiedT38;
	bool bFaxStat;
	int  nTdmDetectFaxTone;	//0:tdm通道未检测到fax tone 1:检测到f1 2:检测到f2 在被叫摘机之前reinvite是发不出去的，当时f1发起协商时，被叫如果不回复200ok，是不能发reinvite的！那么需要等待本端sip通道进入通话时，再发起协商！如果是没有发过的话！
} _SipMsg4Ch;

//Following define the return value of DSS1ChkAutoDial
// enum
// {
//     DSS1_DIAL_STANDBY    = 0,
//     DSS1_DIAL_BLOCK     = 1,
//     DSS1_DIAL_WAIT_NET_RESPONSE  = 2,
//     DSS1_DIAL_PLS_DIAL    = 3,
//     DSS1_DIAL_PLS_APPEND_NO   = 4,
//     DSS1_DIAL_WAIT_ALERT_I   = 5,
//     DSS1_DIAL_WAIT_ALERT_II   = 6,
//     DSS1_DIAL_WAIT_PICKUP_I   = 7,
//     DSS1_DIAL_WAIT_PICKUP_II  = 8,
//     DSS1_DIAL_TALKING    = 9,
//     DSS1_DIAL_NET_BUSY    = 10,
//     DSS1_DIAL_NET_NO_RESPONSE  = 11,
//     DSS1_DIAL_DIAL_OVERTIME   = 12,
//     DSS1_DIAL_NOT_ALERT    = 13,
//     DSS1_DIAL_NOT_PICKUP   = 14,
//     DSS1_DIAL_HANGUP    = 15,
// // DSS1_DIAL_WAIT_RELEASE   = 16, //masked by wangjiang 2002.6.18
//     DSS1_DIAL_DIALING    = 16, //ADD by wangjiang 2002.6.18
// 
// };


//Following define the return value of DSS1GetChState
// enum
// {
//     DSS1_STATE_STANDBY    = 0,
//     DSS1_STATE_BLOCK    = 1,
//     DSS1_STATE_WAIT_NET_RESPONSE = 2,
//     DSS1_STATE_PLS_DIAL    = 3,
//     DSS1_STATE_PLS_APPEND_NO  = 4,
//     DSS1_STATE_WAIT_ALERT_I   = 5,
//     DSS1_STATE_WAIT_ALERT_II  = 6,
//     DSS1_STATE_WAIT_PICKUP_I  = 7,
//     DSS1_STATE_WAIT_PICKUP_II  = 8,
//     DSS1_STATE_TALKING    = 9,
//     DSS1_STATE_CHK_CALLIN_I   = 10,
//     DSS1_STATE_CHK_CALLIN_II  = 11,
//     DSS1_STATE_RXING_NO_I   = 12,
//     DSS1_STATE_RXING_NO_II   = 13,
//     DSS1_STATE_CALLIN_PLS_ALERT  = 14,
//     DSS1_STATE_PLS_PICKUP   = 15,
//     DSS1_STATE_WAIT_TALK   = 16,
//     DSS1_STATE_CALL_OVER   = 17,
//     DSS1_STATE_PICKUP    = 18,
//     DSS1_STATE_HANGING    = 19,
//     DSS1_STATE_WAIT_RELEASE_I  = 20,
//     DSS1_STATE_WAIT_RELEASE_II  = 21,
//     DSS1_STATE_RELEASING   = 22,
// 
//     DSS1_STATE_CALL_BEGIN   = 23,
// };

//Mask by pgy for SC-3997

enum
{
    WAITDTMF_CHECKING,
    WAITDTMF_TIMEOUT,
    WAITDTMF_ENDCHAR,
    WAITDTMF_MAXLEN
};


enum
{
    TXDTMF_IDLE,
    TXDTMF_CHECK_FLASH,
    TXDTMF_CHECK_DTMF,
    TXDTMF_CHECK_DELAY
};

enum
{
    CHKTONE_NO_RESULT,
    CHKTONE_DIALTONE,
    CHKTONE_BUSYTONE,
    CHKTONE_ECHOTONE,
    CHKTONE_ECHO_NOVOICE,
    CHKTONE_NOVOICE,
    CHKTONE_G168_1100,
    CHKTONE_G168_2100,
    CHKTONE_V21_FLAGS,
    CHKTONE_VOICE,
    CHKTONE_VOICEF1,
    CHKTONE_VOICEF2,
    CHKTONE_APPOINTEDTONE,  //added by yxh for user-defined tone, 2004.10.28

    PWR_NOVOICE, //9
    PWR_TONE,  //10
    PWR_VOICEF1,
    PWR_VOICEF2,
    PWR_VOICE,

    STA_WAIT_HIGH,
    STA_COUNT_HIGH,
    STA_COUNT_LOW,


    SFILTER_DETECT_HIGH,
    SFILTER_DETECT_LOW
};


enum
{
	FAX_NO_SIGNAL = 0,
	FAX_TONE_1100 = 1,
	FAX_TONE_2100 = 2,
};

enum
{
	DETECTED_1100 = 1,
	DETECTED_2100 = 2,
	DETECTED_1100or2100 = 3,
	DETECTED_FaxVoice = 4,
};

enum
{
	VOICETYPE_NOVOICE = 0,
    VOICETYPE_TONE,
    VOICETYPE_VOICE,
};

/*
//added by xxb for 恒生,01.09,2002 +++++
enum
{
 CHKRECORD_RECORDING,    //0: recording
 CHKRECORD_APPLICATION_END, //1: application end
 CHKRECORD_DTMF_END,     //2: record operation is stopped by DTMF key
 CHKRECORD_REMOTEHANGUP_END,//3: recor operation is stopped by remote hangup
 CHECKRECORD_TIMEUP_END    //4: end of record for time up.
}; //added by xxb for 恒生,01.09,2002 -----
*/
enum
{
    S_INTER_HANGUP,
    S_INTER_PICKUP,
    S_INTER_CHECK_FLASH,

    S_INTERFILTER_DETECT_HIGH,
    S_INTERFILTER_DETECT_LOW
};

enum
{
    S_RINGCHK_WAIT_HIGH,
    S_RINGCHK_WAIT_LOW,
    S_RINGANALYZE_WAIT_HIGH,
    S_RINGANALYZE_COUNT_HIGH
};


enum
{
    REC_NULL,
    REC_FILE,
    REC_FILE_PAUSED,
    REC_MEM,
    REC_MEMBLOCK,
    REC_RECOGNIZE,

    RECTIMER_IDLE,
    RECTIMER_FROM_A,
    RECTIMER_FROM_B,
    RECTIMER_FROM_PRERECORD_B,
    RECTIMER_FROM_PRERECORD_A
};


enum
{
    S_POLAR_Standby,
    S_POLAR_Wait1S,
    S_POLAR_ChkPolar,
    S_POLAR_WaitAfterSendFlash, //add by wangjiang 2002.8.13
};

#pragma pack(1)

typedef struct tagIMA_ADPCM_HEAD
{
    char riff[4];
    LONG rifflen;
    char wavefmt[8];
    LONG fmtsize;
    short pcm_format;
    short mono;
    LONG sample_rate;
    LONG avgbyte;
    short blockalign;
    short bits;
    short cbsize;
    short cbinfo;
    char fact[4];
    LONG factsize;
    LONG factinfo;
    char data[4];
    LONG datalen;
}IMA_ADPCM_HEAD, *PIMA_ADPCM_HEAD;

typedef struct tagMPEGLAYER3_HEAD
{
    char riff[4];
    LONG rifflen;
    char wavefmt[8];
    LONG fmtsize;
    short pcm_format;
    short mono;
    LONG sample_rate;
    LONG avgbyte;
    short blockalign;
    short bits;
    short cbsize;
    unsigned char cbinfo[12];
    char fact[4];
    LONG factsize;
    LONG factinfo;
    char data[4];
    LONG datalen;
}MPEGLAYER3_HEAD, *PMPEGLAYER3_HEAD;

//+++start+++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
//标签头

typedef struct tagID3V2_TAG_HEAD
{
    UCHAR ucHeader[3]; //必须为“ID3”
    UCHAR ucVersion; //版本号ID3V2.3
    UCHAR ucRevision; //副版本号
    UCHAR ucFlag;  //存放标志的字节
    UCHAR ucSize[4]; //标签大小，不包括标签头的10个字节
}ID3V2_TAG_HEAD, *PID3V2_TAG_HEAD;

//ID3V2.3

typedef struct tagREAL_MP3_HEAD
{
    ID3V2_TAG_HEAD Id3v2Head; //10bytes
    UCHAR ucTagFrame[11];  //11bytes
}REAL_MP3_HEAD, *PREAL_MP3_HEAD;

typedef struct tagID3V1
{
    char cHeader[3];
    char cTitle[30];
    char cArtist[30];
    char cAlbum[30];
    char cYear[4];
    char Comment[28];
    char cReserve;
    char cTrack;
    char cGenre;
}ID3V1, *PID3V1;

//+++ end +++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6


typedef struct tagPCM_HEAD
{
    char riff[4];
    int rifflen;
    char wavefmt[8];
    int fmtsize;
    short pcm_format;
    short mono;
    int sample_rate;
    int avgbyte;
    short blockalign;
    short bits;
    short cbsize;
    char fact[4];

    int factsize;
    int factinfo;
    char data[4];
    int datalen;
}PCM_HEAD, *PPCM_HEAD;

//+++START+++ added by yxh for 2B+D rec, 2004.12.20

typedef struct tagG729A_HEAD
{
    char riff[4];
    LONG rifflen;
    char wavefmt[8];
    LONG fmtsize;
    short pcm_format;
    short mono;
    LONG sample_rate;
    LONG avgbyte;
    short blockalign;
    short bits;

    short cbsize;	//SC-3298
    char fact[4];

    LONG factsize;
    LONG factinfo;
    char data[4];
    LONG datalen;
}G729A_HEAD, *PG729A_HEAD;

//+++ END +++ added by yxh for 2B+D rec, 2004.12.20

//+++start+++ added by xxh for support Pcm8, 2004.6.29

typedef struct tagPCM_8_HEAD
{
    char riff[4];
    LONG rifflen;
    char wavefmt[8];
    LONG fmtsize;
    short pcm_format;
    short mono;
    LONG sample_rate;
    LONG avgbyte;
    short blockalign;
    short bits;
    char data[4];
    LONG datalen;
}PCM_8_HEAD, *PPCM_8_HEAD;

//+++end+++  added by xxh for support Pcm8, 2004.6.29

typedef struct { 
    WORD  wFormatTag; 
    WORD  nChannels; 
    DWORD nSamplesPerSec; 
    DWORD nAvgBytesPerSec; 
    WORD  nBlockAlign; 
    WORD  wBitsPerSample; 
    WORD  cbSize; 
} SHWAVEFORMATEX; 

//+++start+++added by xxh for 支持vox格式, 2003.8.25

typedef struct tagADPCM_STATUS
{
    short last;
    short step_index;
}ADPCM_STATUS, *PADPCM_STATUS ;

//+++end+++added by xxh for 支持vox格式, 2003.8.25

typedef struct tagIDXSEGINFO
{
    int  nSegNo;   //segment number of index data
    LPBYTE pbDot;   //start address of index data
    DWORD dwSize;   //Size of index data
    int  nCodec;   //CODEC format of index data
    int  nTrans;   //transform flag of index
    BOOL bLockFlag;
    ADPCM_STATUS adCode_stat; //added by xxh for 支持vox格式, 2003.8.25
}IDXSEGINFO, *PIDXSEGINFO;

typedef struct tagFILEINFO
{
    int   nCodec;
    int   nTrans;

    char  szFileName[MAX_PATH];
    HANDLE  hFile;
    int   nIsWav;
    DWORD  dwWavHeadLen;
    DWORD  dwFileSize;
    DWORD  dwStartPos;
    DWORD  dwPlayDataLen;
    DWORD  dwPlayDataLeft;
// CRITICAL_SECTION csPlayHandle; //appended by xxb, for 停录放音会出现句柄无效,2003.7.18
    ADPCM_STATUS adCode_stat; //added by xxh for 支持vox格式, 2003.8.25
    ADPCM_STATUS adPauseStored; //added by xxh for 支持vox格式, 2003.8.25
}FILEINFO, *PFILEINFO;

typedef struct tagMEMLISTINFO
{
    int   nCodec;
    int   nTrans;
    LPBYTE  pBuf;
    DWORD  dwDataLen;
}MEMLISTINFO, *PMEMLISTINFO;

#pragma pack()

enum
{
    CHKPLAY_PLAYING,
    CHKPLAY_NORMAL_END,
    CHKPLAY_DTMF_END,
    CHKPLAY_BURGEIN,
    CHKPLAY_REMOTEHANGUP_END, //added by xxb for 恒生,01.09,2002 +++++
    CHKPLAY_APPLICATION_END, //added by xxb for 恒生,01.09,2002 +++++
    CHKPLAY_PAUSED,//added by xxb,2002.8.2
    CHKPLAY_LINKFROM_END,//Added by xxb, for 因下总线而中止,2003.04.17
    CHKPLAY_NETDISCONNECT,//Added by yxh for 网络文件放音改进, 2003.09.30

    PSTIMER_IDLE,
    PSTIMER_WAIT_HWSTART,// added by xxb,2001.10.25
    PSTIMER_WAIT_HWSTOP,
    PSTIMER_FILE_A,
    PSTIMER_FILE_B,
    PSTIMER_INDEX_A,
    PSTIMER_INDEX_B,
    PSTIMER_FILELIST_A,
    PSTIMER_FILELIST_B,
    PSTIMER_MEMLIST_A,
    PSTIMER_MEMLIST_B,
    PSTIMER_FSK_A,
    PSTIMER_FSK_B,

    PLAY_NULL,
    PLAY_FILE,
    PLAY_FILE_PAUSED,
    PLAY_FILELIST,
    PLAY_INDEXLIST,
    PLAY_MEM,
    PLAY_MEMLIST,
    PLAY_FSK,
    PLAY_MONITOR, // added by xxb,2001.11.21
    PLAY_MEMBLOCK
};

enum
{
    S_RCVFSK_IDLE,
    S_RCVFSK_WaitMark,
    S_RCVFSK_WaitEndCode,
    S_RCVFSK_WaitMsgSize,
    S_RCVFSK_WaitMsgEnd,
    S_RCVFSK_WaitLen
};
#ifdef MPC8309_LINUX
#pragma pack()
#else
//#pragma pack(1)
#endif
//added by xxb for 恒生,01.09,2002 +++++
typedef BOOL (WINAPI *PLAYMEMBLOCKHANDLER)(int ch, int nEndReason, PUCHAR pucBuf, DWORD dwStopOffset, PVOID pV);

typedef struct tagMEMBLOCK_PLAYOBJECT
{
    int  nFormat;    // play format: 6-ALAW, 7-ULAW, 17-ADPCM
    LPBYTE pBuf;     // Pointer to a buffer that user specifies to play.
	LPBYTE pPcm8Buf;	 //Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
 	LPBYTE pUserBuf;	//Add by pgy SC-3069 for PCM8 Mem Rec & Play,2009/06/11
   DWORD dwBufSize;    // The size of the user specified bufer.
    PVOID pOnPlayMemBlockDone; // Pointer to a function that user specifies to call
    // on MemBlock played.
    PVOID pV;

    DWORD dwMappedStartPos;
    DWORD dwMappedEndPos;

    DWORD dwStartOffset;
    BOOL bPendingMark;
    DWORD dwPlaySize;
}MEMBLOCK_PLAYOBJECT, *PMEMBLOCK_PLAYOBJECT;

#define MAX_PLAYMEMBLOCK 3

typedef struct tagMEMBLOCK_PLAYLIST
{
    int    nInPos;
    int    nOutPos;
    
    CRITICAL_SECTION ListLock;
    MEMBLOCK_PLAYOBJECT MemBlockEntry[MAX_PLAYMEMBLOCK];
    BOOL    bListIsEmpty;
}MEMBLOCK_PLAYLIST, *PMEMBLOCK_PLAYLIST;

//added by xxb for 恒生,01.09,2002 -----

typedef struct tagPLAY_OP
{
    BOOL  bEnOpPlay;

    LPBYTE  puPlayBuf;
    int   nHwDfltPlayCodec;
    BOOL  bDSPF;    //DTMF stop-play flag
    BOOL  bBISPF;    //BARGEIN stop-play flag
    int   nType;
    int   nTimerStat;

	int   nOrgCodec;
    int   nCurCodec;  //for calculating play-time
    DWORD  dwDataPlayed; //for calculating play-time and play%
    DWORD  dwDataLen;  //for calculating play-time and play%

    FILEINFO PlayFile;

    int   nFileListLen;  //segment number of index data
    int   nFileListPos;
    //FILEINFO FileList[MAX_LIST]; //Masked by xxb for 列表放音中最大列表数不可调,2003.3.7
    PFILEINFO pFileList;   //Added by xxb for 列表放音中最大列表数不可调,2003.3.7

    int   wIdxListLen;  //segment number of index data
    int   wIdxListPos;
    //IDXSEGINFO IdxList[MAX_LIST]; //Masked by xxb for 列表放音中最大列表数不可调,2003.3.7
    PIDXSEGINFO pIdxList;    //Added by xxb for 列表放音中最大列表数不可调,2003.3.7

    WORD  wMemListLen;  //segment number of index data
    WORD  wMemListPos;
    //MEMLISTINFO MemList[MAX_LIST];//Masked by xxb for 列表放音中最大列表数不可调,2003.3.7
    PMEMLISTINFO pMemList;  //Added by xxb for 列表放音中最大列表数不可调,2003.3.7

    //added by xxb for 恒生,01.09,2002 +++++
    BOOL  bEnHSPFlag;
    int   nEndReason;
	BOOL  bInStopMemBlock;	//指示目前正在stopmemblockplay函数中。

    MEMBLOCK_PLAYLIST MemBlockList;
    DWORD   dwSysBufSize; //sytem play buffer: buffer size
    //added by xxb for 恒生,01.09,2002 -----
    MEMBLOCK_PLAYOBJECT  MemBlockPlaying; //appended by xxb, for 双缓冲放音同一缓冲多次回调, 2003.07.31

    // Decompress buffer for MPEG Layer-3.
    // Appended by xxb,2002.9.27
    LPBYTE   puDeCompressBuf;
    LPBYTE   puDecBufRemain;
    DWORD   cbRemain;
    DWORD   cbDecCompress;

    VOICEIOINFO  PlayBufferInfo;

    int    nPlayVolume;   //add by wangjiang for cPCI 2003.4.23
    LPSTR   lpDtmfStopPlayCharSet; //add by wangjiang for cPCI 2003.4.23
    UCHAR   ucDtmfStopPlayCharSetLen; //add by wangjiang for cPCI 2003.4.23
    BOOL            bAlreadySetNewPlayPos;   // add by cqb for 项目20030813, 当播放文件处于暂停状态时，此变量表示是否设置了新的播放位置
    //added by xxh for 支持vox格式, 2003.8.25
    DWORD   dwLastPlayed;// 用来保存ReadToFile里最后的长度

    //added by xxb,for 事件驱动,2004.05.14
    DWORD   dwStartIntNum; //保存文件放音启动时间(硬件中断为刻度).
    DWORD   dwMemPlayOffset; //added by xxb,for 事件驱动,2004.05.14
    DWORD   dwMemPlayBufSize;//added by xxb,for 事件驱动,2004.05.14

    CRITICAL_SECTION csPlayOp; //added by xxb, for p->pFskDataBuf访问保护,2005.08.05

    BOOL            bEnVOXSoftDecode;   //added by mengjin for VOX Play,2005.7.19
    BOOL            bEnVOXHardDecode;   //added by mengjin for VOX Play,2005.7.19
    BOOL            bEnADPCMDecode;     //added by mengjin for VOX Play,2005.8.10

    //无总线监听.
    LPBYTE  puListenBuf;
    DWORD  dwMaxBufLen;
    DWORD  dwBufLen;
    DWORD  dwOffsetRec;
	LPBYTE	puPcm8Buf; //Add by pgy SC-3069 for PCM8 Mem Rec,2009/06/11
	LPBYTE	puPcm16Buf;//Add by cy SC-5809  for PCM16 Mem Play,2011/01/13
	LPBYTE  puMP3Buf;//Add by cy 2011-1-20 for sc-5812 begin
	DWORD   dwTotalDatePlayLen;
	DWORD   dwTotalDatePlayTime;
	DWORD   dwDatePlayedTime;
	BOOL	bCallWait;
}PLAY_OP, *PPLAY_OP;


#define PRERECORD_ONSOUND 0
#define PRERECORD_ALWAYS 1

//added by xxb for 恒生,01.09,2002 +++++
//typedef BOOL (WINAPI *RECORDMEMBLOCKHANDLER)(int ch, int nEndReason, PUCHAR pucBuf, DWORD dwStopOffset, PVOID pV);//masked by jyp for duplicated define, SC-3088, 2009.6.16

typedef struct tagMEMBLOCK_RECOBJECT
{
    int   nFormat;
    LPBYTE  pBuf;
    DWORD  dwBufSize;
    RECORDMEMBLOCKHANDLER pOnRecMemBlockDone;
    PVOID  pV;

    DWORD dwWriteOffset;
}MEMBLOCK_RECOBJECT, *PMEMBLOCK_RECOBJECT;

#define MAX_RECMEMBLOCK 3

typedef struct tagMEMBLOCK_RECLIST
{

    int    rec_in_pos;
    int    rec_out_pos;
    CRITICAL_SECTION ListLock;
    MEMBLOCK_RECOBJECT MemBlockEntry[MAX_RECMEMBLOCK];
}MEMBLOCK_RECLIST, *PMEMBLOCK_RECLIST;

//added by xxb for 恒生,01.09,2002 -----

typedef struct tagREC_OP
{
    BOOL  bEnOpRecAGC;
    BOOL  bEnOpRec;
    BOOL  bEnOpRecMixer;
    BOOL  bDotMp3File;   //added by sh for 播放数据长度小于1S声音文件有问题，2007.6.12
    char  szFileName[MAX_PATH];//added by sh for 播放数据长度小于1S声音文件有问题，2007.6.12
    BOOL  bEnRecMixer;
    int   nRecMixerVolume;

    LPBYTE  puRecBuf;
    int   nDfltRecCodec;

    int   nRecType;
    int   nTimerStat;
	//+++start+++	added by wangfeng for synIPR, 2011.06.16
	int   nRecState;	//录音状态0表示结束1表示进行中2表示被暂停 
	DWORD dwRecTime;	//录音持续的时间
	DWORD dwRecLastTime;//录音还剩余的时间
	//+++ end+++	added by wangfeng for synIPR, 2011.06.16

    IMA_ADPCM_HEAD ImaHead;
    PCM_HEAD  PcmHead;
    PCM_8_HEAD  Pcm_8Head; //added by xxh for support pcm8, 2004.6.29

    MPEGLAYER3_HEAD MpegLayer3Head;
    //+++start+++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
    REAL_MP3_HEAD RealMp3Head;
    ID3V1   Id3V1;
    BOOL   bCheckMp3Frame;
    //+++ end +++ added by sh for modifying *.mp3 file header from WAV to ID3,2007-11-6
    HANDLE  hFile;
	//+++++START+++++ added by yjl for SC-1915, 2008.11.12
	BOOL		bStereoRec;				//本通道是否正在进行立体声录音
	int			nStereoCh;				//与本通道一起相对的通道
	HANDLE		hStereoFile;			//立体声文件句柄
	BYTE		RecStereoBuf[20000];	//立体声数据缓冲
	DWORD		dwStereoDataLen;		//立体声数据长度
	int			nOldRecType;			//记录通道在进行立体声之前的录音状态
	char		szTempPath[MAX_PATH];	//记录临时录音文件路径
	//+++++ END +++++ added by yjl for SC-1915, 2008.11.12
    int   nIsWav;
    int   nCodec;
    //int   nTrans; masked by jyp for sc-4865, 在HwDll中进行内部格式转换
    
    DWORD  dwDataLen;
    DWORD  dwRecordedDataLen;

    DWORD  dwTruncateTail;  //time(ms) identifying how many bytes should be truncated or not when recording is canceled

    int   nEndReason;
    BOOL  bEnHSRFlag;   // the flag of remote hangup stop record ( TRUE:stop ,FASLE :nothing )

    MEMBLOCK_RECLIST MemBlockRecList; //added by xxb for 恒生,01.09,2002 +++++
    DWORD  dwLastRecOffset; //added by xxb for 恒生,01.09,2002 +++++

    char  szDtmfCharSet[20]; //added by xxb,2002.01.28
    DWORD  dwDtmfHold; //time(ms) DTMF holded.
    //added by xxb,2002.9.24

    DWORD  dwSysRecBufSize; //sytem play buffer: buffer size appended by xxb for support GSM,2002.4.8
    DWORD  dwLastRecognizeOffset;

	DWORD  dwCallbackRecToMemBytes;

    // compress uLaw pcm data to MPEG Layer-3 data.
    LPBYTE  puCompressBuf; // Appended by xxb,2002.9.27
    DWORD  cbCompressRemain; // Appended by xxb,2002.9.27

    BOOL  bMp3TimeRec; //added by xxh for time Mp3 rec, 2006.8.30
    DWORD  dwMp3Sample; //added by xxh for soft mp3 rec, 2006.7.18
    DWORD  dwMp3StartPos; //added by xxh for soft mp3 rec, 2006.7.18
    BOOL  bEnMp3Rec;// Appended by xxb,2002.10.24
    BOOL  nChListenedRec;// Appended by xxb,2002.10.25
    //Channel is recored for listened by nChListenedRec channel.
    LPBYTE  puCompressDestBuf; // Appended by xxb,2002.10.25
    int   nRecVolume; // Appended by xxb,2002.11.01
    FIFOQUEUE pRecQ;
    LPRECTOMEM lpfnRecToMem; // Appended by xxb,2002.12.02
	LPRECTOMEMB	lpfnRecToMemB; // Appended by jyp, sc-2059, 2008.12.02
    PVOID  pV;//added by sh for SsmRecToFileB, 2006.07.28

//  masked by jyp for SC-2059, 2008.12.03
//	sc-1124 改进的内容是 sc-2059的一部分， 现注释掉
//	int         SelRecFlag;//added by gaoliang for SC-1124pVoid=NULL时调用SsmRecToFileB函数几秒后程序崩溃2008/06/12
    //+++BEGIN+++ Appended by xxb, for SsmRecToFileA回调时间可调, 2003.06.24
    DWORD  dwAppSetCallbackTime; //ms
    int   nTotalSeg;
    LPBYTE lpCallbackBuf;	//add by pgy for DS-2582,申请一块临时回调缓冲区，大小就是一次固定回调的大小。
	DWORD dwLastCallbackPos;	//上一次回调结束缓冲区位置
    //+++END+++ Appended by xxb, for SsmRecToFileA回调时间可调, 2003.06.24

    //+++BEGIN+++ appened by xxb,for BargIn录音回退, 2003.06.24
    BOOL  bSaveToFileOnBargin;
    BOOL  bBarginDetected;
    DWORD  dwRollbackTime;
    CRITICAL_SECTION csOpFile;
	CRITICAL_SECTION csOpStereoFile;
    DWORD  dwRecordDataNoUsed;
    DWORD  dwLastWrite;
    //+++BEGIN+++ appened by xxb,for BargIn录音回退, 2003.06.24

    //BOOL  bRecSwitch; //add by wangjiang for cPCI 2003.4.23	//masked by wangfeng for sc-4650, 2010.04.30
	int nRecAGCSwitch;	//added by wangfeng for sc-4650, 2010.04.30
    UCHAR  bNoModuleChBusRec; //added by xxh for 10f, 2004.5.16
    int   nHwRecording;//added by xxb, for 增加硬件在同一中断时间内停止启动命令的防错保护,2004.07.14

    int   nHwRecStep;//added by xxb,for 事件驱动,2004.05.14
    //added by xxb,for 事件驱动,2004.05.14
    DWORD   dwStartRecIntNum; //保存文件放音启动时间(硬件中断为刻度).
    DWORD   dwMemRecOffset;//added by xxb,for 事件驱动,2004.05.14
    DWORD   dwMemRecBufSize;//added by xxb,for 事件驱动,2004.05.14

    //+++START+++ added by yxh for 2B+D rec, 2004.12.20
    G729A_HEAD  G729AHead;
    BOOL   bEnG729ARec;
    //+++ END +++ added by yxh for 2B+D rec, 2004.12.20

    //++Start+added by menghjin for VOX Rec,2005.7.4
    BOOL            bEnADPCMRec;
    BOOL            bEnVOXRec;
// VOX_HEAD        VOXHead;
    //++Start+added by menghjin for VOX Rec,2005.7.4

    //+++start+++ added by cxq for GSM RecToMem, 2006.08.22
    DWORD  dwGsmRecBufSize;
    DWORD  dwGsmOffset;
    LPBYTE  puGsmRecBuf;
    //+++ end +++ added by cxq for GSM RecToMem, 2006.08.22

    BOOL  bEnGsmRec;//added by cxq for gsm, 2006.12.26

    int   mp3_bps; //=1, 8k  bps; =2 16k bps.
}REC_OP, *PREC_OP;

typedef void (WINAPI  *RXDTMFHANDLER)(int ch, char cDtmf, int nDTStatus, PVOID pV);  //appended by xxb for 恒生,01.09,2001

typedef struct tagRXDTMF_OP
{
    BOOL bEnHwOpRxDtmf;
    BOOL bEnRxDtmf;

    PCHAR pcDot;  //start address
    PCHAR pszDtmf; //SsmGetDtmfStrA start address
    WORD wIn;  //offset of writing pointer
    WORD wOut;  //offset of reading pointer

    DWORD dwWaitDtmfTimeOut;//modified by gaoliang for SC-3719 函数SsmSetWaitDtmf等待超时的时间不正确2009/10/22
    WORD wWaitDtmfMaxLen;
// char cWaitDtmfEndChar; //masked by xxb, for 多个接收结束字符,2004.10.20
    char szWaitDtmfEndChar[17];//added by xxb, for 多个接收结束字符,2004.10.20
    BOOL bWaitDtmfWithEndChar;

    DWORD dwWaitDtmfTimeOutCount;//modified by gaoliang for SC-3719 函数SsmSetWaitDtmf等待超时的时间不正确2009/10/22
    WORD wWaitDtmfCurLen;
    char szWaitDtmfBuf[MAX_WAIT_DTMF_LEN+1];
    WORD wWaitDtmfResult;

    BOOL b8A8UGetNumflag;

    RXDTMFHANDLER pfOnRcvDtmf; //appended by xxb for 恒生,01.09,2002
    PVOID  pvUserp; //appended by xxb for 恒生,01.09,2002

}RXDTMF_OP, *PRXDTMF_OP;

//add by cy for sc-5976 at 2011-3-15 begin
typedef struct tagRXMF_OP
{
    PCHAR pcDot;  //start address
    PCHAR pszDtmf; //SsmGetDtmfStrA start address
    WORD wIn;  //offset of writing pointer
    WORD wOut;  //offset of reading pointer

}RXMF_OP, *PRXMF_OP;
//add by cy for sc-5976 at 2011-3-15 end

typedef struct tagTXDTMF_OP
{
    BOOL  bEnHwOpTxFlash;

    PCHAR  pcTxDtmfBuf;
    WORD  wIn;  //offset of writing pointer
    WORD  wOut;  //offset of reading pointer

    WORD  wTxFlashTime;
    WORD  wTxFlashCharTime; // appended by LM for 上海刘锦宏,2001.11.02
    WORD  wTimeOutCount;
    int   nStep;
    WORD  wOnTime;
    WORD  wOffTime;
    UCHAR  ucSetRxDtmfOff;
}TXDTMF_OP, *PTXDTMF_OP;

//发送信号音操作
enum
{
    DIAL_TONE = 0,
    BUSY_TONE = 1,
    RINGECHO_TONE = 2,
    HANGUP_TONE = 3,
    USERDEFINED_TONE = 4,
	REVERT_RINGECHO_TONE = 5,
    NULL_TONE
};

typedef struct tagTXTONE_OP
{
    BOOL  bEnHwOpSetTxTonePara;

    int   nFreq1;  //取值范围：300Hz~3400Hz，缺省值为450Hz
    int   nVolume1; //取值范围：-7~+6，-7表示不使用该频率，缺省值为0
    int   nFreq2;  //取值范围：300Hz~3400Hz，缺省值为450Hz
    int   nVolume2; //取值范围：-7~+6，-7表示不使用该频率，缺省值为0
}TXTONE_OP, *PTXTONE_OP;

//#pragma pack()


///////////////////////////////////////////////////////////////////////////////////////////
///////////////////////////// CALL DEFINITION /////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////////////////////////

//++++START++++ appended by cxg,02.20,2002 for API-DEBUG
#define AUTODIAOFAILUREREASON_TO_STRING(wAutoDialFailReason, s) \
    switch(wAutoDialFailReason)\
    {\
    case ATDL_NULL        : wsprintf(s,"ATDL_NULL"); break;\
    case ATDL_Cancel        : wsprintf(s,"ATDL_Cancel"); break;\
    case ATDL_WaitDialAnsTimeout     : wsprintf(s,"ATDL_WaitDialAnsTimeout"); break;\
    case ATDL_WaitRemotePickupTimeout   : wsprintf(s,"ATDL_WaitRemotePickupTimeout"); break;\
    case ATDL_PcmSyncLos       : wsprintf(s,"ATDL_PcmSyncLos"); break;\
    case ATDL_Mtp3Unusable      : wsprintf(s,"ATDL_Mtp3Unusable"); break;\
    case ATDL_RcvSSB        : wsprintf(s,"ATDL_RcvSSB"); break;\
    case ATDL_RcvSLB        : wsprintf(s,"ATDL_RcvSLB"); break;\
    case ATDL_RcvSTB        : wsprintf(s,"ATDL_RcvSTB"); break;\
    case ATDL_RcvUNN        : wsprintf(s,"ATDL_RcvUNN"); break;\
    case ATDL_RcvSEC        : wsprintf(s,"ATDL_RcvSEC"); break;\
    case ATDL_RcvCGC        : wsprintf(s,"ATDL_RcvCGC"); break;\
    case ATDL_RcvNNC        : wsprintf(s,"ATDL_RcvNNC"); break;\
    case ATDL_RcvCFL        : wsprintf(s,"ATDL_RcvCFL"); break;\
    case ATDL_RcvLOS        : wsprintf(s,"ATDL_RcvLOS"); break;\
    case ATDL_RcvSST        : wsprintf(s,"ATDL_RcvSST"); break;\
    case ATDL_RcvACB        : wsprintf(s,"ATDL_RcvACB"); break;\
    case ATDL_RcvDPN        : wsprintf(s,"ATDL_RcvDPN"); break;\
    case ATDL_RcvEUM        : wsprintf(s,"ATDL_RcvEUM"); break;\
    case ATDL_RcvADI        : wsprintf(s,"ATDL_RcvADI"); break;\
    case ATDL_RcvBLO        : wsprintf(s,"ATDL_RcvBLO"); break;\
    case ATDL_DoubleOccupy      : wsprintf(s,"ATDL_DoubleOccupy"); break;\
    case ATDL_CircuitReset      : wsprintf(s,"ATDL_CircuitReset"); break;\
    case ATDL_BlockedByRemote     : wsprintf(s,"ATDL_BlockedByRemote"); break;\
    case ATDL_SS1WaitOccupyAckTimeout   : wsprintf(s,"ATDL_SS1WaitOccupyAckTimeout"); break;\
    case ATDL_SS1RcvCAS_HANGUP     : wsprintf(s,"ATDL_SS1RcvCAS_HANGUP"); break;\
    case ATDL_SS1RcvA4       : wsprintf(s,"ATDL_SS1RcvA4"); break;\
    case ATDL_SS1RcvA5       : wsprintf(s,"ATDL_SS1RcvA5"); break;\
    case ATDL_SS1RcvUndefinedAx     : wsprintf(s,"ATDL_SS1RcvUndefinedAx"); break;\
    case ATDL_SS1RcvUndefinedAxOnTxCallerId  : wsprintf(s,"ATDL_SS1RcvUndefinedAxOnTxCallerId"); break;\
    case ATDL_SS1WaitAxTimeout     : wsprintf(s,"ATDL_SS1WaitAxTimeout"); break;\
    case ATDL_SS1WaitAxStopTimeout    : wsprintf(s,"ATDL_SS1WaitAxStopTimeout"); break;\
    case ATDL_SS1WaitAxTimeoutOnTxCallerId  : wsprintf(s,"ATDL_SS1WaitAxTimeoutOnTxCallerId"); break;\
    case ATDL_SS1WaitAxStopTimeoutOnTxCallerId : wsprintf(s,"ATDL_SS1WaitAxStopTimeoutOnTxCallerId"); break;\
    case ATDL_SS1RcvKB2       : wsprintf(s,"ATDL_SS1RcvKB2"); break;\
    case ATDL_SS1RcvKB3       : wsprintf(s,"ATDL_SS1RcvKB3"); break;\
    case ATDL_SS1RcvKB4       : wsprintf(s,"ATDL_SS1RcvKB4"); break;\
    case ATDL_SS1RcvKB5       : wsprintf(s,"ATDL_SS1RcvKB5"); break;\
    case ATDL_SS1RcvUndefinedKB     : wsprintf(s,"ATDL_SS1RcvUndefinedKB"); break;\
    case ATDL_SS1WaitKBTimeout     : wsprintf(s,"ATDL_SS1WaitKBTimeout"); break;\
    case ATDL_SS1WaitKBStopTimeout    : wsprintf(s,"ATDL_SS1WaitKBStopTimeout"); break;\
    default           : wsprintf(s,"???"); break;\
    }

#define CHKAUTODIAL_TO_STRING(nChkAutodialResult, s) \
    switch(nChkAutodialResult)\
    {\
    case DIAL_STANDBY       : wsprintf(s,"DIAL_STANDBY"); break;\
    case DIAL_DIALING       : wsprintf(s,"DIAL_DIALING"); break;\
    case DIAL_ECHOTONE      : wsprintf(s,"DIAL_ECHOTONE"); break;\
    case DIAL_NO_DIALTONE   : wsprintf(s,"DIAL_NO_DIALTONE"); break;\
    case DIAL_BUSYTONE      : wsprintf(s,"DIAL_BUSYTONE"); break;\
    case DIAL_ECHO_NOVOICE  : wsprintf(s,"DIAL_ECHO_NOVOICE"); break;\
    case DIAL_NOVOICE       : wsprintf(s,"DIAL_NOVOICE"); break;\
    case DIAL_VOICE         : wsprintf(s,"DIAL_VOICE"); break;\
    case DIAL_VOICEF1       : wsprintf(s,"DIAL_VOICEF1"); break;\
    case DIAL_VOICEF2       : wsprintf(s,"DIAL_VOICEF2"); break;\
    case DIAL_NOANSWER      : wsprintf(s,"DIAL_NOANSWER"); break;\
    case DIAL_FAILURE       : wsprintf(s,"DIAL_FAILURE"); break;\
    case DIAL_INVALID_PHONUM: wsprintf(s,"DIAL_INVALID_PHONUM"); break;\
    default:     wsprintf(s,"???"); break;\
    }

#define PENDINGREASON_TO_STRING(nPendingReason, s) \
    switch(nPendingReason) \
    {\
    case ANALOGOUT_NO_DIALTONE:    wsprintf(s,"ANALOGOUT_NO_DIALTONE"); break;\
    case ANALOGOUT_BUSYTONE:     wsprintf(s,"ANALOGOUT_BUSYTONE"); break;\
    case ANALOGOUT_ECHO_NOVOICE:    wsprintf(s,"ANALOGOUT_ECHO_NOVOICE"); break;\
    case ANALOGOUT_NOANSWER:     wsprintf(s,"ANALOGOUT_NOANSWER"); break;\
    case ANALOGOUT_TALKING_REMOTE_HANGUPED: wsprintf(s,"ANALOGOUT_TALKING_REMOTE_HANGUPED"); break;\
    case ANALOGOUT_NOVOICE:     wsprintf(s,"ANALOGOUT_NOVOICE"); break;\
    case PEND_WaitBckStpMsg:     wsprintf(s,"PEND_WaitBckStpMsg"); break;\
    case SS1IN_BWD_KB5:      wsprintf(s,"SS1IN_BWD_KB5"); break;\
    case PEND_RemoteHangupOnTalking:   wsprintf(s,"PEND_RemoteHangupOnTalking"); break;\
    case PEND_AutoDialFailed:    wsprintf(s,"PEND_AutoDialFailed"); break;\
    case PEND_SsxUnusable:     wsprintf(s,"PEND_SsxUnusable"); break;\
    case PEND_CircuitReset:     wsprintf(s,"PEND_CircuitReset"); break;\
    case PEND_PcmSyncLos:     wsprintf(s,"PEND_PcmSyncLos"); break;\
    case PEND_CalleeHangupOnTalking:   wsprintf(s,"PEND_CalleeHangupOnTalking"); break;\
    case SS1OUT_NOANSWER:     wsprintf(s,"SS1OUT_NOANSWER"); break;\
    case SS1OUT_NOBWDACK:     wsprintf(s,"SS1OUT_NOBWDACK"); break;\
    case SS1OUT_DIALING_BWD_HANGUP:   wsprintf(s,"SS1OUT_DIALING_BWD_HANGUP"); break;\
    case SS1OUT_BWD_A5:      wsprintf(s,"SS1OUT_BWD_A5"); break;\
    case SS1OUT_BWD_KB5:      wsprintf(s,"SS1OUT_BWD_KB5"); break;\
    case SS1OUT_BWD_KB2:      wsprintf(s,"SS1OUT_BWD_KB2"); break;\
    case SS1OUT_BWD_KB3:      wsprintf(s,"SS1OUT_BWD_KB3"); break;\
    case SS1OUT_BWD_A4:      wsprintf(s,"SS1OUT_BWD_A4"); break;\
    case SS1OUT_BWD_KB4:      wsprintf(s,"SS1OUT_BWD_KB4"); break;\
    case SS1OUT_TIMEOUT_BWD_A:    wsprintf(s,"SS1OUT_TIMEOUT_BWD_A"); break;\
    case SS1OUT_TIMEOUT_BWD_A_STOP:   wsprintf(s,"SS1OUT_TIMEOUT_BWD_A_STOP"); break;\
    case SS1OUT_TIMEOUT_BWD_KB:    wsprintf(s,"SS1OUT_TIMEOUT_BWD_KB"); break;\
    case SS1OUT_TIMEOUT_BWD_KB_STOP:   wsprintf(s,"SS1OUT_TIMEOUT_BWD_KB_STOP"); break;\
    case SS1OUT_TIMEOUT_CALLERID_BWD_A1:  wsprintf(s,"SS1OUT_TIMEOUT_CALLERID_BWD_A1"); break;\
    case SS1OUT_TIMEOUT_CALLERID_BWD_A1_STOP:wsprintf(s,"SS1OUT_TIMEOUT_CALLERID_BWD_A1_STOP"); break;\
    case SS1OUT_UNDEFINED_CALLERID_BWD_A: wsprintf(s,"SS1OUT_UNDEFINED_CALLERID_BWD_A"); break;\
    case SS1OUT_UNDEFINED_BWD_A:    wsprintf(s,"SS1OUT_UNDEFINED_BWD_A"); break;\
    case SS1OUT_UNDEFINED_BWD_KB:   wsprintf(s,"SS1OUT_UNDEFINED_BWD_KB"); break;\
	case ISDN_CALLOVER:     wsprintf(s,"ISDN_CALLOVER"); break;\
	case ISDN_WAIT_RELEASE:     wsprintf(s,"ISDN_WAIT_RELEASE"); break;\
	case ISDN_HANGING:     wsprintf(s,"ISDN_HANGING"); break;\
	case ISDN_RELEASING:     wsprintf(s,"ISDN_RELEASING"); break;\
	case ISDN_UNALLOCATED_NUMBER:     wsprintf(s,"ISDN_UNALLOCATED_NUMBER"); break;\
	case ISDN_NETWORK_BUSY:     wsprintf(s,"ISDN_NETWORK_BUSY"); break;\
	case ISDN_CIRCUIT_NOT_AVAILABLE:     wsprintf(s,"ISDN_CIRCUIT_NOT_AVAILABLE"); break;\
	case PEND_CalleeHangupOnWaitRemotePickUp:     wsprintf(s,"PEND_CalleeHangupOnWaitRemotePickUp"); break;\
	case ISUP_HardCircuitBlock:     wsprintf(s,"ISUP_HardCircuitBlock"); break;\
	case ISUP_RemoteSuspend:     wsprintf(s,"ISUP_RemoteSuspend"); break;\
	case PEND_RcvHGBOrSGB:     wsprintf(s,"PEND_RcvHGBOrSGB"); break;\
	case ISDN_NO_ANSWER:     wsprintf(s,"ISDN_NO_ANSWER"); break;\
	case ISDN_CALL_REJ:     wsprintf(s,"ISDN_CALL_REJ"); break;\
	case PEND_RemoteHangupOnRinging:     wsprintf(s,"PEND_RemoteHangupOnRinging"); break;\
	case ISDN_NO_ROUTE:     wsprintf(s,"ISDN_NO_ROUTE"); break;\
	case ISDN_NO_ROUTE_TO_DEST:     wsprintf(s,"ISDN_NO_ROUTE_TO_DEST"); break;\
	case EM_USER_BUSY:     wsprintf(s,"EM_USER_BUSY"); break;\
	case EM_CH_ERROR:     wsprintf(s,"EM_CH_ERROR"); break;\
	case EM_LOCAL_HANGUP:     wsprintf(s,"EM_LOCAL_HANGUP"); break;\
	case EM_LOCAL_NOANSWER:     wsprintf(s,"EM_LOCAL_NOANSWER"); break;\
	case EM_REMOTE_HANGUP:     wsprintf(s,"EM_REMOTE_HANGUP"); break;\
	case EM_REMOTE_NOANSWER:     wsprintf(s,"EM_REMOTE_NOANSWER"); break;\
	case PEND_RemoteHangupOnSuspend:     wsprintf(s,"PEND_RemoteHangupOnSuspend"); break;\
	case PEND_CalleeHangupOnSuspend:     wsprintf(s,"PEND_CalleeHangupOnSuspend"); break;\
	case ISDN_NORMAL_UNSPEC:     wsprintf(s,"ISDN_NORMAL_UNSPEC"); break;\
	case IP_REMOTE_CRASH:		wsprintf(s,"IP_REMOTE_CRASH"); break;\
	case IP_REMOTE_CLOSE:		wsprintf(s,"IP_REMOTE_CLOSE"); break;\
	case IP_DIAL_TIMEOUT:		wsprintf(s,"IP_DIAL_TIMEOUT"); break;\
	case IP_REMOTE_REJECT:		wsprintf(s,"IP_REMOTE_REJECT"); break;\
 	/** start add by jince problem:DS-8908 增加转移成功通道挂起原因项的日志输出*/\
 	case IP_REFER_SUCCEED:      wsprintf(s,"IP_REFER_SUCCEED");break;\
    case IP_REFER_REFUSE:      wsprintf(s,"IP_REFER_REFUSE");break;\
 	/*** end ***/\
	case IP_STUN_FAILED:		wsprintf(s,"IP_STUN_FAILED");break;\
	case IP_INVITE_NORESPONSE:	wsprintf(s,"IP_INVITE_NORESPONSE");break;\
    default:         wsprintf(s,"???"); break;\
    }

#ifdef MPC8309_LINUX
#pragma pack()
#else
//#pragma pack(1)
#endif

typedef struct tagCALL_OP
{
    WORD  wCallStep;
    BYTE  btCallDir;
    DWORD  dwTimeCnt;
    BOOL  bPickup;
    int   nPendingReason;
    int   nBlockingReason;
    DWORD  dwLocalBlockFlag;

    DWORD  dwUnavailableFlag; // appended by cxg for V3.31,南京

    int   nHangupReason;  //add by wangjiang for  ISDN 2002.3.7, to inform the other side why i hangup

    //variables to control auto-dial operation
    WORD  wAutoDialResult;
    WORD  wAutoDialFailReason;

    //variables to control SS1-Call-Proc operation
    //Masked by xxb for 号码多位拦截 ,2003.2.26
    //BOOL  bRcvPhoNumHoldup;    //appended by cxg for looptest, 2002.08.27
    //Added by xxb for 号码多位拦截 ,2003.2.26 BOOL--> UCHAR
    UCHAR  ucRcvPhoNumHoldup;

    int   nAutoCallType;
    BOOL  bAutoSendKB;
    BYTE  btSigKB;
    BYTE  btSigKD;
    BYTE  btSigKA;

    char  pcRxPhoNumBuf[RxPhoNumBUFSIZE];
    int   nRxPhoNumPos;
	BYTE	ucCalling_Num[50];
	BYTE	ucCalling_Num_Len;
	BYTE	ucCalled_Num[50];
	BYTE	ucCalled_Num_Len;
    char  pcRx1stPhoNumBuf[RxPhoNumBUFSIZE];//added by xxb,2002.5.17
    int   nRx1stPhoNumPos;

    int   nMaxRxPhoNumLen;

    char  szRxCallerIdExBuf[RxCallerIdExBUFSIZE];
    int   nRxCallerIdLenEx;
    int   nRxOldCallerIdLenEx;
    int   nRxCallerIdWaitTime;

    char  szRxCallerIdBuf[RxCallerIdBUFSIZE];
    int   nRxCallerIdLen;
    int   nRxCallerIdPos;

    //+++start+++ added by xxh for SsmGetCallerName, 2006.6.29
    char  szRxCallerName[RxCallerIdBUFSIZE];
    int   nRxCallerName;
    //+++end+++  added by xxh for SsmGetCallerName, 2006.6.29

    char  szAutoDialBuf[AutoDialBUFSIZE];
    char  szAutoDialSubAddr[AutoDialSubAddrSIZE]; //add by wangjiang 2002.4.2
	UCHAR ucAutoDialSubAddressLen;
    int   nTxPhoNumLen;
    int   nTxPhoNumPos;

    char  szTxCallerIdBuf[TxCallerIdBUFSIZE];
    int   nTxCallerIdPos;
    int   nTxCallerIdLen;

	char  szTxRedirectingNum[TxRedirectingNumSIZE];	//add by yjl for SC-3391 设置改发的号码，2009/8/24
	int   nTxRedirectingNumLen;

    DWORD  dwDtmfCallerIDInterTimeOut; //added by xxb, for DTMF主叫字符接收间隔超时, 2004.10.20
    DWORD  dwLastRcvCharTime; //added by xxb, for DTMF主叫字符接收间隔超时, 2004.10.20


    BOOL        bCallIn;  //标志模拟外线是否作为被叫 added by ouyang for 在远端摘机时驱动检测到远端挂机,2003.4.18

    WORD        wDisablePolarReverse;//add by ouyang for 增加判断远端挂机检测条件设置 2003.7.15

    BOOL  bPhoNumIntegrity;//监控所得到的电话号码是否完整 added by yxh for SS1Spy, 2003.06.27

    WORD        wReleaseReason;//added by ouyang for isup,2003.9.20

    //++start++added by ouyang for ToRinging,2004.05.09
    BOOL        bToRingingDelayTime;
    WORD        wDelayTimeCnt;
    //++end++added by ouyang for ToRinging,2004.05.09

    BOOL        bAutoSendINF;//added by liuby 04.7.27 for 等待设置主叫号码
    BOOL        bAutoSendGSM;//added by liuby 04.7.27 for 等待设置主叫号码

    //++Start++added by liuby for 原被叫地址
    char  szTxOriginalCalleeIdBuf[TxCallerIdBUFSIZE];
    UCHAR  ucOriginalCalleeAddrInd;
    int   nTxOriginalCalleeIdLen;
    //++End++added by liuby for 原被叫地址

    //++Start++added by cxq for 用户业务信息,2005.6.29
    char  szSubscriberSI[20];
    int   nSubscriberSILen;
    //++ End ++added by cxq for 用户业务信息,2005.6.29
    //++Start++added by cxq for 任选前向呼叫表示语,2005.9.14
    char  cOptionalFCI;
    BOOL  bOptionalFCI;
    //++ End ++added by cxq for 任选前向呼叫表示语,2005.9.14

    int   nISDNNetWaitRemotePickup; //added by xxb for 060105-new-北京华其先达-判别isdn在回铃状态时是否是因为alerting消息造成,2006.2.7

    //+++Start+++ for h323 test, added by wza for voip-group-h323 ,2006.08.02
    int   nH323RemoteNumLen;      //H323中远端设置的主叫号码长度
    char  szH323RemoteNumBuf[TxCallerIdBUFSIZE]; //H323中，被叫时，取得的远端设置的主叫号码
    char  szH323CalleeNumBuf[TxCallerIdBUFSIZE]; //H323中，主叫时，设置的被叫号码
    int   nH323UsingCoderType;     //H323通话中实际使用的Codec
    char  szH323TxDtmfBuf[RxPhoNumBUFSIZE];  //H323中发送DTMF的缓存
    //int  nH323TxDtmfSendingPos;     //H323中当前发送DTMF缓存的位置
    //int  nH323TxDtmfStorePos;     //H323中用户输入的要发送的DTMF存在缓存中的结束位置
    //int  nH323SendingDtmf;      //标志DTMF发送状况 0:没有发送任务，1:正在发送 -1:出错
    //+++ End +++ for h323 test added by wza for voip-group-h323 ,2006.08.02
	int nMaxWaitAutoDialAnswerTime;// +++start+++ added by yy for SC-5215, 2010.08.24

	//+++Start+++   added by liuyong for support Kewl Start, 2011.7.21
	WORD kewlStartCnt; 
	//+++End+++     added by liuyong for support Kewl Start, 2011.7.21
	UCHAR		ucContinuity;	//连接性质表示语 //SC-3220 by pgy

}CALL_OP, *PCALL_OP;

//+++start+++ added by xxh for 北京强讯, 2002.03.22

typedef struct tagOVERALL_ENERGY_FLAG
{
    WORD wOutputFlag; //输出标识变量
    WORD wInstantFlag; //实时标识量
    WORD wMaxTimeFlag; //wMaxTimeFlag>=wMaxTime时，wOutputFlag被赋值。
    WORD wMinTime;  //最小时间 per 16ms
    WORD wMaxTime;  //最大时间 per 16ms
    WORD wLowCount;
    WORD wHighCount;
}OVERALL_ENERGY_FLAG, *POVERALL_ENERGY_FLAG;

//+++end+++ added by xxh for 北京强讯, 2002.03.22

//+++START+++ added by sh for New Tone Detector, 2008-05-13.
#define TDITEM_DRIVERRESERVED 0xF000 //从0xF000开始的Item编号被驱动保留使用
#define TDITEM_DRIVERUSED_INIT 0xFFFF //初始化的Item编号值，无检测结果的输出Item编号使用该值
#define TDITEM_NULL 50 //Modify by pgy for SC-1658 make compatible with old tone detector,2008/09/12
//
//原信号音检测器由两组组成，且每组支持最多四种周期的忙音检测
//
enum
{
    Dial_1st,
    Dial_1st_F1,
    Dial_1st_F2,
    Dial_2nd,
    Dial_2nd_F1,
    Dial_2nd_F2,
    Echo_1st,
    Echo_1st_F1,
    Echo_1st_F2,
    Echo_2nd,
    Echo_2nd_F1,
    Echo_2nd_F2,
    UserDefined_1st,
    UserDefined_1st_F1,
    UserDefined_1st_F2,
    UserDefined_2nd,
    UserDefined_2nd_F1,
    UserDefined_2nd_F2,
    Busy_1st_Period1,
    Busy_1st_Period1_F1,
    Busy_1st_Period1_F2,
    Busy_1st_Period2,
    Busy_1st_Period2_F1,
    Busy_1st_Period2_F2,
    Busy_1st_Period3,
    Busy_1st_Period3_F1,
    Busy_1st_Period3_F2,
    Busy_1st_Period4,
    Busy_1st_Period4_F1,
    Busy_1st_Period4_F2,
    Busy_2nd_Period1,
    Busy_2nd_Period1_F1,
    Busy_2nd_Period1_F2,
    Busy_2nd_Period2,
    Busy_2nd_Period2_F1,
    Busy_2nd_Period2_F2,
    Busy_2nd_Period3,
    Busy_2nd_Period3_F1,
    Busy_2nd_Period3_F2,
    Busy_2nd_Period4,
    Busy_2nd_Period4_F1,
    Busy_2nd_Period4_F2,
    F1_Tone,
    F2_Tone,
    OLD_TD_ITEM
};

//#define OLD_TD_ITEM  16  //Mark by pgy for SC-1658 make compatible with old tone detector,2008/09/12
#define Default_Freq1 450
#define Default_Freq2 0
#define Default_Freq3 0
#define Default_HighFilterPoint 4
#define Default_LowFilterPoint  10
#define Default_FreqErrRange 40
#define Default_EnergyRatio  50
#define Default_TimeRatio  20
#define F1_Freq     1100
#define F2_Freq     2100

enum
{
    INTERIORITEM_VOICE = 0,
    INTERIORITEM_ECHO_NOVOICE,
    INTERIORITEM_NOVOICE,
    INTERIORITEM_NULL,
};

enum
{
    TONEDETECTORBIN_A = 0,   //老bin老算法
    TONEDETECTORBIN_B,    //新bin新算法
    TONEDETECTORBIN_NULL,
};

enum
{
    TONEDETECTORMODE_A = 0,   //原模式
    TONEDETECTORMODE_B,    //新模式
    TONEDETECTORMODE_NULL,
};

enum
{
    ITEMMODE_CONTINUOUS = 0,  //连续性
    ITEMMODE_PERIODOC,    //周期性
    ITEMMODE_SIT,     //SIT
    ITEMMODE_NULL,
};

enum
{
    ITEMWORKCONDITION_ATFFT = 0, //工作在DSP做FFT分析
    ITEMWORKCONDITION_ATFSK,  //工作在DSP接收FSK
    ITEMWORKCONDITION_NULL,
};

enum
{
    SITPROCESS_0 = 0,
    SITPROCESS_1,
    SITPROCESS_2,
    SITPROCESS_NULL,
};

enum
{
    PERIODEND_ATLOW = 0,
    PERIODEND_ATLOWTOHIGH,
    PERIODEND_NULL,
};

enum
{
    STD_WaitON = 0,
    STD_CountON,
    STD_WaitOFF,
    STD_CountOFF,
    STD_NULL,
};

typedef struct tagTD_DSPSTATE
{
    DWORD dwOverallEnergy;
    DWORD dwPeakFreq1;
    DWORD dwPeakFreq2;
    DWORD dwPeakEnergy1;
    DWORD dwPeakEnergy2;
    DWORD dwRecEnergy;
    UCHAR ucValidFreqCnt;
}TD_DSPSTATE, *PTD_DSPSTATE;

enum TONE_GROUP
{
    FIRST_GRP,
    SECOND_GRP,
    FAX_GRP,
    INIT_GRP,
};

typedef struct tagTD_ITEM_CFG
{
    UCHAR ucMode;
    WORD wFreq1;
    WORD wFreq2;
    WORD wFreq3;
    WORD wDtrTime1;
    WORD wDtrTime2;
    WORD wDtrTime3;
    WORD wHighFilterPoint;
    WORD wLowFilterPoint;
    WORD wFreqErrRange;
    DWORD dwInBeltEnergyRatio;
    WORD wDtrTimeErrRatio;
    UCHAR ucPeriodEndMode;
    WORD wPeriodDtrCnt;
    DWORD dwPeriodClrTime;
    WORD wToneType;
    BOOL bSendToState;
    BOOL bStopAfterDtrOK;
    UCHAR ucWorkCondition;

    DWORD dwInBeltEnergyRatioA; //dwInBeltEnergyRatioA = dwInBeltEnergyRatio*128/100
    WORD wDtrTime1ErrRange;  //wDtrTime1ErrRange = wDtrTime1*wDtrTimeErrRatio/100
    WORD wDtrTime2ErrRange;  //wDtrTime2ErrRange = wDtrTime2*wDtrTimeErrRatio/100
    WORD wDtrTime3ErrRange;  //wDtrTime3ErrRange = wDtrTime3*wDtrTimeErrRatio/100

    WORD wGroupNO;
    BOOL bActiveItem;
}TD_ITEM_CFG, *PTD_ITEM_CFG;

typedef struct tagTD_ITEM
{
    WORD wItemNum;

    TD_ITEM_CFG TDItemCfg;

    BOOL bDone;
    UCHAR ucSitFx;
    DWORD dwTon;
    DWORD dwToff;
    DWORD dwTclr;
    DWORD dwPcnt;
    UCHAR ucStep;
    BOOL bPoped; //Add by pgy for SC-1658 make compatible with old tone detector,2008/09/12
}TD_ITEM, *PTD_ITEM;

typedef list<TD_ITEM> LIST_TD_ITEM;
#define MAXLISTTYPE 3 //include pExteriorActiveTDAtFFTItemList、pExteriorActiveTDAtFSKItemList、pExteriorIdleTDItemList
//+++ END +++ added by sh for New Tone Detector, 2008-05-13.

typedef struct tagTONECHK_OP
{
    //+++START+++ added by sh for New Tone Detector, 2008-05-13.
    UCHAR ucToneDetectorBin;
    UCHAR ucToneDetectorMode;
    WORD wMaxExteriorTDItem;
    LIST_TD_ITEM* pExteriorActiveTDAtFFTItemList;
    LIST_TD_ITEM* pExteriorActiveTDAtFSKItemList;
    LIST_TD_ITEM* pExteriorIdleTDItemList;
    TD_ITEM InteriorTDItem[INTERIORITEM_NULL];
    TD_DSPSTATE TDDspState;
    WORD wCurActiveTDItem;
    WORD wIsNoVocDtrTime;
    BOOL bCurActiveTDItemIsNew;
    //+++ END +++ added by sh for New Tone Detector, 2008-05-13.
    DWORD  dwF1E;
    DWORD  dwF2E;
    DWORD  dwF3E;
    DWORD  dwF4E;

    BOOL  bVocF1Found;
    BOOL  bVocF2Found;
    int   nCurToneType;
    DWORD  dwOverallEnergy;
    DWORD  dwOverallEnergyLast1;//added by schuhwy
    DWORD  dwPeakEnergyLast1;//added by schuhwy
    DWORD  dwPeakFreqLast1; //added by shcuhwy
    DWORD  dwOverallEnergyLast2;//added by pgy
    DWORD  dwPeakEnergyLast2;//added by pgy
    DWORD  dwPeakFreqLast2; //added by pgy
    int   nFilterStep;
    BOOL  bIsTone;
    WORD  wFilterOnCnt;
    WORD  wFilterOffCnt;

    int   nToneAnalyzeStep;
    WORD  wToneOnCnt;
    WORD  wToneOffCnt;
    WORD  wEchoRingCnt;
    WORD  wBusyToneCnt;

    WORD  wExToneLevelPos;
    WORD  wExToneOnCnt;
    BOOL  bIsExBusyTone;
    UCHAR  ucExToneLevelBuf[187]; // 3000ms/16ms = 187.5

    WORD  wNoVocCnt;
    WORD  wVocCnt;
    WORD  wVocF1Cnt;
    WORD  wVocF2Cnt;

    DWORD dwMinVocDtrEnergy;  //mimimum energy to determine if voice found

    WORD wToneFreq1;    //central frequence 1 of tone
    WORD wToneBW1;    //belt width of frequence 1
    WORD wToneFreq2;    //central frequence 2 of tone
    WORD wToneBW2;    //belt width of frequence 2
    DWORD dwIsToneRatio;   //ration of in-belt/gross tone energy to determine if tone found
    WORD w2ndToneFreq1;    //central frequence 1 of tone
    WORD w2ndToneBW1;    //belt width of frequence 1
    WORD w2ndToneFreq2;    //central frequence 2 of tone
    WORD w2ndToneBW2;    //belt width of frequence 2
    DWORD dw2ndIsToneRatio;   //ration of in-belt/gross tone energy to determine if tone found
    WORD wIsDialToneDtrTime;  //time to determine if dial tone found
    WORD w2ndIsDialToneDtrTime;  //time to determine if dial tone found

    WORD wIsBusyToneDtrCnt;  //busy tone count to determine if busy tone found
    WORD wMaxBusyTonePeriod;        //appended by LM for 上海刘锦宏,2001.11.02
    WORD wBusyTonePeriod[4];  //period of busy tone //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMin[4]; //-20% time   //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMax[4]; //+20% time   //appended by LM for 上海刘锦宏,2001.11.02

    WORD w2ndIsBusyToneDtrCnt;  //busy tone count to determine if busy tone found
    WORD wMaxBusyTonePeriod2nd;       //appended by LM for 上海刘锦宏,2001.11.02
    WORD wBusyTonePeriod2nd[4];       //appended by LM for 上海刘锦宏,2001.11.02

    WORD wIsBusyToneDtrTimeMin2nd[4];     //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMax2nd[4];     //appended by LM for 上海刘锦宏,2001.11.02

    WORD wIsEchoToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD wIsEchoToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD wIsEchoToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD wIsEchoToneDtrTimeOff2; //+20% time of ring-echo low level

    //+++START+++ added by cxq for SsmGetRingEchoToneTime, 2007.03.16
    WORD wIsEchoToneDtrTimeOn;
    WORD wIsEchoToneDtrTimeOff;
    //+++ end +++ added by cxq for SsmGetRingEchoToneTime, 2007.03.16

    //+++START+++ added by yxh for user-defined tone, 2004.10.28
    WORD wIsAppointedToneDtrTime;
    WORD w2ndIsAppointedToneDtrTime;

    WORD wIsAppointedToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD wIsAppointedToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD wIsAppointedToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD wIsAppointedToneDtrTimeOff2; //+20% time of ring-echo low level
    WORD w2ndIsAppointedToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD w2ndIsAppointedToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD w2ndIsAppointedToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD w2ndIsAppointedToneDtrTimeOff2; //+20% time of ring-echo low level

    WORD wIsAppointedToneDtrCnt;
    WORD w2ndIsAppointedToneDtrCnt;
    UCHAR ucAppointedToneAnalyzerSwitch;
    UCHAR uc2ndAppointedToneAnalyzerSwitch;
    WORD wAppointedToneCnt;
    WORD wAppointedToneCnt2nd;
    //+++ END +++ added by yxh for user-defined tone, 2004.10.28
    WORD w2ndIsEchoToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD w2ndIsEchoToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD w2ndIsEchoToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD w2ndIsEchoToneDtrTimeOff2; //+20% time of ring-echo low level

    WORD wVocF1Freq;    //central frequence of F1 that is not a tone
    WORD wVocF1BW;    //belt width of frequence F1 that is not a tone
    DWORD dwIsVocF1Ratio;   //in-belt energy ratio to determine if frequence F1 found
    WORD wIsVocF1DtrTime;  //time to determine if voice of F1 found

    WORD wVocF2Freq;    //central frequence of F2 that is not a tone
    WORD wVocF2BW;    //belt width of frequence F2 that is not a tone
    DWORD dwIsVocF2Ratio;   //in-belt energy ratio to determine if frequence F2 found
    WORD wIsVocF2DtrTime;  //time to determine if voice of F2 found

    WORD wIsVocDtrTime;   //time to determine if voice found
    WORD wIsEchoNoVocDtrTime; //time to determine if no-voice found after echo-ring detected

    WORD wCfgPeakBW;
    DWORD dwPeakEnergy;
    DWORD dwPeakFreq;

    BOOL bEnToneDetect2nd;
    int  nCurToneType2nd;

    int  nFilterStep2nd;
    WORD wFilterOffCnt2nd;
    WORD wFilterOnCnt2nd;
    BOOL bIsTone2nd;

    int  nToneAnalyzeStep2nd;
    WORD wToneOnCnt2nd;
    WORD wToneOffCnt2nd;

    WORD wBusyToneCnt2nd;
    WORD wEchoRingCnt2nd;

    // 话音有时可能被误判为忙音。为了防止此类非正常忙音计数累加，需要在忙音
    // 信号消失一定时间内将忙音计数器清零。下列变量即用于此目的。
    int  nBsTnOffTime;   //忙音误检测保护
    int  nBsTnOffTime2nd;  //忙音误检测保护

    WORD wWaitAfterDialCnt;
    WORD wMaxWaitVocAfterEcho;

    WORD wToneValue;
    UCHAR ucToneHighCount;
    UCHAR ucToneLowCount;

    WORD wPreEvent;    //信号音分析时上一次的8MS事件，用于在接收FSK时信号音分析和正常分析的切换 //added by yxh for 深圳海力邦, 2004.11.15
    OVERALL_ENERGY_FLAG OvrlEnrgOP;//added by xxh for 北京强讯, 2002.03.22
	WORD wCurVoiceType;
}TONECHK_OP, *PTONECHK_OP;

//sc-3535
typedef struct tagCCIRCHK_OP
{
	DWORD dwPeakFreqOld;
	DWORD dwPeakFreq;
	DWORD dwPeakEnergy;
	WORD wPeakFreqCnt;
	WORD wPeakFreqBW;
	DWORD dwPeakFreqAverage;
	BOOL bPeakFreqChanged;
	UCHAR ucLastNum;
}CCIRCHK_OP, *PCCIRCHK_OP;
//sc-3535

typedef struct tagRINGCHK_OP
{
    BOOL bEnHwOpCallerId;
    BOOL bCallerIdStyle;  //=TRUE:DTMF;  =FALSE:FSK
    BOOL bEnRingDetect;

    WORD wFilterStep;
    BOOL bFilterLevel;
    WORD wFilterOffCnt;

    WORD wRingAnalyzeStep;
    WORD wAnalyzeOnCnt;
    WORD wAnalyzeOffCnt;
	WORD wCallBackRingCnt;//added by yy for SC-6128, 2011.05.27
    WORD wRingCnt;
    WORD wApiRingCnt;
    WORD wMaxRingCnt;    // appended by cxg for 北京永锋, 03.26,2002

    BOOL bPickupCmd;
    BOOL bPickupNow;    // appended by cxg for 林闽电流冲击测试, 08.08,2002
    BOOL bActualPickup;   // appended by cxg for 上海刘锦宏, 03.05,2002
    DWORD dwFilterLevelLastTime; // 滤波电平持续时间ms //added by xxb,for 事件驱动,2004.05.14
	DWORD dwFilterLevelLastTimeHigh;//高电平保持时间
	DWORD dwFilterLevelLastTimeLow;//低电平保持时间
}RINGCHK_OP, *PRINGCHK_OP;


typedef struct tagBARGEIN_OP
{
    BOOL bFiltedBargeIn;
    BOOL bIsNoSound;
    DWORD dwIsNoSoundDtrTime;
    DWORD dwNoSoundCnt;

    //+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26
    BOOL bRelativeEngyHookDetect;
    WORD wValidEngyCnt;
    WORD wConfigMultiple;
    WORD wConfigValidCnt;
    DWORD dwAverageEngy;
    DWORD dwMinEngy;
    DWORD dwCurrentEngy;
    UCHAR ucDetectionCnt;
    UCHAR ucDetectionState;
    //+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.26

    WORD wIsBargeInDtrmTime;  //add by wangjiang for cPCI 2003.4.23
    UCHAR ucBargeInSens;   //add by wangjiang for cPCI 2003.4.23
    BOOL bDetectBargeIn;//added by xxb,for 事件驱动,2004.05.14
	DWORD dwVoiceEnergyMinValue;	//added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23
}BARGEIN_OP, *PBARGEIN_OP;


typedef struct tagADPFLTR_OP
{
    BOOL bEnOpAdaptiveFilter;
    BOOL bCurAdaptiveFilterState;
	BOOL bIsECard;					//E型卡时为TRUE，否则为FALSE
    BOOL bAdaptiveFilterCfgValue;	//For E Card驱动自动控制回波开关
	BOOL bTalkWithFax;				//是否该通道已经与传真通道Talk！ For E Card。
    BOOL bCurAdaptiveFilterStudyState;

    int  nRatio;

    int  nTargetRatioCnt;
    int  nRatioValuePos[10];
    int  nRatioValue[10];
    int  nTargetRatio;
}ADPFLTR_OP, *PADPFLTR_OP;


typedef struct tagCONF_OP
{
    BOOL  bEnOpConf;
    int   nGrpId;
    int   nMemberId;
}CONF_OP, *PCONF_OP;

typedef struct tagSPKR_OP
{
    BOOL  bEnOpPowerAmp;
    int   nSpeakerCh;
    int   nMonitorCh;

    UCHAR  ucVolume; //add by wangjiang for cPCI 2003.4.23
}SPKR_OP, *PSPKR_OP;

typedef struct tagPOLAR_OP
{
    int   nStep;
    int   nTimeCnt;
    int   nMaxTimeCnt;

    UCHAR  ucPolarState;
    BOOL  bOldPolarState;
    WORD  wPolarRvrsCnt;   //counter of polar reverse

}POLAR_OP, *PPOLAR_OP;

typedef struct tagRECOGNIZE_OP
{
    unsigned char ucStartRecognize;
    int           nDataSended;
    char          szScore[100];
    char          szIndex[100];
    char          szRecognizeResult[200];
    unsigned char ucRecognizeStatus;
    int     nSendLen;
}RECOGNIZE_OP, *PRECOGNIZE_OP; // appended by xxb,2002.4.15

typedef struct tagRCVFSK_OP
{
    PUCHAR pucBuf;   //FSK数据缓冲区 初试化 =NULL

    DWORD dwCnt;   //超时时间
    WORD wMaxLen;  //接收的最大长度
    UCHAR ucEndCode;  //结束码
    WORD wEndCodeCnt; //结束码的个数

    // masked by xxb,for fix pucMarkCodeBuf local bug,2005.02.28
    //PUCHAR pucMarkPtr;  //起始码字指针
    // added by xxb,for fix pucMarkCodeBuf local bug,2005.02.28
    UCHAR ucMarkPtr[10];  //起始码字
    UCHAR ucMarkCnt;  //起始码字个数

    DWORD dwTime0;  //起始系统时间
    UCHAR ucMarkOffset; //起始码字的位置
    UCHAR ucRcvStat;  //接收状态 初试化 =CHKFSK_USER_END
    WORD wReceivedLen; //收到的总长度
    WORD wValidRcvLen;
    DWORD  dwTotalBytes;
    BOOL  bSys100msTimeout;
    FIFOQUEUE RxFskQ;
    UCHAR ucLenFlag;  //Fsk接收长度标识符  0 : 1 byte len  1 : 2 bytes len //added by xxh for rcv 512 fsk, 2006.12.07
}RCVFSK_OP, *PRCVFSK_OP;

enum
{
    SW_PLAY_FILE,
    SW_TX_DTMF,
    SW_TX_TONE,
};

//+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08
#define MAX_ALIAS_LEN 21
#define MAX_PLAYMEMLIST_LEN 256

typedef struct tagSEG_INFO
{
    char szCfgFileName[MAX_PATH];
    LONG lCfgStartPos;
    LONG lCfgLen;
    BOOL bHasAlias;
    char szAlias[MAX_ALIAS_LEN];
    int  nCodec;  //0=A_LAW,1=U_LAW,2=ADPCM
    LPBYTE lpucDot;
    DWORD dwLoadLen;
    UCHAR wInUse;
}SEG_INFO, *PSEG_INFO;

typedef struct tagINDEX
{
    WORD  wMaxSeg;
    char  fnIni[MAX_PATH];
    PSEG_INFO pSegInfo;
}INDEX, *PINDEX;

//This struct is for compatibility with DJ_xxx functions

typedef struct tagPLAY_MEM_INFO
{
    int   nCodec;
    LPBYTE  pBuf;
    DWORD  dwDataLen;
}PLAY_MEM_INFO, *PPLAY_MEM_INFO;

typedef struct tagPLAY_MEM_LIST_INFO
{
    WORD   wPlayMemListLen;
    //Masked by xxb for 列表放音中最大列表数不可调,2003.3.7
    //PLAY_MEM_INFO pPlayMemInfo[MAX_PLAYMEMLIST_LEN];
    PPLAY_MEM_INFO pPlayMemInfo; //Added by xxb for 列表放音中最大列表数不可调,2003.3.7
}PLAY_MEM_LIST_INFO, *PPLAY_MEM_LIST_INFO;

//+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.08

//+++start+++ added by schuhwy
enum
{
    T1_WaitOff,
    T1_CountOff,
    T2_CountOn,
    T3_CountOff,
};
enum
{
    AMD_ACTUAL_PICKUP, //真人摘机
    AMD_TONE,   //信号音
    AMD_COLORRING,  //彩铃或提示音
    AMD_TIMEOUT,  //超时
    AMD_NOSOUND,  //检测到信号音后无声
    AMD_NOSOUND_AFTERDIAL,//拨号后无声
    AMD_BUSYTONE,   //忙音
    AMD_FAX,    //传真音
};

enum
{
    T38_VERSION, 
	T38_MAX_RATE,
	T38_RATE_MANAGEMENT,
	T38_UDP_EC,
	T38_UDP_MAX_BUFFER,
	T38_UDP_MAX_DATAGRAM,
	T38_NULL,
};

enum 
{
	FAX_MODE_VBD = 0,
	FAX_MODE_T38 = 1,
	FAX_MODE_DISABLE = 2,
};

typedef struct tagAMD_OP
{
    BOOL Stream1;
    int Stream2;	//有三种状态： 0：无声 1：有声 2：信号音
    BOOL Stream3;
    DWORD dwInforToneCnt;
    DWORD dwS2OnCnt;
    DWORD dwS2OffCnt;
    DWORD dwS3OnCnt;
    DWORD dwS3OffCnt;
    int  nStatus;
    //BOOL bStateStill;//schuhwy
    BOOL bDetectColorRing;
    BOOL bDetectTone;
    DWORD dwNoSoundAfterDial;
    DWORD dwNoSound;
    DWORD dwTimeOut;
    int  nAMDResult;
}AMD_OP, *PAMD_OP;

//+++ end +++ added by schuhwy

//客户端的相关信息
typedef struct tagClientInfo
{
	int nSlaverID;		//SlaverId
	BOOL bStarted;		//Slaver是否处于开启状态
	IPR_Addr ipAddr;	//Slaver的IP和端口
	int nIPRBId;		//连接的Master端的BId
	int nUsefulResources;	//客户端可用的资源
	int nUsedResources;	//已经被使用的资源数
	int nThreadPairs;	//客户端的线程对
	DWORD dwHeartBeatTime;
	COMPUTER_INFO ComputerInfo;
	WORD wStartPort;
	WORD wEndPort;
	WORD wCurPort;
	int tempRes;     //用于防止因延时造成的资源已用数量计算错误
}*pClientInfo;

//IP录音通道相关信息
typedef struct tagIPR_Info
{
	BOOL bPauseRecCmd;	//调用SsmPauseRecToFile辅助标志
	BOOL bChBinding;		//通道是否绑定了一个Session
	DWORD dwSessionId;		//如果通道绑定了一个Session，用于保存Session的ID号
	WORD wWaitingforReplyMsgId;	//等待Slaver回复中的报文的ID
	WORD wDelaySendMsgId;	//因等待Slaver回复前一报文而需要延迟发送的报文的ID号
	int nRecorderPriVlm;		//primary的录音音量
	int nRecorderSecVlm;		//secondary的录音音量
	BOOL bInBandDTMFChk;	//带内DTMF的检测状态
	BOOL bHangupStopRec;	///录音任务是否因驱动程序状态机检测到对端挂机而终止(这里为Session断开)，通用，= 0否，= 1是，对所有SynIPRecorder的通道均有效
	int nRecorderMixerType;		//混音类型：0 - 只录Primary的声音；1 - 只录Secondary的声音；2 - 两边的声音都录
	pClientInfo pTagetSlaver;	//保存实际对本通道进行录音操作的的Slaver的相关信息
}IPR_INFO, *PIPR_INFO;
//+++ end +++ added by wangfeng for synIPR, 2011.05.31

//definition of channel information struct

typedef struct tagCH_INFO
{
    WORD  wCicIndex;
    int   nBoardModel;  //appended by cxg for SHT-8A/PCI, 09.29,2001
    int   nBId;
    int   nBCh;
    int   nAppCh;
    int   nHwCodecType;   // A_LAW_ONLY, U_LAW_ONLY, A_U_ADPCM
    int   nHwChType;
	int   nHwChOldType;		//added by netwolf for v.34,2010.05.20
    int   nFunctionSwitch; //PLAY_FILE, DTMF&Tone Generator, Mixer function selector.
    //0: selector disable.
    //1: selector idle.


    //LARGE_INTEGER lnSysTime0;  //appended by cxg,2002.10.23

    PLAY_OP   PlayOp;
    REC_OP   RecOp;

    BOOL   bEnHwOpTxDtmf;
    TXDTMF_OP  TxDtmfOp;
    RXDTMF_OP  RxDtmfOp;

	RXMF_OP  RxMFOp;//add by cy for sc-5976 at 2011-3-15
	
    UCHAR   ucAlwaysRxDtmf;

    BOOL   bEnOpInter;
    INTER_OP  InterOp;

	BOOL bEMCState; //added by fr for em analog at 20110920

    BOOL   bEnOpTxTone;
    int    nSendingToneType;
    TXTONE_OP  TxToneOp;

    BOOL   bEnOpTA;
    BOOL   bEnTAHandler;
    TONECHK_OP  ToneChkOp;
    DWORD   dwOutPeakFreq;//added by xxb,for 事件驱动,2004.05.14
    DWORD   dwOutOverallEnergy;//added by xxb,for 事件驱动,2004.05.14

	CCIRCHK_OP CCIRChkOp;	//sc-3535

    BOOL   bEnOpRingDetect;
    RINGCHK_OP  RingChkOp;

    BOOL   bEnOpBI;
    BARGEIN_OP  BargeInOp;
    UCHAR   ucAlwaysDetectBI;

    CALL_OP   CallOp;
    PCALL_OP  pCallOp;//added by xxb, for new no voice res circuit,2005.07.28

    BUS_OP   BusOp;
    ADPFLTR_OP  AdpFltrOp;
    CONF_OP   ConfOp;

    BOOL   bEnOpRecMdl;
    RECMDL_OP  RecMdlOp;
    WORD   wOutCurVabs;//added by xxb,for 事件驱动,2004.05.14

	BOOL   bIsAnalogToRec;

    SPKR_OP   SpkrOp;

    BOOL   bEnOpPolarRvrs;
    POLAR_OP  PlrRvrsOp;

    SS1_OP   Ss1Op;

    SS1SPY_OP  Ss1SpyOp; //added by yxh for SS1Spy,2003.06.17

    FSK_OP   FskOp;
    FAX_OP   FaxOp; // appended by xxb 07.16.2001
    BOOL   bEnOpFax;
    RECOGNIZE_OP RecognizeOp; // appended by xxb,2002.4.15

    int nRcvFskStep; //初试化 =S_RCVFSK_IDLE
    RCVFSK_OP RcvFskOp;
    BOOL  bEnRcvFskOp;
    BOOL  bFskEchoCancOp; //added by xxh for FskEchoCancelDelay, 2005.1.10
    BOOL   bWaitDtmfHandler;
    EVENT_INFO  EventInfo[MAX_EVENT_SIZE]; // added by xxb,for 事件驱动,2004.05.14

    int    nSsmGetChType;
    DWORD   dwSsmGetPlayedTime;
    DWORD           dwSsmGetPlayedTimeEx;   // added by cqb for SHCTI030902
    int    nSsmGetPlayedPercentage;
    DWORD   dwSsmGetPlayOffset;
    int    nSsmCheckPlay;
    int    nSsmGetRecTime;
	int    nSsmChkStereoRecToFile;	//added by yjl for SC-2443, 2009.3.3
    int    nSsmChkRecToFile;
    LONG   lSsmGetRecOffset;
    int    nSsmGetDtmfStr;
    //+++START+++ added by yxh for GetDKeyStr, 2005.09.02
    int    nDTRGetDKeyStr;
    //+++ END +++ added by yxh for GetDKeyStr, 2005.09.02
    //+++start+++ added by lgj for DTRGetLCDStr 不能输出调试信息 bug, 2006.09.06
    int    nDTRGetLCDStr;
    //+++ end +++ added by lgj for DTRGetLCDStr 不能输出调试信息 bug, 2006.09.06
    int    nSsmGetRxDtmfLen;
    int    nSsmChkWaitDtmf;
    int    nSsmGet1stDtmfClr;
    int    nSsmChkTxDtmf;
    int    nSsmChkSendTone; //added by yxh for ChkSendTone, 2005.06.08
    int    nSsmChkTxFlash;

    int    nSsmQueryOpToneAnalyze;
    int    nSsmQueryOpPeakFrqDetect;
    int    lSsmGetOverallEnergy;
    DWORD   dwSsmGetMinVocDtrEnergy;
    int    nSsmGetToneAnalyzeResult;
    int    nSsmGetVocFxFlag_F1;
    int    nSsmGetVocFxFlag_F2;
    int    nSsmGetBusyToneLen;
    int    nSsmGetBusyToneEx;
    int    nSsmGetBusyToneCount;
    int    nSsmGetRingEchoToneTime;
    int    nSsmGetPeakFrqDetectBW;
    int    nSsmGetPeakFrq;
    int    nSsmGet2ndToneAnalyzerState;
    int    nSsmGet2ndToneAnalyzeResult;
    int    nSsmGet2ndBusyToneCount;
    LONG   lSsmGetPeakFrqEnergy;
    int    nSsmGet2ndBusyToneLen;

    int    nSsmQueryOpSendTone;

    LONG   lSsmGetNoSoundTime;
    int    nSsmGetNoSoundDtrmTime;
    int    nSsmGetIsBargeInDtrmTime;
	DWORD	  nSsmGetVoiceEnergyMinValue;
    int    nSsmGetBargeInSens;
    int    nSsmDetectBargeIn;
    int    nSsmDetectNoSound;

    int    nSsmQueryOpRingDetect;
    int    nSsmCheckActualPickup;
    int    nSsmGetRingFlag;
    int    nSsmGetRingCount;
    int    nSsmChkOpCallerId;
    int    nSsmGetCallerId;
	int	   nSsmGetCallerIdA;
    int    nSsmGetCallerIdEx;
    int    nGetCallerId;

    int    nSsmChkAutoDial;
    int    nSsmGetAutoDialFailureReason;
    int    nSsmGetBlockReason;
    DWORD   dwSsmQueryLocalChBlockState;
    int    nSsmGetRemoteChBlockStatus;
    int    nSsmGetChState;
    LONG   lSsmGetChStateKeepTime;
    int    nSsmGetPendingReason;
    int    nSsmGetPhoNumLen;
    int    nSsmGet1stPhoNumLen; //added by xxb,2002.5.17
    int    nSsmGetAutoCallDirection;
    int    nSsmGetPhoNumStr;
    int    nSsmGet1stPhoNumStr; //added by xxb,2002.5.17
    int    nSsmGetAutoSendKBFlag;
    int    nSsmGetTxCallerId;
    int    nSsmGetKA;
    int    nSsmGetKB;
    int    nSsmGetKD;
    int    nSsmQueryOpBlockRemoteCh;

    int    nSsmQueryOpEchoCanceller;
    int    nSsmGetEchoCancellerState;
    int    nSsmGetEchoCancellerStudyState;
    int    nSsmGetEchoCancellerRatio;

    int    nSsmQueryOpPowerAmp;
    int    nSsmQueryOpPolarRvrs;
    int    nSsmGetPolarRvrsCount;

    int    nSsmCheckSendFsk;
    int    nSsmCheckRcvFSK;
    int    nSsmGetRcvFSK;

    int    nSsmQueryOpADC;
    int    nSsmGetLineVoltage;
    DWORD   dw8A8U_GetLevel;
    int    nSsmGetDtrmLineVoltage;
    DWORD   dw8A8U_DetectPickUp;
    DWORD   dw8A8U_DetectEmpty;
    int    nSsmQueryOpMicGain;
    int    nSsmGetMicGain;
    int    nSsmGetIgnoreLineVoltage;

    int    nSsmQueryOpSS1;
    int    nSsmGetSendingCAS;
    int    nSsmGetCAS;
    int    nSsmGetR2;
    DWORD   dwSsmGetSendingR2;

    int    nSsmGetASDT;
    int    nSsmGetASTOD;
    int    nSsmGetFlashCount;
    int    n8A8U_GetFlash;
    int    n8A8U_DetectInter;
    int    nSsmGetHookState;

    int    nSsmFaxGetChStateMsg;
    int    nSsmFaxGetPages;
    int    nSsmFaxCheckEnd;
    int    nSsmFaxGetID;
    //int    nSsmFaxGetRcvBytes;//masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
    //int    nSsmFaxGetDcnTag; //added by xxh for SC-847, 2008.5.6//masked by gaoliang for SC-3043函数SsmFaxGetRcvBytes在日志里面没有记录/2009/06/17
    int    nSsmFaxGetSendBytes;
    int    nSsmFaxGetAllBytes; //added by xxh for ssmfaxGetAllBytes, 2005.5.20
    int    nSsmCheckResetCh;
    int    nSsmGetLSR;
    int    nSsmGetMSR;
    int    nSsmGetRTS;
    int    nSsmGetCTS;
    int    nSsmGetOH;
    int    nSsmDetectCarry;
    int    nSsmReadRxBuf;
    int    nSsmGetRxBufLen;
    int    nSsmGetTxBufRemain;
    int    nSsmGetTxBufLen;

    LONG   l8A8U_DTMFDialEnd;
    LONG   l8A8U_GetDTMFStr;
    DWORD   dw8A8U_GetRecordTime;
    DWORD   dw8A8U_CheckPlayingEnd;
    DWORD   dw8A8U_GetPlayPercent;
    DWORD   dw8A8U_GetPlayTime;
    DWORD   dw8A8U_GetDTMF;
    DWORD   dw8A8U_GetNum;
    DWORD   dw8A8U_GetRing;
    DWORD   dw8A8U_DetectRing;
    DWORD   dw8A8U_DetectSound;
    DWORD   dw8A8U_GetPickUp;
    DWORD   dw8A8U_GetFax11;
    DWORD   dw8A8U_GetFax21;
    DWORD   dw8A8U_ToneCheck;
    DWORD   dw8A8U_GetBusyLen;
    DWORD   dw8A8U_GetFZCount;

    WORD   wSsmGetToneValue;
    WORD   wSsmGetOvrlEnrgLevel; //added by xxh for 北京强讯, 2002.03.22
    PDWORD   pdwHwIntCnt;

    int            nSpyCic;//added by ouyang for spy,2003.7.28
    int            nSpyPcm;//added by ouyang for spy,2003.7.28
    //+++START+++ added by yxh for 深圳海力邦, 2004.11.15
    BOOL   bToneAnalyzeAtRcvFsk;
    DWORD   dwTAARFDetermineEnergy;
    DWORD   dwCurRecEnergy;
    //+++ END +++ added by yxh for 深圳海力邦, 2004.11.15
    DWORD   dwCurPlayEnergy; //added by xxh for provise interface of RecPlay En, 2005.7.12

    //+++START+++ added by yxh for 2B+D, 2004.12.21
    DTRC_OP   DTRCOp;
    WORD   wPBXType;
    //+++ END +++ added by yxh for 2B+D, 2004.12.21
    BOOL            bSpyEnableRxDtmfOp;  //added by LCL for spy模式下需要打开AlwaysEnableRxDtmf才能收DTMF, 2005.06.30
    UCHAR   ucPhoneType; //added by yxh for Siemens AC, 2005.07.15
	UCHAR	ucChannelSet;	//added by wangfeng for SC-3566, 2009.09.18	

    //+++START+++ added by LCL for RingCounter, 2005.09.19
    BOOL   bIsRing;
    int    nRingCounter;
    int    nSsmCheckSendRing;
    //+++ END +++ added by LCL for RingCounter, 2005.09.19
	DWORD dwJustWaitCount;	//added by xudong for DS-3685
    //+++START+++ added by LCL for support cas, 2006.01.05
    UCHAR   ucEMCas;
    DWORD           dwEmPickTime;
    BOOL   bWriteAutoDialBufFlag;
    //+++ END +++ added by LCL for support cas, 2006.01.05

    UCHAR   ucEnableIdleChTA;  //added by xxh for 上海复原 录音功能, 2005.10.17
    //+++start+++ added by xxb for 060215-new-北京讯鸟-支持通道的计时器功能,2006.2.15
    DWORD   dwT[MAX_CH_TIMER];   //定时器0-9
    UCHAR   ucEnT[MAX_CH_TIMER];  //定时器0-9是否开启
    //+++end+++ added by xxb for 060215-new-北京讯鸟-支持通道的计时器功能,2006.2.15
    UCHAR   ucFilterInvalidCID;   //added by xxh for Erroneous Fsk CID, 2006.6.29
    //+++START+++ added by yxh for DST, 2006.6.15
    BOOL bHwEnOpDTRC;
    UCHAR ucDSTRouterFlag;
    WORD wDSTChNum;
    DSTANALYSE_INFO DSTAnalyseInfo;
    //+++ END +++ added by yxh for DST, 2006.6.15
    WORD wCnt;  //added by zyq for DST_Ericsson_ELU25,2006.9.18
    int Total8ms; //added by yjl for DST, 2007.01.22

    //add by JK for 1#信令接续中支持发送cas信号, begin
    int  nSS1SendCASFlag;
    //add by JK for 1#信令接续中支持发送cas信号, end

    //+++start+++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.11
    INDEX   Idx;
    BOOL   bIdxChable;
    WORD   wIdxChable[512];
    //+++ end +++ added by cxq for 通道支持内存索引放音的语音加载, 2006.09.11
    BOOL   bIgnoreDlTn;    //added by lgj for add SsmTxFlashEx, 2007.06.25  默认为FLASE表示不忽略拨号音

    //++Start++  added by wza for voip-group-h323 2006.06.26
    PSTR   pH323Token;  //H323 Call Token
	SipSendSignalDTMF SipDTMF;      //用于Sip发送信令方式的DTMF
    //++ End ++  added by wza for voip-group-h323 2006.06.26
    //+++START+++ added by helei, merged by jyp for voip-group,2006.12.25
    IP_CH_INFO  ipChInfo;
    //+++ END +++ added by helei, merged by jyp for voip-group,2006.12.25
    AMD_OP   AMDOp;//added by schuhwy

    BOOL   bEnAMDHandler; //added by schuhwy,for close or open amd!
    BOOL   bExecuteAMD; //added by pgy,for continue execute amd!. the talking status is always
    int    nSsmCheckAMD;  //Add by pgy for SC-190 真人摘机检测,增加轮询接口,2008/06/12
    //DST_EVENT DEventUpdates_DSTEvent; //added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
	UCHAR	ucSNR_Up;		//added by wangfeng for DST-24B Release, 2009.06.09
	UCHAR	ucSNR_Down;		//added by wangfeng for DST-24B Release, 2009.06.09
	UCHAR	ucDSTVoltageState;	//sc-4236
	
    WORD   wCbChStatus; //Add by pgy for SC-1585 Channel bank link disconnect,2008/08/29
    WORD   wSsmGetCbChStatus;  //Add by pgy for SC-1585 Channel bank link disconnect,2008/08/29
	DSTEVENTREPEAT_FILTER_INFO DSTEventRepeatFilter;//重复事件过滤
	MEDIA_CH_INFO	mediaChInfo;
	/* +++ start +++ add by jince problem:OS-2111 */
    int HangupReason;
	/* +++ end +++ 2012.10.23 */
	int nShaihaoResult;

	BOOL bRecListen;
	WORD	wPcm32LineSuatus;	//bit0-7 :sync bit8-15: signal
		
	short	DAEDR_Status_Flag;
	short	DAEDR_Byte_Buf;
	short	DAEDR_Frame_Flag;
	short	DAEDR_Bt1_Counter;
	short	DAEDR_Bt_Act_Count;
	short	DAEDR_8Bt_Counter;
	short	DAEDR_8Bt_Mean;
	unsigned short DAEDR_FCS_Buf;
	unsigned short DAEDR_Byte_CRC_Buf;
	unsigned short DMA_DAEDR_Buf;
	short ffirst_data;
	long MsgLen;
	UCHAR MsgBuf[300];

	int outdata;
	FILE *pPcapFile;

	//+++start+++	added by xxh for 测试专用 --》务必保持在最下面
	HANDLE			hFax;
	int				nFaxPoint;
	//+++end+++		added by xxh for 测试专用

	IPR_INFO IPR_Info;
	STATEEX	StateEx;	//Add for VPI. get channel state in one api.
	
	unsigned char *pucFskData;
	int nFskLen;
	int nRegId;
	char szRegSrvAddr[512];
	char *pSipName;
	char *pSipValue;
	int octid;	//针对SIP通道来说，指示其使用对应哪一片oct的转发规则。改值在确立数字通道的位置之后同时确立（拷贝自数字通道）。数字通道初始化时确立。
	int nBindCh;
	BOOL	bDetectFaxTone;			//检测到传真信号音
	_SipMsg4Ch SipMsg4Ch;			//传真T38相关信息
	DWORD	dwRtpBindCh;			//Rtp会话通道绑定通道,高16位为BId,低16位为BCh,IP主叫才需要设置

	unsigned char    uFaxDirection;       //0:传真接收方(2100) 1：传真发送方(1100)

	int octidused; //默认：0 未在使用 1：在第一片用 2：在第二片用
	char szDstTrunkIp[128];	//记录目的中继IP地址
	char szSrcTrunkIp[128];	//记录目的中继IP地址	
	char remote_addr_from_iplayer[128]; //IP层获取的远端地址和端口，其实就是来源地址,added by zhahaobing for SMG2180-1 bug102
	int nIvtCnt; //第几个Ivt(reIvt)
	int	sip_trunk_group_to_phone_change;
	int nSendDTMFType;
	int nFaxMode;
	int nSend100Rel; //发送的180/183是否带了100rel
	int nSIPtrunkIndex;    //sip中继号 add by fangbo for OS-12803, 2018-11-19 

	BOOL bSendRel;                 //发送100rel
	BOOL bEnableSipSessionExpires; //会话定时器：
	int  nSipSessionExpiresMin;    //定时器最小时间(秒)
	int  nSipSessionExpires;	   //定时器超时时间(秒)
	int  nRequestMsgSessionExpires; //收到请求消息里的刷新时间
	BOOL bInviteAddToContent;      //INVITE消息To字段添加内容
	char szSipInviteToContent[128];
	
	BOOL bOctTermsConnected;
	BOOL bEnableRtpEncrypt;

	int nCorState;				//COR状态，0:未收到COR；1:收到COR
	DWORD dwRcvCorStartTime;	//记录收到COR的时间
	DWORD dwNotRcvCorStartTime;	//记录未收到COR的时间
	DWORD dwVoiceStartTime;		//记录有声音时的时间
	DWORD dwSlienceStartTime;	//记录静音时的时间
}CH_INFO, *PCH_INFO;

#define  NONE 0
#define  NOMALNUM 5
#define  FLAGNUM 6
#define  ABNOMALNUM 7
#define  CRCVALUE	0X1D0F
#define	 MAXSULEN	278

//definition of board information struct

typedef struct tagBOARD_INFO
{
    int   nType;
    int   nMaxBoardCh;
    BOOL  bOpAccreditId;
    DWORD  dwAccreditId;
    DWORD  dwSlotNumber;
    DWORD  dwHwIntCnt;
    BOOL  bMaster;

    //UCHAR  ucLocalPcmNo[4]; //本卡PCM编号在全局PCM表中的ID号 //masked by yxh for 16E1 Init, 2004.06.02
    UCHAR  ucLocalPcmNo[16]; //added by yxh for 16E1 Init, 2004.06.02

    int   nState;
    PCH_INFO pCh;

    int   nMaxGenerateRingUserCh; // appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
    BOOL  bGenerateRingEx;  // appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26

	//start add by cy for recagc switch 2011.4.15
	int  nAutoRecAgcSwitch;
	//end add by cy for recagc switch 2011.4.15
	
    LOCATION Location;   //add by wangjiang for cPCI 2003.4.23
    HANDLE  hInitBoardThread; //add by wangjiang for cPCI 2003.4.23
    UCHAR  ucHotSwapStep;  //add by wangjiang for cPCI 2003.4.23

    BOOL  bInvalidBoardInt; //appended by xxb, for 多块数字会出现非法操作, 2003.7.17

    BOOL        bRunAsSpy;          //added by ouyang for spy,2003.6.18

    //+++START+++ added by yxh for 深圳海力邦, 2004.11.15
    BOOL  bToneAnalyzeAtRcvFsk;
    DWORD  dwTAARFDetermineEnergy;
    //+++ END +++ added by yxh for 深圳海力邦, 2004.11.15
    BOOL  bOpenClock; //added by yxh for SetPcmClockMode, 2005.06.28

    //+++START+++ added by cxq for 广州同方振铃计数阀值, 2005.10.08
    int  nChToRingingOnRingCnt[20];
    //+++ END +++ added by cxq for 广州同方振铃计数阀值, 2005.10.08
	UCHAR  ucCCIREnableDetector;//SC-3535
    BOOL  bUseT1;    //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    int   BChInPcm;  //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
    UCHAR  ucToneDetectorBin;
    DWORD  SilentEnergy;   //17000, -40db //Add by pgy for SC-190 真人摘机检测,每块板块有自己的静音检测门限,2008/06/06
    DWORD  PeakAllScaleX100;  //200, 进入内部会变成2，表示峰值能量的2倍要大于全频能量，数字与模拟卡的比例不同，因为bin不准确的原因！//Add by pgy for SC-190 真人摘机检测,2008/06/11
//	SynSipStackManager  SipCfgFor240B; //added by wza for SHN-240B-CT/PCI+VoIP卡,2007.11.12
	BOOL	bDSTRecRawData;	//added by wangfeng for DST-24B Release, 2009.06.09
	BOOL   bDSTChState; //added by xudong for sc-6076,设置状态机开关，2011.06.07
	DWORD	dwOldIntCount;	//板卡上一次中断数
	DWORD	dwIntSameTimes; //板卡本次中断与上一次中断数相同的次数
	BOOL	bSpySyncAndCCS;

	//+++start+++	added by wangfeng for synIPR, 2011.06.21
	UCHAR ucLogLevel;		//日志等级
	UCHAR ucLogType;		//日志记录方式，e.g.传给Master还是录在本地
	WORD wRcvSpan;			//每个接收线程处理的时间间隔
	WORD wMainWorkSpan;		//每个主线程处理的时间间隔
	DWORD dwMaxJitterDelay;	//最大的JitterBuffer延迟时间
	DWORD dwMinJitterDelay;	//最小的JitterBuffer延迟时间
	DWORD dwCInBSize;		//CodecInBuffer缓冲区的大小
	//+++ end +++	added by wangfeng for synIPR, 2011.06.21
	
	int		totoal_borad_ss7link;
	int		gobal_ss7link_index[MAX_SS7LINK];


	//+++START+++   added by ykf for OS-11034 回铃音需要配置高低电平，频率, 2017.10.26
	DWORD dwRingBackHighLevelKeepTime; //ip和TDM侧提供回铃音高电平保持时间
	DWORD dwRingBackLowLevelKeepTime;  //ip和TDM侧提供回铃音低电平保持时间
	//+++START+++   added by ykf for OS-11034, 2017.10.26
}BOARD_INFO, *PBOARD_INFO;

typedef void (*PFNONSYSCMD)(PBOARD_INFO pB, PFIFOMSGITEM pItem);
//+++start+++ added by schuhwy

typedef struct tagAMD_CFG
{
    BOOL  bEnableAMD;   //0, Add by pgy for SC-190 真人摘机检测,2008/06/16
    DWORD S2_TOn; //80ms
    DWORD S2_TOff; //80ms
    DWORD S3_TimeA; //600ms
    DWORD S3_TimeB; //120ms
    DWORD S3_TimeC; //1200ms
    //+++START+++ Add by pgy for SC-190 真人摘机检测,2008/06/02[origin code by schuhwy]
    DWORD S3_TimeD; //600ms,now same as A!
    DWORD NoSoundAfterDialTime; //15000ms
    DWORD NoSoundTime;   //6000ms
    DWORD TimeOut;    //70000ms
    DWORD ToneCount;   //10
    //+++END+++ Add by pgy for SC-190 真人摘机检测,2008/06/02[origin code by schuhwy]
}AMD_CFG, *PAMD_CFG;

//+++ end +++ added by schuhwy
//+++start+++ added by xudong for sip truck,2013.03.13
typedef struct _tagRegisterSipInfo
{
	int		nRegisterID;
	int		nRetryRegCount;
	BOOL	isUpdateRegister;
	BOOL	bUnRegistering;
	char	szRegServerAddress[MAX_SIPIP_ADDR_LENGTH];	//Sip URL for Registar Server.
	char	szRegUserName[MAX_SIPIP_ADDR_LENGTH];		//Sip Register User.
	char	szOutBoundAddr[MAX_SIPIP_ADDR_LENGTH];		//外邦地址
	char	szAuthName[MAX_SIPIP_ADDR_LENGTH];			//认证用户名
	char	szRegPasswd[MAX_SIPIP_ADDR_LENGTH];			//Sip Register Password.
	char	szRegReal[MAX_SIPIP_ADDR_LENGTH];			 //Sip Register Real.
	char	szLocalIdentity[MAX_SIPIP_ADDR_LENGTH];		//本地SIP From URL
	int		nRegExpires;								//Sip Register Expires Value.
	char	szContact[MAX_SIPIP_ADDR_LENGTH];		//本地SIP Contact
	char*	pLocalSipUsedEthIp;					//本地网口地址
	ULONG	ulLocalSipUsedEthPort;					//本地SIP端口
	int		nSipTransportProtocol;					//注册时使用的传输协议
}RegisterSipInfo,*PRegisterSipInfo;
//extern vector<PRegisterSipInfo> g_vRegisterSipInfo;
extern map<int,PRegisterSipInfo> g_mpRegisterSipInfo;
//+++ end +++ added by xudong for sip truck,2013.03.13

typedef struct
{
	char		szRemoteHost[MAX_SIPIP_ADDR_LENGTH];			//远端sip中继地址或者域名
	char		szOutBoundIP[MAX_SIPIP_ADDR_LENGTH];            //外绑地址
	int         bRtpEnableEncrypt;                              //该中继是否要rtp加密
}RtpTrunkEncrypt;

//+++start+++ added by xudong for send option,2015.03.03
typedef struct _tagSendOptionInfo
{
	int		nRemoteStatus;
	int		nFlag;
	char	szRemoteAddr[MAX_SIPIP_ADDR_LENGTH];
}SendOptionInfo,*PSendOptionInfo;
extern vector<PSendOptionInfo> g_vSendOptionInfo;
//+++ end +++ added by xudong for send option,2015.03.03


//definition of system configuration struct

typedef struct tagSYS_CONFIG
{
    int  nTotalBoards;
    int  nSysIntNo;
    int  nSysIntTime;
    int  nWhoApplySysInt;
    int  nWhoSupplySysClock;

    int  nMaxAppCh;

	int  nMp3EncodingBitRate;//add by cy for SC-5749 2010.12.23

    int  nBoardState[MAX_BOARD]; //add by wangjiang for CPCI 2002.10.11
    DWORD dwSerialNo[MAX_BOARD];  //add by wangjiang for CPCI 2002.10.11

    char pszModel[MAX_BOARD][50];
    int  nBoardModel[MAX_BOARD];     //appended by cxg for SHT-8A/PCI, 09.29,2001
    char szDllFileName[MAX_BOARD][MAX_PATH];
    LPSTR pDllFileName[MAX_BOARD];

    int  nRecPlayTimer;

    DWORD dwPlayBufSize;  //放音缓冲区大小
    DWORD dwRecBufSize;  //录音缓冲区大小
    WORD wRxDtmfBufSize;  //接收DTMF字符缓冲区大小

    WORD wTxDtmfBufSize;  //发送DTMF字符缓冲区大小
    char cDfltTxFlashChar;
    WORD wDfltTxFlashTime;
    WORD wDfltTxDelayTime;

    LIST_TD_ITEM* pTDItemListDot;//added by sh for New Tone Detector, 2008-05-13.

    PCH_INFO pChInfoDot;
    LPBYTE  puPlayBufDot;
    LPBYTE  puPlayListenBufDot;
    LPBYTE  puRecBufDot;
    PCHAR  pcRxDtmfBufDot;

	PCHAR  pcRxMFBufDot;//add by cy for sc-5976 at 2011-3-15
	
    PCHAR  pcRxDtmfBufDotA;//Added by xxb,2002.12.11.
    PCHAR  pcTxDtmfBufDot;
    PCHAR  pcAutoDialBufDot; //first address of autodial operation buffer

    DWORD  dwTruncateTail;  //time(ms) identifying how many bytes should be truncated or not when recording is canceled
    BOOL  bCallerIdToRxDtmfBuf;

    //added by yjl for SC-702 D信道事件刷新开关, 2008.06.04
    BOOL bDEventUpdates; //FALSE:不重复 TRUE:重复抛出D信道事件

    //following parameters are for ToneAnalyzeHandler() routine

    DWORD dwMinVocDtrEnergy;  //mimimum energy to determine if voice found
    BOOL bEnToneDetect2nd;    //flag of 2nd tone analization, can be set in config file, default is 0.

    WORD wToneFreq1;    //central frequence 1 of tone
    WORD wToneBW1;    //belt width of frequence 1
    WORD wToneFreq2;    //central frequence 2 of tone
    WORD wToneBW2;    //belt width of frequence 2
    DWORD dwIsToneRatio;   //ration of in-belt/gross tone energy to determine if tone found
    WORD w2ndToneFreq1;    //central frequence 1 of tone
    WORD w2ndToneBW1;    //belt width of frequence 1
    WORD w2ndToneFreq2;    //central frequence 2 of tone
    WORD w2ndToneBW2;    //belt width of frequence 2
    DWORD dw2ndIsToneRatio;   //ration of in-belt/gross tone energy to determine if tone found
    WORD wIsDialToneDtrTime;  //time to determine if dial tone found
    WORD w2ndIsDialToneDtrTime;  //time to determine if dial tone found

    WORD wIsBusyToneDtrCnt;  //busy tone count to determine if busy tone found
// WORD wBusyTonePeriod;  //period of busy tone //masked   by LM for 上海刘锦宏,2001.11.02
// WORD wIsBusyToneDtrTimeMin; //-20% time    //masked   by LM for 上海刘锦宏,2001.11.02
// WORD wIsBusyToneDtrTimeMax; //+20% time    //masked   by LM for 上海刘锦宏,2001.11.02
    WORD wMaxBusyTonePeriod;        //appended by LM for 上海刘锦宏,2001.11.02
    WORD wBusyTonePeriod[4];  //period of busy tone //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMin[4]; //-20% time   //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMax[4]; //+20% time   //appended by LM for 上海刘锦宏,2001.11.02
    int  nMaxBsTnOffTime;  //appended by CXG for 忙音误检测保护,2002.04.22

    WORD w2ndIsBusyToneDtrCnt;
// WORD wBusyTonePeriod2nd;        //masked   by LM for 上海刘锦宏,2001.11.02
// WORD wIsBusyToneDtrTimeMin2nd;      //masked   by LM for 上海刘锦宏,2001.11.02
// WORD wIsBusyToneDtrTimeMax2nd;      //masked   by LM for 上海刘锦宏,2001.11.02
    WORD wMaxBusyTonePeriod2nd;       //appended by LM for 上海刘锦宏,2001.11.02
    WORD wBusyTonePeriod2nd[4];       //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMin2nd[4];     //appended by LM for 上海刘锦宏,2001.11.02
    WORD wIsBusyToneDtrTimeMax2nd[4];     //appended by LM for 上海刘锦宏,2001.11.02

    //+++start+++ added by sh for New Tone Detector, 2008-05-13.
    WORD w2ndIsEchoToneDtrTimeOn;
    WORD w2ndIsEchoToneDtrTimeOff;
    WORD wIsAppointedToneDtrTimeOn;
    WORD wIsAppointedToneDtrTimeOff;
    WORD w2ndIsAppointedToneDtrTimeOn;
    WORD w2ndIsAppointedToneDtrTimeOff;
    //+++ end +++ added by sh for New Tone Detector, 2008-05-13.

    WORD wIsEchoToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD wIsEchoToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD wIsEchoToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD wIsEchoToneDtrTimeOff2; //+20% time of ring-echo low level
    WORD w2ndIsEchoToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD w2ndIsEchoToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD w2ndIsEchoToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD w2ndIsEchoToneDtrTimeOff2; //+20% time of ring-echo low level

    //+++START+++ added by cxq for 广州纬视回铃音检测, 2005.10.12
    WORD wEchoOnTolerance;  //+-% time of ring-echo high level
    WORD wEchoOffTolerance;  //+-% time of ring-echo low level
    WORD wIsEchoQuickDetect;
    //+++ end +++ added by cxq for 广州纬视回铃音检测, 2005.10.12
    //+++START+++ added by cxq for SsmGetRingEchoToneTime, 2007.03.16
    WORD wIsEchoToneDtrTimeOn;
    WORD wIsEchoToneDtrTimeOff;
    //+++ end +++ added by cxq for SsmGetRingEchoToneTime, 2007.03.16

    WORD wVocF1Freq;    //central frequence of F1 that is not a tone
    WORD wVocF1BW;    //belt width of frequence F1 that is not a tone
    DWORD dwIsVocF1Ratio;   //in-belt energy ratio to determine if frequence F1 found
    WORD wIsVocF1DtrTime;  //time to determine if voice of F1 found

    WORD wVocF2Freq;    //central frequence of F2 that is not a tone
    WORD wVocF2BW;    //belt width of frequence F2 that is not a tone
    DWORD dwIsVocF2Ratio;   //in-belt energy ratio to determine if frequence F2 found
    WORD wIsVocF2DtrTime;  //time to determine if voice of F2 found

    WORD wIsVocDtrTime;   //time to determine if voice found
    WORD wIsEchoNoVocDtrTime; //time to determine if no-voice found after echo-ring detected

    DWORD dwIsNoSoundDtrTime;  //time to determine if no-sound found
    DWORD dwIsNoSoundDtrEnergy; //minimum energy to determining a sound been found

    WORD wMaxWaitDialToneTime;
    DWORD wMaxWaitAutoDialAnswerTime; //modified by tlg for OS-1163

    WORD wIsRingEndDtrTime;
    WORD wRingDetectFilterOnPara;  // appended by cxg, 02.01,2002 (requested by LM for 北京永丰)
    WORD wRingDetectFilterOffPara; // appended by cxg, 02.01,2002 (requested by LM for 北京永丰)
	WORD wCallBackRingDetectFilterHighPara;  // appended by yy, SC-6128
    WORD wCallBackRingDetectFilterLowPara; // appended by yy, SC-6128

	//sc-3535
	WORD wCCIRFreq0;
	WORD wCCIRFreq1;
	WORD wCCIRFreq2;
	WORD wCCIRFreq3;
	WORD wCCIRFreq4;
	WORD wCCIRFreq5;
	WORD wCCIRFreq6;
	WORD wCCIRFreq7;
	WORD wCCIRFreq8;
	WORD wCCIRFreq9;
	WORD wCCIRFreqA;
	WORD wCCIRFreqB;
	WORD wCCIRFreqC;
	WORD wCCIRFreqD;
	WORD wCCIRFreqE;
	WORD wCCIRFreqF;
	//sc-3535
	
    //for compatible with 8A8U version
    BOOL b8A8UUseSTBUS;
    DWORD dw8A8UUserBoardPort[8];

    BOOL bAutoClearCallerIdBufOnHangup;

    // for fax module
    int  nFaxTxMode;  //appended by xxb,07.06,2001
    int  nFaxMaxSpeed; //appended by xxb,07.06,2001
    int  nFaxRcvDisTime; //表示重收DIS的次数（发送方有效，每次9S） added by xxh for more dis receive, 2006.9.6
	int  nFaxRcvDCSTime; //表示重发DIS的此事（接收方有效，每次6S)
    int  nEcmFlag;  //added by xxh for support ECM, 2006.11.23
	int	 nFaxType;	//added by netwolf for 传真类型，0:V.17 1:v.34,只对支持V.34的板卡有用，2010.10.11
	int	 nFaxCodeMode;	//added by xxh for support 2 dimensional code, 2007.7.24
	int  nV34OutputG3;  // 0 ： V34下默认，收什么就保存什么， 
	                    //1:V34下采用ECM+MH模式，不知道通用性怎样 
	                    //2：V34下采用ECM+MMR，保存成MH格式 
    int  nFlowRsdForRTN;  //added by xxh for RTN
    int  nFlowKpPageForRTN; //added by xxh for RTN
    int  nFlowResetForRTN; //added by xxh for RTN
    int  nFlowPercentForRTN; //added by xxh for RTN
	int	 nFaxChStateFlag;	//代码优化

    BOOL bEnableBusInfoMonitor; //appended by cxg,09.26,2001
    WORD wWaitAfterDialCnt;  //appended by wangjiang 1.25
    WORD wMaxWaitVocAfterEcho; //appended by wangjiang 2002.2.5

    //++++START++++ appended by cxg,02.20,2002 for API-DEBUG
    BOOL bApiDbg;
    //默认每天输出一个日志，可以设置按小时来设置
    int  nEventStart, nEventEnd; //added by xxh for Write Api to Log, 2006.9.21
    int  nChStart, nChEnd;  //added by xxh for Write Api to Log, 2006.9.21
    WORD wDay;     //added by xxh for Write Api to Log, 2006.9.21
    HANDLE hApiLog;    //added by xxh for Write Api to Log, 2006.9.21
    BOOL bMask_SsmGetNoSoundTime;
    BOOL bMask_SsmGetChStateKeepTime;
    BOOL bMask_SsmGetPlayedTime;
    BOOL bMask_SsmGetPlayedPercentage;
    BOOL bMask_SsmGetPlayOffset;
    BOOL bMask_SsmGetRecTime;
    BOOL bMask_SsmGetRecOffset;
    //++++END++++ appended by cxg,02.20,2002 for API-DEBUG

    WORD wAlwaysToRingingOnRingCntX; // appended by cxg for 北京永锋, 03.26,2002

    BOOL bUseAsIP;   //newly appended by xxb, 2002.4.3
    BOOL bLoadRecognize;  //newly appended by xxb, 2002.4.15
    int  nRecognizeCodec; //newly appended by xxb, 2002.4.15
    int  nGsmCodecEnable;
    BOOL bCheck2ndToneOnAutoDial; //newly appended by xxb, 2002.6.3

    BOOL bRecAsWavFormat; //added by xxh for config wav head, 2007.2.14
    // Decompress buffer for MPEG Layer-3.
    LPBYTE  puDeCompressBufDot; // Appended by xxb,2002.9.27
    LPBYTE  puCompressBufDot; // Appended by xxb,2002.9.27
    int   nBusPlayListen;//Appended by xxb,2002.10.25
    LPBYTE  puCompressDestBufDot;// Appended by xxb,2002.10.25
    BOOL  bLoadAsSIU; // Appended by xxb,2002.12.24
    WORD  wDtmfCallerIDLength; //Appended by wj, 2003.2.14

    //+++BEGIN+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27
    BOOL  bRelativeEngyHookDetect; //是否启用模拟电话线被叫摘机检测新算法(使用相对能量)
    WORD  wHookEngyCfgMulti;   //摘机后能量与回铃低电平能量的预定倍数
    WORD  wHookValidEngyCnt;   //有效能量持续计数(以16ms为单位)
    //+++END+++ Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27

    //+++BEGIN+++ Added by xxb for 列表放音中最大列表数不可调,2003.3.7
    WORD  wMaxPlayFileList;
    WORD  wMaxPlayIndexList;
    WORD  wMaxPlayMemList;
    //+++END+++ Added by xxb for 列表放音中最大列表数不可调,2003.3.7

    //+++start+++ added by xxh for 北京强讯, 2002.03.22
    WORD  wOvrlEnrgMinTime;
    WORD  wOvrlEnrgMaxTime;
    //+++end+++ added by xxh for 北京强讯, 2002.03.22

    int   nOldWhoSupplySysClock; //add by wangjiang for cPCI 2003.4.23

// BOOL  bAutoCorrectSysTime; //added by yxh for 修正WINDOWS时钟误差, 2003.10.27

    WORD  wFastPlayTime; //added by xxh for 小问题改进, 2003.12.27 //放音快进快退时间

    //+++start+++ added by xxh for 信号音滤波可配置, 2004.3.4
    WORD  wToneHighFilterPoint;
    WORD  wToneLowFilterPoint;
    //+++end+++  added by xxh for 信号音滤波可配置, 2004.3.4
	
    BOOL  bCloseCallerIdOnReceived; //added by xxb for 福建FSK主叫, 2004.02.02
    int   nMaxEventPerChannel;//added by xxb,for 事件驱动,2004.05.14
    int   nMaxUserEventSize;
    int   nDefaultEvtOut; //added by xxb,for 缺省输出常用事件/输出所有事件/不输出事件可配置,2005.05.27

    DWORD  dwDtmfCallerIDInterTimeOut; //added by xxb, for DTMF主叫字符接收间隔超时, 2004.10.20

    //+++START+++ added by yxh for user-defined tone, 2004.10.28
    WORD wIsAppointedToneDtrTime;
    WORD w2ndIsAppointedToneDtrTime;

    WORD wIsAppointedToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD wIsAppointedToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD wIsAppointedToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD wIsAppointedToneDtrTimeOff2; //+20% time of ring-echo low level
    WORD w2ndIsAppointedToneDtrTimeOn1; //-20% time of ring-echo high level
    WORD w2ndIsAppointedToneDtrTimeOn2; //+20% time of ring-echo high level
    WORD w2ndIsAppointedToneDtrTimeOff1; //-20% time of ring-echo low level
    WORD w2ndIsAppointedToneDtrTimeOff2; //+20% time of ring-echo low level

    WORD wIsAppointedToneDtrCnt;
    WORD w2ndIsAppointedToneDtrCnt;
    UCHAR ucAppointedToneAnalyzerSwitch;
    UCHAR uc2ndAppointedToneAnalyzerSwitch;
    //+++ END +++ added by yxh for user-defined tone, 2004.10.28

    WORD wOutputDTRRawData; //added by yxh for SimulantScene, 2005.09.27
    //+++start+++ added by xxh for support 240a, 2006.2.14
    PWORD pwVChQueue;
    WORD wVChQueueLen;
    WORD wVChQueueIn, wVChQueueOut;
    //+++end+++  added by xxh for support 240a, 2006.2.14

    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, begin
    int   nMaxWaitHangup;
    //add by JK for 应用程序可以设置最长挂机时间, 这里是时间的计数, 2006.12.15, end

    PSEG_INFO pSegInfoDot;//added by cxq for 通道支持内存索引放音的语音加载, 2006.09.11
	UCHAR ucCCIREnableDetector;//SC-3535
    //+++START+++ added by sh for New Tone Detector, 2008-05-13.
    UCHAR ucToneDetectorBin;
    UCHAR ucToneDetectorMode;
    WORD wMaxExteriorTDItem;
    TD_ITEM_CFG TDItemCfg[TDITEM_NULL];
    WORD wIsNoVocDtrTime;
    //+++ END +++ added by sh for New Tone Detector, 2008-05-13.

    //++START++ added by sniffxu for SHN Card and update by zyq 2007.10.15
    BOOL  bSipUseIPv6;        //是否使用IPv6(TRUE=USE, FALSE=FORBIDDEN)
    DWORD  eSipProtoType;        //SIP承载的协议类型(0=UDP, 1=TCP, 2=TLS)

 //   char  szSipDisplayname[56];      //Displayname for SIP URI
  //  char  szSipUsername[56];       //Username for SIP URI
    char  szSipDomain[56];       //Domain for SIP URI
  //  BOOL  bSipRegister;        //Register with Domain Flag
    char  szSipLocalIdentity[256];     //Local SIP Uri

    char  szSipLocalUdpAddress[MAX_SIPIP_ADDR_LENGTH];     //绑定UDP使用的IP地址
    DWORD  dwSipLocalUdpPort;       //使用UDP时,绑定侦听端口
    int   nSipMinRtpPort;        //指定的RTP端口范围的最小值
    int   nSipMaxRtpPort;        //指定的RTP端口范围的最大值
    int   nSipSendDTMFType;       //发送DTMF的方式(0-rfc2833, 1-outband, 2-inband)
    DWORD  dwSipNetCheckTimer;       //检查网络故障的时间间隔(UNITS IS MS)
    DWORD  dwSipHeartTimer;       //心跳时间(UNITS IS MS)

    char  szSipRouteAddress[256];      //指定Outbound Server地址(IP:PORT OR MACNAME:PORT)
    char  pSipLogFile[256];        //指定日志文件名
    DWORD  dwSipDebugLevel;       //指定日志等级(0 ~ 7)
    int   nSipEvtThreadPool;       //指定SIP事件捕捉线程池数(<5)
    int   nSipEnableAudioCount;      //当前可用的AudioCodec数目
    int   nSipUseAudioCodeLst[MAX_AUDIO_CODEC_COUNT]; //指定最多可用的AudioCodec列表

    char  szSipNatAddress[256];      //NAT网络环境的配置
    DWORD  dwSipNatPort;        //NAT网络环境的配置
    //++ END ++ added by sniffxu for SHN Card and update by zyq 2007.10.15
	//SynSipStackManager  SipCfgFor32A[MAX_BOARD]; //added by wza for SHN-240B-CT/PCI+VoIP卡,2007.11.12
	CFG_SIP	SipCfg;//新的配置
    //+++START+++ added by helei, merged by jyp for voip-group,2006.12.25
    IP_CFG  IPCfg;
    //+++ END +++ added by helei, merged by jyp for voip-group,2006.12.25

    //add by JKS for 万腾-增加MaxWaitAutoDailAnswer 2007.12.10, 0
    int   wIsdnMaxWaitAutoDialAnswerTime;
    //add by JKS for 万腾-增加MaxWaitAutoDailAnswer 2007.12.10, 1

    AMD_CFG  AMDCfg;//added by schuhwy

	DWORD dwVocEnergyMinValue[MAX_BOARD];	//added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23

	BOOL	bEchoNoVoiceToTalking;	//检测到回铃后无声直接进入通话 SC-3847
	MediaParam	mdParam32A;
	BOOL	bEnOpenComTs;	//开放语音卡h.100总线所有时隙,0 默认不开放, 1开放 //added by yy for SC-4116
	BOOL  bCreateDumpWhenCrash;	//minidump pgy
	BOOL  bOvrlEnrgEventOut;	//北京强讯OvrlEnrgLevel事件专用输出开关。此事件除了北京强讯，无人会用，甚至这个事件有什么用，我都忘了。by xxh
	int	  nSpyWaitUnavailableTime;
	//+++START+++   added by liuyong for support Kewl Start, 2011.7.22
	DWORD nKSVoltageThreshold;
	WORD nKSKeepTime;
	BOOL bEnableKewlStart;
	//+++END+++     added by liuyong for support Kewl Start, 2011.7.22

	char  privatepatch[50]; //added by xiaxinjun for OS-1669 2012.07.17
    int nFaxMode;					//传真模式
	int fax_signalling;				//基于什么信号发送ReInvite

	int nPolarity[MAX_EM_CH];
	int nPolarityDuration[MAX_EM_CH];
	int nIPCorType[MAX_EM_CH];
	int nThreshold[MAX_EM_CH];
	int nVoiceDuration[MAX_EM_CH];
	int nSilenceDuration[MAX_EM_CH];
	int nMaxPttDuration[MAX_EM_CH];
	int nSamplingDuration[MAX_EM_CH];
	int nEmCorFirst[MAX_EM_CH];
}SYS_CONFIG, *PSYS_CONFIG;

typedef struct tagAPP_CH
{
    int  nBId;
    int  nBCh;
    int  nState;

    int  nLogicPcm;
    int  nBPcm;
    int  nTs;
}APP_CH, *PAPP_CH;

//add by wangjiang for cPCI 2003.4.23---begin

typedef struct tagSTARTPARA
{
    int nBId;
    int nIntNo;
    BOOL bOpenClock;
}START_PARA;

//add by wangjiang for cPCI 2003.4.23---end

//#pragma pack()

//struct definition about conference operation


//definition of shared data between processes invoking this DLL

#pragma pack()

#ifdef _SHSSM_CPP
#ifdef OS_MSWIN
#pragma data_seg (".SsmData")
BOOL bIsSsmLoaded = FALSE;
int  n8A8UMaxUserBoard = 0;
BOOL b8A8UBoardAddrError = FALSE;
#pragma data_seg ()
#elif defined(OS_UNIX)
BOOL bIsSsmLoaded = FALSE;
int n8A8UMaxUserBoard = 0;
BOOL b8A8UBoardAddrError = FALSE;
#endif
BOOL bIsSsmLoaded_CurrentProcess = FALSE;//added by jyp for 多卡多进程 SC-3299, 2009-8-11
#endif


#ifdef _SHSSM_CPP
#define SHSSM_CPP
#else
#define SHSSM_CPP extern
#endif



SHSSM_CPP char   szSsmErrMsg[300];

SHSSM_CPP LPFNDSTRECRAWDATA		lpfnDSTRecRawDataProcess;	//added by wangfeng for DST-24B Release, 2009.06.09
SHSSM_CPP LPFNDSTRECBITFLOW		lpfnDSTRecBitFlowProcess;	//added by wangfeng for DST-24B Release, 2009.06.09

//SHSSM_CPP LARGE_INTEGER lnSysTime;  //appended by cxg,2002.10.23
//SHSSM_CPP LARGE_INTEGER lnSysTimeFrq; //appended by cxg,2002.10.23
SHSSM_CPP WORD   wErrorCode;
SHSSM_CPP BOOL   bOpenSsmAPI;
SHSSM_CPP MMRESULT  wRecPlayTimer;
SHSSM_CPP BOOL   bEnBoardClockProc;
SHSSM_CPP PFNONSYSCMD pfnOnSysCmd[SYS_CMD_NULL];

SHSSM_CPP SYS_CONFIG Cfg;
SHSSM_CPP BOARD_INFO Board[MAX_BOARD];
SHSSM_CPP PAPP_CH  pAppCh;
SHSSM_CPP BOOL   bMultiCardMultiProcess; //added by xxb for 支持多卡多进程, 2004.09.01

SHSSM_CPP CRITICAL_SECTION  csVChQueueLock;  //added by xxh for support shv, 2006.8.30
SHSSM_CPP CRITICAL_SECTION csSs7APILock;
SHSSM_CPP CRITICAL_SECTION csThreadLock;  // appended by cxg for 坐席振铃.深圳海力邦, 2002.04.26
SHSSM_CPP CRITICAL_SECTION csEventFilterLock; // appened by hunnad for eventfilter lock, 2007.12.18
SHSSM_CPP CRITICAL_SECTION csCloseBoardLock;    //Lock for Close Board//added by yy for MN-406 

SHSSM_CPP HANDLE hEventStop;
//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP HANDLE hCfgEvent;
SHSSM_CPP HANDLE hCfgSharedMemory;
SHSSM_CPP HANDLE hSsmCfgThread;
SHSSM_CPP PDEBUG_TRANF lpCfgSharedMemory;
//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
//+++start+++	added by wangfeng for synIPR, 2011.07.15
SHSSM_CPP EVENT_INFO IPRDChEvtInfo;
SHSSM_CPP EVENT_INFO IPRDongleAddedEvtInfo;
SHSSM_CPP EVENT_INFO IPRDongleRemovedEvtInfo;
SHSSM_CPP EVENT_INFO IPRNICLinkedEvtInfo;
SHSSM_CPP EVENT_INFO IPRNICUnlinkedEvtInfo;
SHSSM_CPP EVENT_INFO IPRAuthOverflowEvtInfo;
SHSSM_CPP EVENT_INFO IPRMediaSessionStartedEvtInfo;
SHSSM_CPP EVENT_INFO IPRMediaSessionStopedEvtInfo;
SHSSM_CPP EVENT_INFO IPRMediaSessionStartedTooEvtInfo;
SHSSM_CPP EVENT_INFO IPRMediaSessionFowardingEvtInfo;
SHSSM_CPP EVENT_INFO IPRMediaSessionFowardStopedEvtInfo;
SHSSM_CPP EVENT_INFO IPRStationAddedEvtInfo;
SHSSM_CPP EVENT_INFO IPRStationRemovedEvtInfo;
SHSSM_CPP EVENT_INFO IPRActiveSessionAndRecInfo;
SHSSM_CPP EVENT_INFO IPRDeActiveAndStopRecInfo;
SHSSM_CPP EVENT_INFO IPADongleAddedEvtInfo;
SHSSM_CPP EVENT_INFO IPHaveNoIdleCh;
SHSSM_CPP EVENT_INFO IPADongleRemovedEvtInfo;
//+++ end +++	added by wangfeng for synIPR, 2011.07.15
//+++start+++ added by netwolf for SynIPR,2011.07.22
SHSSM_CPP EVENT_INFO IPRRecSlaverConnectEvtInfo;
SHSSM_CPP EVENT_INFO IPRRecSlaverDisConnectEvtInfo;
SHSSM_CPP EVENT_INFO IPRRecSlaverStartEvtInfo;
SHSSM_CPP EVENT_INFO IPRRecSlaverCloseEvtInfo;
SHSSM_CPP EVENT_INFO IPRRecSlaverInit;
//+++ end +++ added by netwolf for SynIPR,2011.07.22
#if defined(OS_UNIX)
SHSSM_CPP HANDLE hRecPlayTimerEventStop;
SHSSM_CPP HANDLE hRecPlayTimerThread;
#endif
SHSSM_CPP HANDLE hSsmEvtThread;
SHSSM_CPP HANDLE hSsmEvtThreadSs7;
SHSSM_CPP HANDLE hSsmEvtThread8ms;

SHSSM_CPP void CloseLog(int nCloseLogType);//modified by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP BOOL WriteEventToLog(WORD wEvent, int nReference, DWORD dwParam); //added by xxh for write api to log, 2006.9.21
SHSSM_CPP BOOL WriteEventToLog(WORD wEvent, int nReference, DWORD dwParamwEvent,DWORD dwSubReason,DWORD dwXtraInfo,DWORD dwEventFlag,PUCHAR pvBuffer); //added by cy for sc-5602 for more log,2010-11-25
SHSSM_CPP BOOL OutputDbgviewMsg(PCHAR p);   //added by xxh for write api to log, 2006.9.21
SHSSM_CPP BOOL OutputDbgviewMsg(int ch, PCHAR p); //added by xxh for write api to log, 2006.9.21
SHSSM_CPP BOOL Cic_OutputDbgviewMsg(int cic, PCHAR p); //added by tlg for write api to log, 20011.7.12
SHSSM_CPP BOOL OutputDbgviewMsg(int ch1, int ch2, PCHAR p);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP BOOL OutputDbgviewMsg(int ch1,int ch2, int ch3, PCHAR p);//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP BOOL OutputEventToDbgView(WORD wEvent, int nReference, DWORD dwParam); //added by liyun
#ifdef SHP_A3_TRACE

#ifdef OS_MSWIN
	SHSSM_CPP DWORD tlsindex_szDbgApi; // address of shared memory
	SHSSM_CPP DWORD tlsindex_szDbgApi0; // address of shared memory
	SHSSM_CPP DWORD tlsindex_DbgApiCh; // address of shared memory

	#define APIDEBUG_PROLOG() \
	char*			szDbgApi; \
	char*			szDbgApi0; \
	int*			DbgApiCh; \
	szDbgApi = (char*)TlsGetValue(tlsindex_szDbgApi); \
	szDbgApi0 = (char*)TlsGetValue(tlsindex_szDbgApi0); \
	DbgApiCh = (int*)TlsGetValue(tlsindex_DbgApiCh); \
	if (szDbgApi == NULL) \
	{ \
		szDbgApi = (char*) LocalAlloc(LPTR, 1000); \
		if (szDbgApi != NULL) \
			TlsSetValue(tlsindex_szDbgApi, szDbgApi); \
	} \
	if (szDbgApi0 == NULL) \
	{ \
		szDbgApi0 = (char*) LocalAlloc(LPTR, 300); \
		if (szDbgApi0 != NULL) \
			TlsSetValue(tlsindex_szDbgApi0, szDbgApi0); \
	} \
	if (DbgApiCh == NULL) \
	{ \
		DbgApiCh = (int*) LocalAlloc(LPTR, sizeof(int)); \
		if (DbgApiCh != NULL) \
			TlsSetValue(tlsindex_DbgApiCh, DbgApiCh); \
	}
#else
	extern pthread_key_t szDbgApi_key;
	extern pthread_key_t szDbgApi0_key;
	extern pthread_key_t DbgApiCh_key;
	#define APIDEBUG_PROLOG() \
	char*			szDbgApi=NULL; \
	char*			szDbgApi0=NULL; \
	int*			DbgApiCh=NULL; \
	if(pthread_getspecific(szDbgApi_key) == NULL)\
	{\
		szDbgApi = (char*)malloc(1000);\
		szDbgApi0 = (char*)malloc(300);\
		DbgApiCh = (int*)malloc(sizeof(int));\
		assert(szDbgApi);assert(szDbgApi0);assert(DbgApiCh);\
		pthread_setspecific(szDbgApi_key,szDbgApi);\
		pthread_setspecific(szDbgApi0_key,szDbgApi0);\
		pthread_setspecific(DbgApiCh_key,DbgApiCh);\
	}else {\
		szDbgApi = (char*)pthread_getspecific(szDbgApi_key);\
		szDbgApi0 = (char*)pthread_getspecific(szDbgApi0_key);\
		DbgApiCh = (int*)pthread_getspecific(DbgApiCh_key);\
	}
#endif

SHSSM_CPP char			szDVStr[500];			// appended by cxg,02.20,2002 for API-DEBUG
SHSSM_CPP char			szDVStr0[100];			// appended by cxg,02.20,2002 for API-DEBUG
SHSSM_CPP char			szDVStr1[100];			// appended by cxg,02.20,2002 for API-DEBUG

//modified by xxh for write api to log, 2006.12.11
//主要修改了OutputDebugString 为 OutputDbgviewMsg
#define APIDEBUG_APPEND_ERRMSG \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi0,"return=ERROR: %s",szSsmErrMsg);\
            strcat(szDbgApi, szDbgApi0);\
            if(*DbgApiCh == -1)OutputDbgviewMsg(szDbgApi); \
            else     OutputDbgviewMsg(*DbgApiCh, szDbgApi); \
        }\
    }
#define APIDEBUG_RETURN_OK \
    {\
        if(Cfg.bApiDbg) \
        {\
            strcat(szDbgApi, "return=OK");\
            if(*DbgApiCh == -1)OutputDbgviewMsg(szDbgApi); \
            else     OutputDbgviewMsg(*DbgApiCh, szDbgApi); \
        }\
    }
#define APIDEBUG_RETURN_INT(nResult) \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi0,"return=%d",nResult);\
            strcat(szDbgApi, szDbgApi0);\
            if(*DbgApiCh == -1)OutputDbgviewMsg(szDbgApi); \
            else     OutputDbgviewMsg(*DbgApiCh, szDbgApi); \
        }\
    }
#define APIDEBUG_RETURN_LONG(lResult) \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi0,"return=%ld",lResult);\
            strcat(szDbgApi, szDbgApi0);\
            if(*DbgApiCh == -1)OutputDbgviewMsg(szDbgApi); \
            else     OutputDbgviewMsg(*DbgApiCh, szDbgApi); \
        }\
    }
#define APIDEBUG_8A8U_TOSSM \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi," ------>");\
            OutputDbgviewMsg(szDbgApi);\
        }\
    }
#define APIDEBUG_8A8U_RETURN(s1,s2) \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi," ------>%s:  return=%s",s1,s2);\
            OutputDbgviewMsg(szDbgApi);\
        }\
    }
#define APIDEBUG_8A8U_RETURN_DWORD(s1,dw) \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi," ------>%s:  return=%ld",s1,dw);\
            OutputDbgviewMsg(szDbgApi);\
        }\
    }
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#define APIDEBUG_APPEND_ERRMSG_EX(ch2) \
    {\
        if(Cfg.bApiDbg) \
        {\
            wsprintf(szDbgApi0,"return=ERROR: %s",szSsmErrMsg);\
            strcat(szDbgApi, szDbgApi0);\
            if(*DbgApiCh == -1)OutputDbgviewMsg(szDbgApi); \
            else     OutputDbgviewMsg(*DbgApiCh,ch2,szDbgApi); \
        }\
    }
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

#else
#define APIDEBUG_APPEND_ERRMSG
#define APIDEBUG_RETURN_OK
#define APIDEBUG_RETURN_INT(nResult)
#define APIDEBUG_RETURN_LONG(lResult)
#define APIDEBUG_8A8U_TOSSM
#define APIDEBUG_8A8U_RETURN(s1,s2)
#define APIDEBUG_8A8U_RETURN_DWORD(s1,dw)
#define APIDEBUG_APPEND_ERRMSG(ch2)//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
#endif



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ INITIALIZATION OPERATION  @@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP BOOL StartSsm(LPCSTR fnShConfig, BOOL bEnable, PEVENT_SET_INFO pEventSet);
/* +++ start +++ add by jince problem :DS-9823 */
SHSSM_CPP int CbSynSipRcvRegisterSetCallBack(RCVREGISTER RcvRegisterCallBackA, int nSupportSipAgent);
SHSSM_CPP int CbSynSipRegisterToRemoteSetCallBack(REGISTERTOREMOTE RcvRegisterCallBackA);
/* +++ end +++*/
SHSSM_CPP void CloseSsm();
SHSSM_CPP void GetLastErrMsg(LPSTR szErrMsgBuf);
SHSSM_CPP WORD GetErrCode();
SHSSM_CPP void SetErrCode(WORD wErrCod);
SHSSM_CPP void SuspendClock(BOOL bSuspend);
SHSSM_CPP void SuspendCard();
SHSSM_CPP void ResumeCard();
SHSSM_CPP BOOL CheckConfigFile(LPCSTR lpstrSrc, LPCSTR lpcstrDefault, LPSTR lpstrActual);
SHSSM_CPP BOOL ReadShConfigFile(LPSTR lpFile);
SHSSM_CPP int ReadAppChList(LPSTR fnShConfig);
SHSSM_CPP BOOL ValidateAppCh(int ch);
SHSSM_CPP int GetTotUsableBoardCh();
SHSSM_CPP BOOL AllocChInfoMem();
SHSSM_CPP void FreeChInfoMem();
SHSSM_CPP BOOL AllocPlayBuf();
SHSSM_CPP void FreePlayBuf();
SHSSM_CPP BOOL AllocRecordBuf();
SHSSM_CPP void FreeRecordBuf();
SHSSM_CPP BOOL AllocTxDtmfBuf();
SHSSM_CPP void FreeTxDtmfBuf();
SHSSM_CPP BOOL AllocRxDtmfBuf();
SHSSM_CPP void FreeRxDtmfBuf();
SHSSM_CPP BOOL AllocAppChInfoMem();
SHSSM_CPP void FreeAppChInfoMem();
SHSSM_CPP BOOL AllocSsmMem();
SHSSM_CPP void FreeSsmMem();
SHSSM_CPP int GetMaxUsableBoard();
SHSSM_CPP int GetMaxCfgBoard();
SHSSM_CPP WORD GetRxDtmfBufSize();
SHSSM_CPP BOOL ValidateBoardId(int nBId, BOOL bShowErrMsg);
SHSSM_CPP LONG GetAccreditId(int nBId);
SHSSM_CPP WORD InitBoard(LPSTR pszCfgFile);
SHSSM_CPP WORD ValidateBoardInt();  //appended by cxg,09.25,2001
SHSSM_CPP void CloseBoard(int nline);
SHSSM_CPP int IsSsmLoaded();
SHSSM_CPP void SetSsmLoadedFlag(BOOL bFlag);
SHSSM_CPP BOOL CreateCfgFileMap();//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP BOOL CreateCfgEvent();//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP void OpenSsmApi(BOOL bFlag);
SHSSM_CPP BOOL SsmApiIsOpen();
SHSSM_CPP BOOL QueryIsPciBoard(int nBId);  //add by wangjiang 2002.5.23
SHSSM_CPP BOOL QueryIsUsbBoard(int nBId);  //aadded by mengjin for USB取不到序列号,2006.4.3
SHSSM_CPP BOOL QueryIsCompatcPCIBoard(int nBId); //add by wangjiang for cPCI 2003.4.23
SHSSM_CPP BOOL CheckPcmSSxConfiguration(LPSTR lpFile); //added by yz for PCM Configuration BUG 08.12.3
//modify by yy for SC- 3970(cno7_shssm.cpp 'WriteApiMsgToLog' : undeclared identifier error), 2010.01.26
SHSSM_CPP BOOL WriteApiMsgToLog(PCHAR p); //added by xxh for Write api to log, 2006.9.21//masked by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP void ApiPrintMsg(int ch1,int ch2,int ch3,int nParaCnt,PCHAR p,BOOL bLogTimer);	//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP void LogTimer();//added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP void PrintSystemInfo(LPCTSTR pucMsg,BOOL bUpdatePara);
SHSSM_CPP void PrintPcmLinkInfo_A(int nCallMode );
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ CODEC PROCESS @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP int MakePlayFormat(int nFormat, int nTrans);
SHSSM_CPP int NeedCodecTrans(int nHwCodecType, int nSrcFmt);
SHSSM_CPP BOOL SetCodecTrans1st(int nHwCodecType, int nSrcFmt, int* pnTrans);
SHSSM_CPP BOOL SetCodecTrans2nd(int nFmt1, int nTrans1, int nFmt2, int* pnTrans2);
//SHSSM_CPP BOOL IsValidCodec(int codec,BOOL bEnHwMp3Rec); //masked by yxh for 2B+D rec, 2004.12.20
SHSSM_CPP BOOL IsValidCodec(int codec, PREC_OP pOpRec); //added by yxh for 2B+D rec, 2004.12.20
SHSSM_CPP BOOL IsValidDeCodec(int codec);
SHSSM_CPP BOOL IsValidDeCodecA(int codec, PPLAY_OP pOpPlay); //added by mengjin for VOX Play,2005.8.9
SHSSM_CPP BOOL SetRecCodecTrans(int nHwCodecType, int* nSrcFmt, int* pnTrans);
SHSSM_CPP BOOL ChkStartOffset(int nCodec, DWORD dwStartOffset);
SHSSM_CPP BOOL IsValidDataSize(LONG datasize, int codec);
//SHSSM_CPP DWORD DataLenForXms(int nCodec, DWORD dwTime);        //maskedby mengjin for VOX Play,2005.8.9
SHSSM_CPP DWORD DataLenForXms(int nCodec, DWORD dwTime, PPLAY_OP pOpPlay); //added by mengjin for VOX Play,2005.8.9
//SHSSM_CPP DWORD CalculateDataTime(int nCodec, DWORD dwDataLen); //maskedby mengjin for VOX Play,2005.8.9
SHSSM_CPP DWORD CalculateDataTime(int nCodec, DWORD dwDataLen, PPLAY_OP pOpPlay); //maskedby mengjin for VOX Play,2005.8.9

SHSSM_CPP DWORD AdjustDataLen(int nCodec, DWORD pdwDataLen);
SHSSM_CPP void AdjustRecBufSize(DWORD* pRecBufSize);
SHSSM_CPP void AdjustPlayBufSize(DWORD* pPlayBufSize);
SHSSM_CPP int IsWavFile(LPCSTR filename, int *codec, LPDWORD dwHeadLen, LPDWORD pdwDataLen);

//SHSSM_CPP void InitWavHead(PCH_INFO pCh);//masked by ouyang for rec fail,2003.6.25
SHSSM_CPP BOOL InitWavHead(PCH_INFO pCh);  //added by ouyang for rec fail,2003.6.25

SHSSM_CPP DWORD GetWavHeadLen(int nCodec);
SHSSM_CPP void UpdateWavHead(PCH_INFO pCh, BOOL bRecEnd);
SHSSM_CPP void UpdateStereoWavHead(PCH_INFO pCh);	//added by yjl for SC-1915, 2008.11.12
SHSSM_CPP int TransUlawToLinear(unsigned char input);
SHSSM_CPP int TransAlawToLinear(unsigned char input);
SHSSM_CPP unsigned char TransLinearToUlaw(int input);
SHSSM_CPP unsigned char TransLinearToAlaw(int input);
SHSSM_CPP void TransDataFormat(LPBYTE pszBuf, DWORD dwLen, WORD wTrans);




//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ SEND TONE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP BOOL QueryOpSendTone(PCH_INFO pCh);
SHSSM_CPP void InitTxToneOp(int nBId);
SHSSM_CPP BOOL StartGenerateTone(PCH_INFO pCh, int nToneType, DWORD dwOnTime, DWORD dwOffTime, BOOL bThreadLock);
SHSSM_CPP BOOL StopGenerateTone(PCH_INFO pCh, BOOL bThreadLock);

SHSSM_CPP BOOL SetTxTonePara(PCH_INFO pCh, int nFreq1, int nVolume1, int nFreq2, int nVolume2);   //appended by cxg,2001.07.19
SHSSM_CPP BOOL GetTxTonePara(PCH_INFO pCh, int* pnFreq1, int* pnVolume1, int* pnFreq2, int* pnVolume2); //appended by cxg,2001.07.19


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@   RxDTMF OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitRxDtmfProc(int nBId);
SHSSM_CPP void DTMF_OnRcvDtmfChar(PCH_INFO pCh, char cDtmf, int nLen);

SHSSM_CPP void DTMF_OnRcvMFChar(PCH_INFO pCh, char cDtmf);//add by cy for sc-5976 at 2011-3-15 

SHSSM_CPP void DTMF_OnDTOn(PCH_INFO pCh, char cDtmf);
SHSSM_CPP void DTMF_OnDTOff(PCH_INFO pCh, char cDtmf);
SHSSM_CPP void SSM_WaitDtmfHandler(PCH_INFO pCh, WORD wEvent, char cDtmf);
#ifdef TcNo7_EXPORTS
#define EnableRxDtmf(x,y) {}
#else
SHSSM_CPP void EnableRxDtmf(PCH_INFO pCh, BOOL bRun);
#endif
//SHSSM_CPP BOOL SetWaitDtmf(PCH_INFO pCh, WORD wTimeOut, WORD wMaxLen, char cEndChar, BOOL bWithEndChar);//maske by xxb, for 多个接收结束字符,2004.10.20
SHSSM_CPP BOOL SetWaitDtmf(PCH_INFO pCh, DWORD dwTimeOut, WORD wMaxLen, char* szEndChar, BOOL bWithEndChar);//added by xxb, for 多个接收结束字符,2004.10.20
SHSSM_CPP WORD ChkWaitDtmf(PCH_INFO pCh, LPSTR pszDtmf);
#ifdef TcNo7_EXPORTS
#define ClearRxDtmfBuf(x)
#define CancelWaitDtmf(x)
#else
SHSSM_CPP void ClearRxDtmfBuf(PCH_INFO pCh);
SHSSM_CPP void CancelWaitDtmf(PCH_INFO pCh);  //appended by cxg for XXXWaitDtmf, 10.08,2001
#endif
SHSSM_CPP BOOL QueryOpRxDtmf(PCH_INFO pCh);
SHSSM_CPP WORD GetRxDtmfLen(PCH_INFO pCh);
SHSSM_CPP BOOL Get1stDtmf(PCH_INFO pCh, char* pcDtmf);
SHSSM_CPP BOOL Get1stDtmfClr(PCH_INFO pCh, char* pcDtmf);
SHSSM_CPP BOOL GetLastDtmf(PCH_INFO pCh, char* pcDtmf);
SHSSM_CPP WORD GetDtmfStr(PCH_INFO pCh, LPSTR pszDtmf);

SHSSM_CPP WORD GetMFStr(PCH_INFO pCh, LPSTR pszMF);//add by cy for sc-5976 at 2011-3-15

SHSSM_CPP WORD GetDtmfStrA(PCH_INFO pCh);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ TXDTMF OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitTxDtmfProc(int nBId);
#ifdef TcNo7_EXPORTS
#define TxDtmfHandler(x,y) {}
#else
SHSSM_CPP void TxDtmfHandler(PCH_INFO pCh, WORD wEvent);
#endif
SHSSM_CPP BOOL QueryOpTxDtmf(PCH_INFO pCh);
SHSSM_CPP BOOL QueryOpTxFlash(PCH_INFO pCh);
SHSSM_CPP int GetFreeTxDtmfBufSpace(PCH_INFO pCh);
SHSSM_CPP BOOL IsStdDtmfChar(char cDtmf);
SHSSM_CPP BOOL ValidateTxDtmfString(PCH_INFO pCh, LPCSTR szDtmf, int nDtmfLen);
SHSSM_CPP void WriteTxDtmfBuf(PCH_INFO pCh, LPCSTR pszDtmf);
#ifdef TcNo7_EXPORTS
#define WriteTxDtmfBufChar(x,y)
#else
SHSSM_CPP void WriteTxDtmfBufChar(PCH_INFO pCh, char cDtmf);
#endif
SHSSM_CPP BOOL ChkTxDtmf(PCH_INFO pCh);
SHSSM_CPP void TxFlash(PCH_INFO pCh, WORD time);
SHSSM_CPP BOOL SetTxDtmfPara(PCH_INFO pCh, WORD wOnTime, WORD wOffTime);
SHSSM_CPP BOOL SetTxDtmfPara8A8U(WORD wOnTime, WORD wOffTime);
SHSSM_CPP void GetTxDtmfPara(PCH_INFO pCh, PWORD pwOnTime, PWORD pwOffTime);


//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@ TONE ANALYZE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//+++start+++ added by schuhwy
SHSSM_CPP void InitAMD(int nBId);
SHSSM_CPP void StartAMD(PCH_INFO pCh);
SHSSM_CPP void CloseAMD(PCH_INFO pCh);
SHSSM_CPP void ClearAMDResult(PCH_INFO pCh);
void ControlAMD(PCH_INFO pCh, BOOL bStart);
//+++ end +++ added by schuhwy
SHSSM_CPP void InitToneAnalyze(int nBId);
SHSSM_CPP void CCIRDetector_OnEvent(PCH_INFO pCh, WORD wEvent, PVOID pv);	//sc-3535
SHSSM_CPP void ToneAnalyzeHandler(PCH_INFO pCh, WORD wEvent, PVOID pv);
SHSSM_CPP void ToneDetector_OnEvent(PCH_INFO pCh, WORD wEvent, PVOID pv);//added by sh for New Tone Detector, 2008-05-13.
SHSSM_CPP void SetToneAnalyzePara(PCH_INFO pCh, BOOL bThreadLock);
SHSSM_CPP BOOL QueryOpToneAnalyze(PCH_INFO pCh);
SHSSM_CPP BOOL GetVocFxFlag(PCH_INFO pCh, int nSelFx, BOOL bClear);
SHSSM_CPP void ClearVocF1Flag(PCH_INFO pCh);
SHSSM_CPP void ClearVocF2Flag(PCH_INFO pCh);
SHSSM_CPP void ExecuteAMD(PCH_INFO pCh);//Answering Machine Detection.  added by schuhwy
#ifdef TcNo7_EXPORTS
#define ClearToneAnalyzeResult(x)
#define StartToneAnalyze(x,y) {}
#define CloseToneAnalyze(x,y) {}
#else
SHSSM_CPP void ClearToneAnalyzeResult(PCH_INFO pCh);
SHSSM_CPP void StartToneAnalyze(PCH_INFO pCh, BOOL bThreadLock);
SHSSM_CPP void CloseToneAnalyze(PCH_INFO pCh, BOOL bThreadLock);
#endif
SHSSM_CPP int  GetToneAnalyzeResult(PCH_INFO pCh);
SHSSM_CPP DWORD GetOverallEnergy(PCH_INFO pCh);
SHSSM_CPP int  GetBusyToneLen(PCH_INFO pCh);
SHSSM_CPP int GetBusyToneCount(PCH_INFO pCh);
SHSSM_CPP int GetRingEchoToneTime(PCH_INFO pCh);

SHSSM_CPP BOOL SetTonePara(PCH_INFO pCh, WORD wToneFreq1, WORD wToneBW1, WORD wToneFreq2, WORD wToneBW2, DWORD dwIsToneRatio);
SHSSM_CPP void GetTonePara(PCH_INFO pCh, PWORD pwToneFreq1, PWORD pwToneBW1, PWORD pwToneFreq2, PWORD pwToneBW2, PDWORD pdwIsToneRatio);
SHSSM_CPP BOOL SetIsDialToneDtrTime(PCH_INFO pCh, WORD wIsDialToneDtrTime);
SHSSM_CPP void GetIsDialToneDtrTime(PCH_INFO pCh, PWORD pwIsDialToneDtrTime);
SHSSM_CPP BOOL SetBusyTonePeriod(PCH_INFO pCh, WORD wBusyTonePeriod);
SHSSM_CPP void GetBusyTonePeriod(PCH_INFO pCh, PWORD pwBusyTonePeriod);
SHSSM_CPP BOOL SetIsBusyToneDtrCnt(PCH_INFO pCh, WORD wIsBusyToneDtrCnt);
SHSSM_CPP void GetIsBusyToneDtrCnt(PCH_INFO pCh, PWORD pwIsBusyToneDtrCnt);
SHSSM_CPP BOOL SetRingEchoTonePara(PCH_INFO pCh, WORD wRingEchoOnTime, WORD wRingEchoOffTime);
SHSSM_CPP BOOL GetRingEchoTonePara(PCH_INFO pCh, PWORD pwRingEchoOnTime, PWORD pwRingEchoOffTime);
SHSSM_CPP void GetIsNoVocDtrmTime(PCH_INFO pCh, PWORD pwIsNoVocDtrmTime);
SHSSM_CPP BOOL SetVoiceFreqFxPara(PCH_INFO pCh, WORD wSelFx, WORD wFx, WORD wFxBW, DWORD dwIsVocFxRatio, WORD wIsVocFxDtrTime);
SHSSM_CPP BOOL GetVoiceFreqFxPara(PCH_INFO pCh, WORD wSelFx, PWORD pwFx, PWORD pwFxBW, PDWORD pdwIsVocFxRatio, PWORD pwIsVocFxDtrTime);
SHSSM_CPP BOOL SetVoiceOnDetermineTime(PCH_INFO pCh, WORD wIsVocDtrTime);
SHSSM_CPP void GetVoiceOnDetermineTime(PCH_INFO pCh, PWORD pwIsVocDtrTime);
SHSSM_CPP BOOL SetMinVocDtrEnergy(PCH_INFO pCh, DWORD dwMinVocDtrEnergy);
SHSSM_CPP BOOL SetMinVocDtrEnergy8A8U(DWORD dwMinVocDtrEnergy);
SHSSM_CPP void GetMinVocDtrEnergy(PCH_INFO pCh, PDWORD pdwMinVocDtrEnergy);

SHSSM_CPP void SetPeakBW(PCH_INFO pCh, WORD nPeakBW);
SHSSM_CPP int GetPeakBW(PCH_INFO pCh);
SHSSM_CPP LONG GetPeakEnergy(PCH_INFO pCh);
SHSSM_CPP int GetPeakFreq(PCH_INFO pCh);

SHSSM_CPP BOOL SetEn2ndToneAnalyze(PCH_INFO pCh, BOOL bEn);
SHSSM_CPP BOOL GetEn2ndToneAnalyze(PCH_INFO pCh);
SHSSM_CPP BOOL Set2ndTonePara(PCH_INFO pCh, WORD wToneFreq1, WORD wToneBW1, WORD wToneFreq2, WORD wToneBW2, DWORD dwIsToneRatio);
SHSSM_CPP void Get2ndTonePara(PCH_INFO pCh, PWORD pwToneFreq1, PWORD pwToneBW1, PWORD pwToneFreq2, PWORD pwToneBW2, PDWORD pdwIsToneRatio);
SHSSM_CPP BOOL Set2ndIsDialToneDtrTime(PCH_INFO pCh, WORD wIsDialToneDtrTime);
SHSSM_CPP void Get2ndIsDialToneDtrTime(PCH_INFO pCh, PWORD pwIsDialToneDtrTime);
SHSSM_CPP int Get2ndToneAnalyzeResult(PCH_INFO pCh);
SHSSM_CPP void Clear2ndToneAnalyzeResult(PCH_INFO pCh);
SHSSM_CPP int Get2ndBusyToneLen(PCH_INFO pCh);
SHSSM_CPP int Get2ndBusyToneCount(PCH_INFO pCh);
SHSSM_CPP BOOL Set2ndBusyTonePeriod(PCH_INFO pCh, WORD wBusyTonePeriod);
SHSSM_CPP void Get2ndBusyTonePeriod(PCH_INFO pCh, PWORD pwBusyTonePeriod);
SHSSM_CPP BOOL Set2ndIsBusyToneDtrCnt(PCH_INFO pCh, WORD wIsBusyToneDtrCnt);
SHSSM_CPP void Get2ndIsBusyToneDtrCnt(PCH_INFO pCh, PWORD pwIsBusyToneDtrCnt);
SHSSM_CPP BOOL Set2ndRingEchoTonePara(PCH_INFO pCh, WORD wRingEchoOnTime, WORD wRingEchoOffTime);
SHSSM_CPP BOOL Get2ndRingEchoTonePara(PCH_INFO pCh, PWORD pwRingEchoOnTime, PWORD pwRingEchoOffTime);
//++++START++++ masked by LM for 上海刘锦宏,2001.11.02
SHSSM_CPP BOOL SetBusyTonePeriodEx(PCH_INFO pCh, int nType, WORD wMax, PWORD pwPeriod);
SHSSM_CPP int GetBusyTonePeriodEx(PCH_INFO pCh, int nType, PWORD pwPeriod);
//++++END++++ masked by LM for 上海刘锦宏,2001.11.02

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@ RING DETECT OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitRingDetectProc(int nBId);
SHSSM_CPP void RingDetectProc(PCH_INFO pCh, int nEvent);
SHSSM_CPP void StartRingDetect(PCH_INFO pCh);
SHSSM_CPP void CloseRingDetect(PCH_INFO pCh);
SHSSM_CPP BOOL QueryOpRingDetect(PCH_INFO pCh);
SHSSM_CPP int GetRingCount(PCH_INFO pCh);
SHSSM_CPP int GetCallBackRingCount(PCH_INFO pCh);
SHSSM_CPP BOOL GetRingFlag(PCH_INFO pCh);
SHSSM_CPP void ClearRingCount(PCH_INFO pCh);
SHSSM_CPP BOOL QueryOpGetCallerId(PCH_INFO pCh, BOOL bShowErrMsg);
SHSSM_CPP BOOL SetCallerIdToRxDtmfBuf();



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ CALL OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void MagnetChCallProc(PCH_INFO pCh, int nEvent);//added by ouyang for Magnet Module 2003.1.18
SHSSM_CPP void MagnetChCallProcInit(PCH_INFO pCh);//added by ouyang for Magnet Module 2003.1.18
SHSSM_CPP void AnalogChCallProcInit(PCH_INFO pCh);
//SHSSM_CPP void AnalogChCallProc(PCH_INFO pCh);    // masked by cxg for new polar-reverse, 2002.04.27
SHSSM_CPP void AnalogChCallProc(PCH_INFO pCh, int nEvent);  // appended by cxg for new polar-reverse, 2002.04.27
SHSSM_CPP BOOL AnalogHangup(PCH_INFO pCh);      // appended by cxg for new polar-reverse, 2002.04.27
SHSSM_CPP BOOL AnalogPickup(PCH_INFO pCh);      // appended by cxg for new polar-reverse, 2002.04.27
SHSSM_CPP int  AnalogChAutoDial(PCH_INFO pCh, LPCSTR szPhoNum); // appended by cxg for new polar-reverse, 2002.04.27
SHSSM_CPP int AnalogSetMaxWaitAutoDialAnswerTime(PCH_INFO pCh, int nSeconds);// +++start+++ added by yy for SC-5215, 2010.08.24
//SHSSM_CPP void InitCallProc();   //masked by wangjiang for cPCI 2003.4.23
SHSSM_CPP void InitCallProc(int nBId);  //add by wangjiang for cPCI 2003.4.23

SHSSM_CPP WORD ChkAutoDial(PCH_INFO pCh);//added by xxb,for 事件驱动,2004.05.14
SHSSM_CPP void SetAutoDialResult(PCH_INFO pCh, WORD wDialResult);
SHSSM_CPP int  GetChState(PCH_INFO pCh);
SHSSM_CPP int GetChCallerName(PCH_INFO pCh, LPSTR szCallerName); //added by xxh for SsmGetCallerName, 2006.6.29
SHSSM_CPP int FetchCallerId(PCH_INFO pCh, LPSTR szCallerId);
SHSSM_CPP int FetchCallerIdEx(PCH_INFO pCh, LPSTR szCallerIdEx);
SHSSM_CPP void ClearCallerId(PCH_INFO pCh);
SHSSM_CPP void ClearCallerIdEx(PCH_INFO pCh);

SHSSM_CPP void StartATrkCalleeConnectAnalysis(PCH_INFO pCh);//Added by xxb for 模拟电话线被叫摘机检测新算法,2003.2.27

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@ BARGEIN OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitOpBargeIn(int nBId);
SHSSM_CPP BOOL QueryOpBargeIn(PCH_INFO pCh, BOOL bShowErrMsg);
SHSSM_CPP void BI_OnChange(PCH_INFO pCh, PUCHAR puc);
//SHSSM_CPP int SetIsBargeInDtrmTime(PCH_INFO pCh, WORD wIsBargeInDtrmTime, CRITICAL_SECTION* pCS);
SHSSM_CPP int SetIsBargeInDtrmTime(PCH_INFO pCh, WORD wIsBargeInDtrmTime); //add by wangjiang for Ver4.0 2003.5.20
//SHSSM_CPP BOOL SetBargeInSens(PCH_INFO pCh, int nBargeInSens, CRITICAL_SECTION* pCS);
SHSSM_CPP BOOL SetVoiceEnergyMinValue(PCH_INFO pCh, DWORD nVoiceEnergyMinValue);	//add by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23
SHSSM_CPP BOOL SetBargeInSens(PCH_INFO pCh, int nBargeInSens); //add by wangjiang for Ver4.0 2003.5.20
SHSSM_CPP BOOL GetBargeIn(PCH_INFO pCh);
SHSSM_CPP BOOL DetectNoSound(PCH_INFO pCh);
SHSSM_CPP DWORD GetNoSoundTime(PCH_INFO pCh);
SHSSM_CPP DWORD GetNoSoundDtrmTime(PCH_INFO pCh);
SHSSM_CPP WORD GetIsBargeInDtrmTime(PCH_INFO pCh);
SHSSM_CPP DWORD GetVoiceEnergyMinValue(PCH_INFO pCh);	//added by yjl for SC-2816	配置项VoiceEnergyMinValue相应函数,2009/04/23
SHSSM_CPP WORD GetBargeInSens(PCH_INFO pCh);
#ifdef TcNo7_EXPORTS
#define SetDetectBargeIn(x,y) {}
#else
SHSSM_CPP void SetDetectBargeIn(PCH_INFO pCh, BOOL bDetect);
#endif



//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@ RECORD/PLAY TIMER @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@

SHSSM_CPP VOID CALLBACK OnRecPlayTimer(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2);
SHSSM_CPP BOOL WriteBufToFile(PCH_INFO pCh, BOOL bFromBufA);
SHSSM_CPP BOOL WriteBufToStereoFile(PCH_INFO pCh);
//SHSSM_CPP void StopRecPlayOp();  //masked by wangjiang for CPCI 2002.10.11
SHSSM_CPP void StopRecPlayOp(int nBId); //add by wangjiang for CPCI 2002.10.11
#ifdef TcNo7_EXPORTS
#define StopRecAndPlayOnRemoteHangup(x) {;}
#else
SHSSM_CPP BOOL StopRecAndPlayOnRemoteHangup(PCH_INFO pCh); //appended by xxb for 恒生,01.09,2002
#endif
SHSSM_CPP int  GetDTMFStopPlayCharSet(PCH_INFO pCh, LPSTR lpstrDtmfCharSet);  //add by wangjiang for cPCI 2003.4.23
SHSSM_CPP int  SetDTMFStopPlayCharSet(PCH_INFO pCh, LPCSTR lpstrDtmfCharSet);  //add by wangjiang for cPCI 2003.4.23

//added by cxq for GSM RecToMem, 2006.08.23
SHSSM_CPP BOOL WriteBufToMem(PCH_INFO pCh, BOOL bFromBufA);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@ PLAY OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitPlayOp(int nBId);
SHSSM_CPP BOOL QueryOpPlay(PCH_INFO pCh);
SHSSM_CPP BOOL QueryOpFunSelector(PCH_INFO pCh, int nOpFun);
SHSSM_CPP BOOL SetChPlayVolume(PCH_INFO pCh, int nVolume);
SHSSM_CPP void SetDSPF(PCH_INFO pCh, BOOL bDspf);
SHSSM_CPP BOOL GetDSPF(PCH_INFO pCh);
SHSSM_CPP void SetBISPF(PCH_INFO pCh, BOOL bBispf);
SHSSM_CPP BOOL GetBISPF(PCH_INFO pCh);
SHSSM_CPP WORD GetPlayType(PCH_INFO pCh);
SHSSM_CPP BOOL PlayFile(PCH_INFO pCh, LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwLen);
SHSSM_CPP BOOL StopChPlayFile(PCH_INFO pCh, int StopReason, BOOL bEventFilter);
SHSSM_CPP BOOL PausePlayFile(PCH_INFO pCh);
SHSSM_CPP BOOL RestartPlayFile(PCH_INFO pCh, int mode, DWORD dwPara);
//++++START+++++ modified by cqb for SHCTI030902
//SHSSM_CPP DWORD GetPlayedTime(PCH_INFO pCh);
SHSSM_CPP DWORD GetPlayedTime(PCH_INFO pCh , BOOL bFromFileHead = FALSE);
SHSSM_CPP int   GetPlayingFileInfo(PCH_INFO pCh , int* pnFormat , LONG* pnTotalTime);
//++++END++++
SHSSM_CPP int GetPlayedPercentage(PCH_INFO pCh);
SHSSM_CPP DWORD GetDataBytesToPlay(PCH_INFO pCh);
SHSSM_CPP int CheckPlay(PCH_INFO pCh);
SHSSM_CPP BOOL PlayIndexString(PCH_INFO pCh, LPCSTR pszIdxStr);
SHSSM_CPP BOOL PlayIndexList(PCH_INFO pCh, WORD wIdxListLen, PWORD pwIdxList);
SHSSM_CPP BOOL StopPlayIndex(PCH_INFO pCh, int StopReason);
SHSSM_CPP BOOL ClearFileList(PCH_INFO pCh);
SHSSM_CPP BOOL AddToFileList(PCH_INFO pCh, LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwLen);
SHSSM_CPP BOOL PlayFileList(PCH_INFO pCh);
SHSSM_CPP BOOL StopPlayFileList(PCH_INFO pCh, int StopReason);
SHSSM_CPP BOOL PlayMem(PCH_INFO pCh, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset, DWORD dwStopOffset);
SHSSM_CPP BOOL SetStopPlayOffset(PCH_INFO pCh, DWORD dwStopPlayOffset);
SHSSM_CPP BOOL StopPlayMem(PCH_INFO pCh, int StopReason, BOOL bEventFilter);
//SHSSM_CPP BOOL StartChPlayFile(PCH_INFO pCh);//masked by xxb, for 停录放音会出现句柄无效,2003.7.18
SHSSM_CPP BOOL StartChPlayFile(PCH_INFO pCh);//appended by xxb, for 停录放音会出现句柄无效,2003.7.18
SHSSM_CPP BOOL ReadFileToBuf(PCH_INFO pCh, int bToBufA, BOOL bFirstRead = FALSE);//modify by cy 2011-1-20 for sc-5812
SHSSM_CPP BOOL ReadIndexToPlayBuf(PCH_INFO pCh, int bToBufA);
SHSSM_CPP void LockIdxList(PCH_INFO pCh);
SHSSM_CPP void UnLockIdxList(PCH_INFO pCh);
SHSSM_CPP BOOL StartPlayIndexList(PCH_INFO pCh, WORD wIdxListLen, PWORD pwIdxList);
//SHSSM_CPP BOOL DecidePlayFileCodec(int nHwDfltPlayCodec, PFILEINFO pPF, LPSTR pszFileName, int nFormat); //masked by mengjin for VOX Play,2005.8.9
SHSSM_CPP BOOL DecidePlayFileCodec(PCH_INFO pCh, int nHwDfltPlayCodec, PFILEINFO pPF, LPCSTR pszFileName, int nFormat); //added by mengjin for VOX Play,2005.8.9

SHSSM_CPP BOOL GetPlayFileInfo(PFILEINFO pPF, LPCSTR pszFileName, DWORD dwStartPos, DWORD dwLen, DWORD dwShareMode);
SHSSM_CPP BOOL ReadFileListToPlayBuf(PCH_INFO pCh, int bToBufA);
SHSSM_CPP BOOL ReadMemListToPlayBuf(PCH_INFO pCh, BOOL bToBufA);
SHSSM_CPP BOOL PlayMemList(PCH_INFO pCh, PWORD pMemList, WORD wMemListLen);
SHSSM_CPP BOOL StopPlayMemList(PCH_INFO pCh, int StopReason);

SHSSM_CPP DWORD GetDataBytesPlayed(PCH_INFO pCh); //add by wangjiang 2002.12.25
SHSSM_CPP void PlayCloseHandle(PCH_INFO pCh);//appended by xxb, for 停录放音会出现句柄无效,2003.7.18

SHSSM_CPP BOOL StopPlayMemBlock(PCH_INFO pCh, int StopReason);
SHSSM_CPP PMEMBLOCK_PLAYOBJECT GetPlayObject(PPLAY_OP pPO);
SHSSM_CPP BOOL CALLBACK PlayEndProc(int nBId, int nBCh);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@    RECORD OPERATION   @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitRecordOp(int nBId);
SHSSM_CPP void InitMp3RecordOp();//Appended by xxb,2002.10.24
SHSSM_CPP void InitG729ARecordOp(); //added by yxh for 2B+D rec, 2004.12.20
SHSSM_CPP void InitGSMRecordOp();  //added by mengjin for 60B GSM Rec,2007.8.8
SHSSM_CPP void InitADPCMRecordOp(); //added by mengjin for VOX Rec,2005.7.4
SHSSM_CPP void InitVOXRecordOp();   //added by mengjin for VOX Rec,2005.7.4

SHSSM_CPP BOOL QueryOpRec(PCH_INFO pCh);
SHSSM_CPP BOOL SetChRecVolume(PCH_INFO pCh, int nVolume);
SHSSM_CPP WORD SetGetRecType(PCH_INFO pCh);
//+++start+++	added by wangfeng for DST-24B Release, 2009.06.09	
SHSSM_CPP void RecRawData(PCH_INFO pCh);
SHSSM_CPP void StopRecRawData(PCH_INFO pCh);
SHSSM_CPP void SetRecRawCtrl0(PCH_INFO pCh, WORD wCtrlData);
SHSSM_CPP void SetRecRawCtrl1(PCH_INFO pCh, WORD wCtrlData);
SHSSM_CPP void StartRecBitFlow(PCH_INFO pCh);
SHSSM_CPP void StopRecBitFlow(PCH_INFO pCh);
//+++ end +++	added by wangfeng for DST-24B Release, 2009.06.09
SHSSM_CPP void SetVoxChSelect(PCH_INFO pCh, WORD wVoxChSelect);	//added by wangfeng for os-414, 2011.09.01
//SHSSM_CPP BOOL RecToFile(PCH_INFO pCh, LPSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask);
//SHSSM_CPP BOOL RecToFileA(PCH_INFO pCh, LPSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,LPRECTOMEM pfnRecToMem); //masked by sh for SsmRecToFileB, 2006.07.28
//SHSSM_CPP BOOL RecToFileA(PCH_INFO pCh, LPSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,LPRECTOMEM pfnRecToMem, PVOID pV);	//added by sh for SsmRecToFileB, 2006.07.28
SHSSM_CPP BOOL RecToFileA(PCH_INFO pCh, LPCSTR pszFileName, int nFormat, DWORD dwStartPos, DWORD dwBytes, DWORD dwTime, int nMask,LPRECTOMEM pfnRecToMem, LPRECTOMEMB pfnRecToMemB, PVOID pV);	//added by jyp for SsmRecToFileB, 2008.12.02
SHSSM_CPP BOOL StopRecToFile(PCH_INFO pCh, BOOL bCloseFile);
SHSSM_CPP BOOL StartRecToFile(PCH_INFO pCh);
SHSSM_CPP DWORD GetRecTime(PCH_INFO pCh);
SHSSM_CPP DWORD GetDataBytesToRecord(PCH_INFO pCh);
SHSSM_CPP BOOL RestartRecToFile(PCH_INFO pCh);
SHSSM_CPP BOOL PauseRecToFile(PCH_INFO pCh);
SHSSM_CPP int ChkRecToFile(PCH_INFO pCh);
SHSSM_CPP BOOL RecToMem(PCH_INFO pCh, int nFormat, LPBYTE pBuf, DWORD dwBufSize, DWORD dwStartOffset);
SHSSM_CPP BOOL StopRecToMem(PCH_INFO pCh);
SHSSM_CPP BOOL StopRecordMemBlock(PCH_INFO pCh);

SHSSM_CPP BOOL QueryOpRecAGC(PCH_INFO pCh);
//SHSSM_CPP void SetRecAGC(PCH_INFO pCh, BOOL bEnable);	//masked by wangfeng for sc-4650, 2010.04.30
SHSSM_CPP void SetRecAGC(PCH_INFO pCh, int nAGCSwitch);	//added by wangfeng for sc-4650, 2010.04.30
SHSSM_CPP BOOL GetRecAGCSwitch(PCH_INFO pCh);

SHSSM_CPP int SetTruncateTail(PCH_INFO pCh, DWORD dwTime);
SHSSM_CPP DWORD GetTruncateTailTime(PCH_INFO pCh);

SHSSM_CPP BOOL QueryOpRecMixer(PCH_INFO pCh);
SHSSM_CPP void SetRecMixer(PCH_INFO pCh, BOOL bEnRecMixer, int nMixerVolume);

//+++start+++ masked by jyp for 使G729a和其他格式操作一样 SC-1647
//SHSSM_CPP void SetG729RecMixer(PCH_INFO pCh, BOOL bEnRecMixer, int nMixerVolume);  //added by mengjin for SHD-60B-CT/PCI/FJ,2007.8.14
//+++ end +++ masked by jyp for 使G729a和其他格式操作一样 SC-1647

SHSSM_CPP void GetRecMixer(PCH_INFO pCh, int* pnEnRecMixer, int* pnMixerVolume);

SHSSM_CPP int IsValidSpyRecCh(PCH_INFO pCh, int codec);//added by jyp for sc-286

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@ ADAPTIVE FILTER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitAdpFltrOp(int nBId);
SHSSM_CPP BOOL QueryOpEchoKiller(PCH_INFO pCh, BOOL bShowErrMsg);
SHSSM_CPP void SetAdaptiveFilter(PCH_INFO pCh, BOOL bRun);
SHSSM_CPP int GetAdaptiveFilterState(PCH_INFO pCh);
SHSSM_CPP void SetAdaptiveFilterStudy(PCH_INFO pCh, BOOL bRun);
SHSSM_CPP int GetAdaptiveFilterStudyState(PCH_INFO pCh);
SHSSM_CPP int SaveEchoKillerPara(PCH_INFO pCh);
SHSSM_CPP int GetEchoKillerRatio(PCH_INFO pCh);




//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POWER-AMPLIFIER OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP BOOL QueryOpPowerAmp(PCH_INFO pCh, BOOL bShowErrMsg);
SHSSM_CPP void InitOpPowerAmp(int nBId);
SHSSM_CPP int SetPowerAmpVlm(PCH_INFO pCh, int nVolume);
SHSSM_CPP BOOL UnLinkToMonitor(int nChS, int nChM);
SHSSM_CPP BOOL LinkToMonitor(PCH_INFO pChS, PCH_INFO pChM);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ POLAR REVERSE OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP BOOL QueryOpPolarRvrs(PCH_INFO pCh, BOOL bShowErrMsg);
SHSSM_CPP void InitPolarRvrsProc(int nBId);
SHSSM_CPP void PolarRvrsProc(PCH_INFO pCh, int nEvent);
SHSSM_CPP void KewlStartProc(PCH_INFO pCh, int nEvent); //added by liuyong for os-176, 2011.7.21

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ FSK OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP BOOL QueryOpFskEchoCancell(PCH_INFO pCh);

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API DEBUGVIEW OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
#ifdef SHP_A3_TRACE
SHSSM_CPP void DVApiShowError();
SHSSM_CPP void DVApiShowOK();
SHSSM_CPP void DVApiShowINT(int nResult);
SHSSM_CPP void DVApiShowDWORD(DWORD dwResult);
SHSSM_CPP void DVApiShowError(int ch);
SHSSM_CPP void DVApiShowError(int ch1, int ch2);
SHSSM_CPP void DVApiShowOK(int ch);
SHSSM_CPP void DVApiShowINT(int ch, int nResult);
SHSSM_CPP void DVApiShowDWORD(int ch, DWORD dwResult);
#endif
SHSSM_CPP LPSTR EvntToS(int nEvent, LPSTR lpstrS);
SHSSM_CPP LPSTR ChStateToS(int nState, LPSTR s);
//+++START+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14
SHSSM_CPP int SetLogEnable(int nLogType,int nLogEnable,int nLogCreatMode);
SHSSM_CPP int SetLogAttribute(int nLogCreatPeriod,int nLogMaxKeep,int nLogMaxPeriod,LPCSTR pLogFilePath);
SHSSM_CPP int InitLogConfig(LPSTR fnShConfig);
SHSSM_CPP void GetChTypeForLog();
SHSSM_CPP void GetLogAttribute(PINT pLogCreatePeriod,PINT pLogMaxKeep,PINT pLogMaxPeriod,LPSTR pLogFilePath);
//+++END+++added by gaoliang for sc-2643 改进当前日志输出情况/2009/05/14

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API DTR OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//+++START+++ added by yxh for 2B+D, 2004.12.23
//SHSSM_CPP WORD GetLCDStr(PCH_INFO pCh, LPSTR pszLCDStr); //masked by yxh for DST, 2006.6.15
SHSSM_CPP BOOL QueryOpDTRC(PCH_INFO pCh, BOOL bShowErrMsg);
SHSSM_CPP BOOL SetDTRCChMixerVolume(PCH_INFO pCh, int nGroup, int nVolume1, int nVolume2);
SHSSM_CPP BOOL GetDTRCChMixerVolume(PCH_INFO pCh, int nGroup, int* pnVolume1, int* pnVolume2);
//+++ END +++ added by yxh for 2B+D, 2004.12.23
//+++START+++ added by yxh for GetDKeyStr, 2005.09.02
//SHSSM_CPP WORD GetDKeyStr(PCH_INFO pCh, LPSTR pszDKeyStr); //masked by yxh for DST, 2006.6.15
//+++ END +++ added by yxh for GetDKeyStr, 2005.09.02
//+++START+++ added by yxh for SimulantScene, 2005.09.27
//SHSSM_CPP BOOL SendRawData2A3(PCH_INFO pCh, UCHAR ucCmd, WORD wLen, PUCHAR pucData); //masked by yxh for DST, 2006.6.15
//+++ END +++ added by yxh for SimulantScene, 2005.09.27

//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@ API VCH OPERATION @@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP void InitVChQueueBuf(); //added by xxh for support shv, 2006.8.30

extern int FSK_RcvHandler(PCH_INFO pCh, int nEvent, PUCHAR pucData);

//+++START+++ added by helei, merged by jyp for voip-group,2006.12.25
SHSSM_CPP BOOL startTxIPDataToRtp(int ch,  int nCodec, PDWORD pdwUser);
SHSSM_CPP BOOL closeIPChan(int ch);
SHSSM_CPP void regTxIPDataTxToRtp(BOOL bH323, LPVOID lpTxIPDataToDsp);
SHSSM_CPP void regRxIPDataRxFromRtp(BOOL bH323, LPVOID lpRxIPDataFromDsp);
SHSSM_CPP BOOL startRxIPDataFromRtp(int ch, int nCodec, PDWORD pdwRxUser);
SHSSM_CPP BOOL onRcvOutBandDtmf(int ch, CHAR cDtmf);
SHSSM_CPP int getIPCardProtocType(int);
SHSSM_CPP BOOL CheckSIPSupport();
SHSSM_CPP BOOL CheckH323Support();
SHSSM_CPP void  regCloseIPChanAck(BOOL bH323, LPVOID lpCloseIPChanAck);
//+++ END +++ added by helei, merged by jyp for voip-group,2006.12.25

SHSSM_CPP int  GetReferState(PCH_INFO pCh);

SHSSM_CPP void Callback_RecToFile(PCH_INFO pCh, PBYTE pBuf, DWORD dwToWrite);
SHSSM_CPP LPBYTE Callback_RecToFile_FixedLength(PCH_INFO pCh);
SHSSM_CPP void Set_RecOp_dwSysRecBufSize(PREC_OP pRec);
SHSSM_CPP int IPSetChForwardNum(PCH_INFO pCh, LPCSTR szUri);
SHSSM_CPP int IPInitiateTransfer(PCH_INFO pCh, LPCSTR szUri);
SHSSM_CPP int IPSipSetMsgFieldParameter(PCH_INFO pCh,int nMsgType,DWORD dwParam, LPCSTR h_Name,LPCSTR h_Value);
// +++Start+++ added by hunnad for SHN240B, 2008.1.16
SHSSM_CPP int SHNLoad537(int boardID);
SHSSM_CPP int SHNUpdateSystem(LPCSTR fileName);
SHSSM_CPP void init_pcap_file(FILE* f,int linktype);
SHSSM_CPP void dump_pcap(FILE* f, int len, BYTE *buf);
SHSSM_CPP void pchartobyte(char* msg, BYTE* bt);
SHSSM_CPP void Start_Decode_HDLC(PCH_INFO pCh);
//+++start+++ added by netwolf for SynIPR,2011.05.20
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@ API SynIPR OPERATION  @@@@@@@@@@@@@@@@@@@@@@@@@
//@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@
SHSSM_CPP BOOL CheckIPRRSupport();
SHSSM_CPP BOOL CheckIPRASupport();
SHSSM_CPP void InitIPRParam(int nBId);
//+++ end +++ added by netwolf for SynIPR,2011.05.20

SHSSM_CPP int GetActiveSession(int ch);
SHSSM_CPP void SetActiveSessionInfo(int nCh,bool bChangeState);
int transfer_byte_order(char *p, int len);
#endif

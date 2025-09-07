#ifndef __IPR_COMMON_H
#define __IPR_COMMON_H

#include "shpa3api.h"

#define REC_TYPE_AGC	1	//开启AGC功能
#define REC_TYPE_INBANDDTMF	2	//开启带内DTMF检测功能

//日志等级划分
enum SL_LogLevel
{
	SL_SERIOUS = 0,	//严重，系统级别的错误
	SL_ERROR,	//错误，操作或返回值不对
	SL_WARNNING,//警告，值有不对，可能影响最终结果
	SL_SIMPLEINFO,	//信息，一些中间信息
	SL_DETAILINFO,  //信息，详细信息，包括api何时进入，何时退出
	SL_MOSTDETAIL,
	SL_DEBUG,	//调试信息，可能只有开发者能看得懂
};

//通讯报文ID
enum CommunicationID
{
	ID_CM_START = 0,	//通讯报文定义开始，没啥用
	ID_SM_HEARTBEAT,	//心跳包 Slaver-->Master
	ID_MS_INITSLAVER,	//初始化 Master-->Slaver
	ID_MS_CREATENEW_SS,	//请求创建新的Session链接 Master-->Slaver
	ID_MS_DISCONNECT_SS,	//请求断开Session链接 Master-->Slaver
	ID_SM_DISCONNECT_SS,	//主动断开Session链接 Slaver-->Master
	ID_MS_START_REC,	//开始录音的请求 Master-->Slaver
	ID_MS_STOP_REC,		//停止录音的请求 Master-->Slaver
	ID_SM_STOP_REC,		//主动停止录音 Slaver-->Master
	ID_MS_PAUSE_REC,	//暂停录音的请求 Master-->Slaver
	ID_MS_RESTART_REC,	//重新开始录音的请求 Master-->Slaver
	ID_SM_REPORT_DTMF_INFO,	//Slaver端检测到DTMF信息 Slaver-->Master
	ID_SM_REC_DATA,			//内存录音录音数据 Slaver-->Master
//	ID_MS_GET_REC_INFO,	//请求获取录音进展 Master-->Slaver
//	ID_SM_GET_REC_INFO_CB,	//录音进展请求回复(也可以扩展成自动隔一段时间即回复一下) Slaver-->Master
	ID_SM_REPORT_REC_INFO,	//自动报告录音进展情况 Slaver-->Master
	ID_SM_LOG_INFO_CB,	//返回日志信息，在初始化时被设置成需要返回时才返回 Slaver-->Master

	ID_MS_INITSLAVER_EX,	//初始化（高级版），增加了文件名产生规则和录音规则 Master-->Slaver
	ID_MS_START_REC_SIMPLE,	//开始录音的请求（精简版），减少中间传输的数据量，
							//前提是初始化时已经设置好文件名产生规则了 Master-->Slaver
	ID_SM_REPORT_COMPUTER_INFO,	//上传Slaver端的计算机硬件信息 Slaver-->Master
	ID_MS_START_REC_SLAVER,	//开启录音Slaver，使其进入正常工作状态 Master-->Slaver
	ID_MS_CLOSE_REC_SLAVER,	//关闭录音Slaver，使其进入怠工状态 Master-->Slaver

	ID_SM_REQUEST_CB,		//对Master请求的回复，Slaver-->Master

	ID_MS_CONNECT_SS_AND_REC,	//Master向Slaver发送建立Sesssion并录音的请求
	ID_MS_STOP_REC_AND_DISCONNECT,	//Master向Slaver发送停止录音并断开Sesssion的请求
	ID_MS_SET_VOLUMN, //master向slaver设置音量
	ID_CM_UNKNOWN,			//我也不知道干啥用的
	ID_CM_MAX,			//统计报文数量，没实际意义
};

#pragma pack(push,1)
//报文结构体定义
//心跳包
typedef struct tagHeartBeat
{
	DWORD dwHeartBeatTime;	//心跳次数
	int	nTotalResources;	//Slaver端的录音资源总数
	int nActiveResources;	//Slaver端的活动资源总数
	int nThreadPairs;		//线程对数
}*pHeartBeat;

//初始化
typedef struct tagInitInfo
{
	UCHAR ucMixType;	//默认的混音类型
	WORD wRecOtherType;	//默认的其他录音类型，一个比特位表示一个信息
	int nRecPVlm;		//primary端的默认录音音量
	int nRecSVlm;		//secondary端的默认录音音量
	UCHAR ucLogLevel;	//日志等级
	UCHAR ucLogType;	//日志记录方式，e.g.传给Master还是录在本地	//0:printf 1:DbgView 2:LogFile 3:to master
	WORD wRcvSpan;		//每个接收线程处理的时间间隔
	WORD wMainWorkSpan;	//每个主线程处理的时间间隔
	DWORD dwMaxJitterDelay;	//最大的JitterBuffer延迟时间
	DWORD dwMinJitterDelay;	//最小的JitterBuffer延迟时间
	DWORD dwCInBLen;		//CodecInBuffer缓冲区的大小
	int nRecordStateReturnTime;
	DWORD dwReverse;		//保留位，可能还有其他设置
}*pInitInfo;

//开启录音Slaver
typedef struct tagStartSlaver
{
	int nTotalResources;	//录音资源总数
	int nThreadPairs;		//线程对总数
}*pStartSlaver;

//Master请求创建新的Session
typedef struct tagCreateNewSS
{
	DWORD dwSessionId;	//SessionId
	IPR_Addr PrimaryAddr;	//primary的地址
	int nPrimaryCodec;		//primary的编解码类型
	int nRcvPPort;			//用来接收Primary的数据的端口
	IPR_Addr SecondaryAddr;	//secondary的地址
	int nSecondaryCodec;	//secondary的编解码类型
	int nRcvSPort;			//用来接收Secondary的数据的端口
}*pCreateNewSS;

//Slaver对请求创建新的Session的响应
typedef struct tagCreateNewSS_CB
{
	DWORD dwSessionId;	//SessionId
	int nResponse;		//0表示拒绝，1表示成功
}*pCreateNewSS_CB;

//Master或Slaver请求关闭Session
typedef struct tagDisConnectSS
{
	DWORD dwSessionId;	//SessionId
}*pDisConnectSS;

//Master请求开始录音
typedef struct tagStartRec
{
	DWORD dwSessionId;	//需要录音的SessionId
	char szFilePath[256];	//录音文件名，上限为256bytes
	DWORD dwStartPos;	//录音起始偏移量
	DWORD dwRecTime;	//录音持续时间，-1为一直录音
	DWORD dwRecLength;	//需要录音的数据长度，-1为一直录音
	int nFormat;		//录音数据的编码格式
	int nRecMixType;	//混音类型
	int nRecOtherType;	//其他的录音设置
	int nRecPVlm;		//primary端的录音音量
	int nRecSVlm;		//secondary端的录音音量
	int nMask;			//停止录音类型
	int nCh;
	BOOL bCallBackMode;	//是否支持回调模式，回调模式下SLAVER需要将录音数据返回给MASTER端
}*pStartRec;

typedef struct tagSetVolumn
{
	int nRecPrimaryVolume;	//primay端的录音音量，当开启AGC时该设置无效
	int nRecSecondaryVolume;	//secondary端的录音音量，当开启AGC时该设置无效
	DWORD dwSessionId;;
}*pSetVolumn;

//Slaver请求停止录音
typedef struct tagStopRec
{
	DWORD dwSessionId;	//SessionId
}*pStopRec;

//Slaver报告录音状态
typedef struct tagReportRecInfo
{
	DWORD dwSessionId;	//SessionId
	int nRecState;		//录音状态 0：正常结束 1：正在进行 2：被暂停
	int nEndReason;		//0	录音任务进行中
						//1 录音任务被应用程序终止
						//2 录音任务因检测到DTMF按键字符而终止
						//3 录音操作因检测到对端挂机而终止
						//4 录音任务自然终止
						//5 文件录音任务被暂停
						//6 文件录音任务因写入文件失败而终止
						//7 录音任务因系统不支持而终止			
	DWORD dwRecTime;	//录音已经持续的时间
	DWORD dwRecLastTime;//录音还剩余的时间，-1为无效
	DWORD dwRecLen;		//录音已经持续的字节数
	DWORD dwRecLastLen;	//录音还剩余的字节数，-1为无效
}*pReportRecInfo;

typedef struct tagReportDTMFInfo
{
	DWORD dwSessionId;
	char cDTMF;			//DTMF信息 0表示无DTMF
	char cDTMFSide;		//DTMF是哪一方产生的，0：primary 1：secondary 
}*pReportDTMFInfo;

//暂停录音
typedef struct tagPauseRec
{
	DWORD dwSessionId;
}*pPauseRec;

//重新开始录音
typedef struct tagRestartRec
{
	DWORD dwSessionId;
}*pRestartRec;

//Slaver主动停止录音
typedef struct tagSlaverStopRec
{
	DWORD dwSessionId;
	int nEndReason;
}*pSlaverStopRec;

//Slaver报告日志信息
typedef struct tagReportLogInfo
{
	int nLogLevel;		//日志等级
	char szLog[260];	//日志信息
}*pReportLogInfo;

//内存录音数据
typedef struct tagMemRecData
{
	DWORD dwSessionId;
	int nDataLen;	//有用的数据长度
	char szData[1024];	//录音数据，真正有用的数据内容以nDataLen为准
}*pMemRecData;

#define MAX_NET_ADAPTER	6
//存放计算机信息
typedef struct tagComputerInfo
{
	char szOSVersion[128];		//操作系统型号
	int nCPUNO;					//CPU数量
	char szCPUInfo[256];		//CPU信息
	ULONG ulPhysicalMemory;		//物理内存,单位为MB (1K=1024)
	ULONG ulHardDisk;			//硬盘,单位为GB	(1K=1000)
	WORD wStartRcvPort;			//RTP的起始接收端口
	WORD wEndRcvPort;			//RTP的终止接收端口
	int nNetAdapterNO;			//网络适配器数量
	UCHAR ucMAC[MAX_NET_ADAPTER][6];//MAC地址
	DWORD dwIPAddr[MAX_NET_ADAPTER];//IP地址
	DWORD dwMask[MAX_NET_ADAPTER];	//子网掩码
	DWORD dwGateway[MAX_NET_ADAPTER];	//网关
}*pComputerInfo;

//对请求信息的回复
typedef struct tagRequestCB
{
	int nCBCmdId;			//需要回复的信令ID
	DWORD dwSessionId;		//SessionId有的信令需要，有的不需要
	int nTotalResources;	//Slaver端的录音资源总数
	int nActiveResources;	//Slaver端的活动资源总数
	int nResponse;			//请求的执行情况
}*pRequestCB;

typedef struct tagNewSSAndRec
{
	DWORD dwSessionId;	//SessionId
	char szFilePath[256];	//录音文件名，上限为256bytes
	DWORD dwStartPos;	//录音起始偏移量
	DWORD dwRecTime;	//录音持续时间，-1为一直录音
	DWORD dwRecLength;	//需要录音的数据长度，-1为一直录音
	int nFormat;		//录音数据的编码格式
	int nRecMixType;	//混音类型
	int nRecOtherType;	//其他的录音设置
	int nRecPVlm;		//primary端的录音音量
	int nRecSVlm;		//secondary端的录音音量
	int nMask;			//停止录音类型

	int nRTPPayload;	//RTP负载值
	int nRcvPPort;			//用来接收Primary的数据的端口
	int nRcvSPort;			//用来接收Secondary的数据的端口	
}*pNewSSAndRec;
#pragma pack(pop)
//nResponse所代表的含义
enum ResponseValue
{
	RESPONSE_SUCCESS,	//0成功，
	RESPONSE_UNKNOWN,	//1未知，
	RESPONSE_TIMEOUT,	//2超时，
	RESPONSE_PACKET_ERROR,			//3报文数据异常，
	RESPONSE_SESSION_ACTIVED,		//4该SessionId已处于活动中，
	RESPONSE_FIND_SESSION_FAILED,	//5忙资源列表中找不到该SessionId，
	RESPONSE_NEW_SESSION_FALIED,	//6创建新的Session失败
	RESPONSE_CRATE_FILE_FAILED,		//7文件创建失败，
	RESPONSE_FIND_RECORDING_SESSION_FAILED,	//8找不到活动的SessionId，
	RESPONSE_ALREAD_RECORDING,		//9该SessionId已处于录音中，
	RESPONSE_ALREAD_PAUSED,			//10该SessionId已处于录音停止中，
	RESPONSE_NOT_RECORDING,			//11该SessionId未处于录音状态，
	RESPONSE_NOT_RECORDING_TO_FILE,	//12该SessionId未处于录音到文件状态，
	RESPONSE_NOT_PAUSED,			//13该SessionId未处于录音暂停状态，
	RESPONSE_RECORD_DATA_TOO_SHORT,	//14要求录音的数据长度不够
	RESPONSE_INITWAVEHEAD_FALIED,	//15初始化WAV文件头出错
	RESPONSE_SLAVER_ALREAD_STARTED,	//16该Slver之前已经被分配过资源并开启，
	RESPONSE_NEW_RESOURCES_FAILED,	//17申请资源过程失败，
	RESPONSE_SLAVER_ALREAD_CLOSED,	//18该Slver本来就没有被开启，
	RESPONSE_UNSUPPORT_FORMAT,      //19不支持的数据编码格式，
	RESPONSE_UNSUPPORT_PAYTYPE,     //20不支持的rtp负载值 
	RESPONSE_NOT_ENOUGH_IDLE_RESOURCES,	//21没有足够的空闲资源
	RESPONSE_CREATE_THREAD_FAIL      //22创建线程失败
};
#endif

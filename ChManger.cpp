/* $Id: ChManager.cpp 2012-02-17 14:55 netwolf$ *
* 通道管理统一接口源文件
*/
#ifndef __CHMANAGER_CPP__
#define __CHMANAGER_CPP__
#include "CmmHeader.h"
#include "DbgLog.h"
#include "CtiOp.h"
#include "HInterface.h"
#include "ChManger.h"
#include "callitem.h"
#include "ReadConfig.h"
#include "DialTools.h"
#include "RecManager.h"
#include "SMGManager.h"
#include "SipRegister.h"
#include <math.h>
#include "VoicePlay.h"
#include "curl/curl.h"

PGWCH g_pchmng = NULL;
int g_mfcr2_Protocol;
int g_nMaxCh = 0;
int g_maxCPU = 0;
int g_threadmaxch = 0;
int g_nMaxPcmNum;
int g_nSendDtmfType = 0;
int g_nEnableCpg183180 = 0;
WORD g_RedirectingParam = 0x0331;
int g_nSendDtmfBySipinfo = 0;
int g_nMaxAnalogCh = 0;	//模拟通道总数
int g_nInternalMaxAnalogCh[MAX_MODULE_NUM];
int g_iTimes = 0;
int g_nIsRestart = 1;
int g_nLanguage = 1;
int g_nModifySipPort = 0;
int g_nDisconnect[4][16];
//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
int g_nPreInviteNum[MAX_SIP_GROUPS];
int g_nLoop = 0;
//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
DWORD g_dwCpsTime = 0;
int g_Cmdfd = -1;
u64 g_usage = 0;
vector<int> g_vecSipRegStatus(MAX_SIP_TRUNKS,1);
int  g_nFreeDGTChSize = 0;
int  g_nFreeIPChSize = 0;

int  g_nChNumOnEth[ETH_NUM] = {0};
int g_nUseableChSize[MAX_PCM_NUM];

//+++START+++added by gb for DS-42758
BOOL g_bIsCheck = FALSE;
//+++END+++added by gb for DS-42758

//+++STRAT+++  added by gb for DS-41130 增加限时
FORBIDDENGLOBELDATA g_stForbiddenFlag;
//+++END+++  added by gb for DS-41130 增加限时

//+++START+++added by gb for DS-40254 网关上增加超时挂断功能
WORD g_wTalkingTimeOut = 0;
BOOL g_bEnableTimeOut = FALSE;
//+++END+++added by gb for DS-40254 网关上增加超时挂断功能
SIPADDRINFO g_sipAddrInfo[MAX_SIP_TRUNKS];
//通道号(4字节)|类型(4字节)|状态(4字节)|远端号码(16字节)|录音方向(1字节)|录音起始时间(10字节)|录音持续时间(5字节)|是否弹屏(1字节)\r\n
//e.g:0001|0003|0001|xxxxxxxxxxxx2082|0|14:25:16|10|0\r\n
char g_szChInfo[CHINFO_STR_MAX];	//存储通道信息
char g_szRecordFilePath[256];
char g_szRecordShFilePath[256];
char g_szShModuleFilePath[256];
GLOBALCALLCOUNT g_glbcallcnt;
int g_nPSTNChStart = -1;	//PSTN通道的起始端口，数字网关用
int g_nGatewayType = GATEWAY_TYPE_DIGIT;
int g_nClearCallcount = 0;

BOOL g_bUpdateModuleType = TRUE;

int g_nClearShCallCount = 0;
typedef map<string,PUSERINFO> UserInfoMap;
UserInfoMap g_mpUserInfo;

int g_nClearSipRegist = 0;

extern vector<SIPACCOUNT> g_vSipAccount;
extern vector<SIPACCOUNT> g_vSipRegOperate;

//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
pthread_mutex_t g_pstnOutLimitFileMutex = PTHREAD_MUTEX_INITIALIZER; //访问文件锁
//+++end+++ added by ykf for DS-49347

extern vector<PVos11KeyInfo> g_vSipVosRegOperate;

//+++START+++added by ykf for DS-51027	客户使用SBO要实现两个功能，1.改发号码 2017/01/09
#if defined(SMG3016) || defined(P1010)
//++start+++ add by fangbo for DS-51651, 2017-02-16
map<string, int> g_CallerIdCntMap;
pthread_mutex_t g_CallerIdCntMutex = PTHREAD_MUTEX_INITIALIZER;
//++end+++ add by fangbo for DS-51651, 2017-02-16
#endif

map<string, regInfoSetting> g_overClockingMap;  //主叫超频
pthread_mutex_t g_overClockingFileMutex = PTHREAD_MUTEX_INITIALIZER;

//+++end+++added by ykf for DS-51027	客户使用SBO要实现两个功能，1.改发号码 2017/01/09
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
extern vector<NUM_CONVER> g_vNumConver;
extern pthread_mutex_t g_numConverRecvMutex;
#endif
//+++END+++added by ykf for DS-54799 客户对sbo改号服务器的需求变更 2017/06/26

#if !defined(SBO2000_MO) && !defined(SBO2000_FR) && !defined(SR500)
void RecordCallInfoSh(PGWCH pgwCh, BOOL bShaihaoRes);
#endif

void RecordCallInfoSipStack503(int nCount);

extern int	g_nModuleType[MAX_MODULE_NUM];
extern int	g_nModuleState[MAX_MODULE_NUM];


extern int WriteCallTestInfo(char* info);
extern void update_sip_register_status();
extern PVos11KeyInfo GetPVos11KeyInfo(char *szUsername);
extern int PolicyServerQuery(PGWCH pgwCh,unsigned char ucCmd);
extern void ConnectPolicyServer(int i);
//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
extern BOOL g_bEnableCDR;
extern BOOL g_bCDRMode;
extern map<int, PCDRINFO> g_cdrInfo;
extern vector<string> g_cdrbuf;
extern BOOL g_bIsAddAreaCode;
extern BOOL g_Pstn2IPCallerAddCode;
extern BOOL g_Pstn2IPCalledAddCode;
extern BOOL g_AreaCodeWith0;
extern BOOL g_LocalCalledAddAreaCode;    //add by fangbo for DS-49079
extern int  hasHangupDir;				//add by zhahaobing for DS-57859
extern int  addIPv4Address;				//added by zhahaobing for DS-63031 2018-07-04
//+++START+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
extern BOOL g_bExistRedirectConfig;
extern BOOL g_bExistOriginalConfig;
//+++END+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10

//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21
extern char g_LocalSipIP[64];
extern int	g_nLocalPort;

int g_ndeleSelected = 0;				//added by gb for DS-42758

/* +++ start +++Add by gb problem:OS-6970 统计PCM 端口的状态错误原因*/
WORD g_nOldStatus[MAX_PCM_NUM];
E1ERRORCOUNTER g_stPcmErrorCounter[MAX_PCM_NUM];
/* +++ end +++Add by gb problem:OS-6970 统计PCM 端口的状态错误原因*/

inline void NextStat(int nLine, PGWCH pgwCh, int nNextStat);
int GetPcmByCh(int nCh);
int GetCpuUsage(char *path);
void SendSNMPTrap(int type, int index, int status);

extern map<string, PVos11KeyInfo> g_mpPVos11KeyInfo;
//+++STRAT+++  added by gb for DS-39720 增加禁呼功能
extern map<string,string> g_mpSipGroupForbiddenInfo;
SIPGROUPFORBIDDEN g_SipGroupForbiddenInfo;
FORBIDDENTIME g_ForbiddenTime[1000];
//+++END+++  added by gb for DS-39720 增加禁呼功能
CRITICAL_SECTION g_csConfigLock;
TRUNKGROUP g_sipGroup[MAX_SIP_GROUPS];
TRUNKGROUP g_pcmGroup[MAX_PCM_GROUPS];

PCMTRUNK   g_pcmTrunk[MAX_PCM_TRUNKS];					//added by ym for OS-5969 增加PCM中继 2015/1/7

PCMINFO g_pcmInfo[MAX_PCM_NUM];
GLOBALCALLCOUNT_PCM g_pcmCallCnt[MAX_PCM_NUM];
GLOBALCALLCOUNT_SIP g_sipCallCnt[MAX_SIP_GROUPS];
GLOBALCALLCOUNT_SIP3064 g_sipCallCnt3064[MAX_SIP_GROUPS];
int g_nSipCallCntNum = 0;

ISUP_PARAM g_isupParam;
TUP_PARAM g_tupParam;
ISDN_PARAM g_isdnParam;
EM_PARAM g_emParam;
NumberList g_CallerWhiteList[MAX_LIST_NUM];
NumberList g_CalleeWhiteList[MAX_LIST_NUM];
NumberList g_CallerBlackList[MAX_LIST_NUM];
NumberList g_CalleeBlackList[MAX_LIST_NUM];
NumberPool g_CallerNumberList[MAX_POOL_NUM];
SNMPInfo g_SNMPInfo;
OriginalCallerPool g_OriginalCallerInfo;
CallerPool g_CallerInfo_Tel2IP;
CallerPool g_CallerInfo_IP2Tel;
int g_PcmgroupOrNot;//DS-58588,客户要把主叫号码变换中的PCM中继改成组
RedirectingNumberPool g_RedirectingNumberInfo;
PSTNCallFWDingInfo    g_PSTNCallFWDingInfo;
FILTER_RULE g_FilterRule;
ROUTE_FILTER g_FilterIP2TEL;
ROUTE_FILTER g_FilterTEL2IP;
ROUTE_FILTER g_FilterIP2IP;
int g_nMaxDGTCh = 0;
int g_nCurUsedDGTCh = 0;
const int g_nRegTimeInterval = 15;

#if (defined(SBC_500)||defined(SBC_1000)) ||defined(SBC60) && !defined(SMG3064_FR) 
//+++START+++added by ym for DS-36415 数字网关实时修改E1侧呼入的呼叫的被叫号码 2015/3/20
extern BOOL   g_bEnableCvr;								//是否开启号码转换
//+++END+++added by ym for DS-36415 数字网关实时修改E1侧呼入的呼叫的被叫号码 2015/3/20
#endif

extern int g_aReason[SIP_REASON_MAX];
extern int g_aSIPReason[SIP_REASON_MAX];

extern int g_nListenChg;
extern int g_nListenCh;
extern char g_szListenAddr[32];
extern BOOL g_bIsPstnCallOutTest;
extern struct timeval g_timePstnCallOutTest;//PSTN外呼测试超时关闭接收DT  
extern BOOL g_bResetPcmLinkStatus;
char g_szAreaCode[64];
int g_nSetAreaCode;
int g_nFiledCalledAddPreFixEnable;
int g_nEnableAreaCodePriority = 0; 	//add by fangbo for DS-51830, 2017-02-15
//+++START+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码
int g_nSetBlackAreaCode;
//+++END+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码

/*++start++ add by fangbo for DS-51197 2016-01-04 */
int g_nSetBlackAllAreaCode;
int g_nCallerOrCalled;    
int g_nLimitAreaCodeCount;
char g_szLimitAreaCodeArray[128][256];
/*++end++ add by fangbo for DS-51197 2016-01-04 */

//+++START+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16
CallMonitorCondition g_callMonitorConditons;//监控条件
CallMonitorCondition g_RmtCallMonitorConditons;//监控条件
bool UpdateCallMonitor(int nIndex, int i, int nChStatus);
bool UpdateRmtCallMonitor(int i, int nChStatus);
bool UpdateRmtFrCallMonitor(int* nCPcm, int* nCTs, char* szCallInfo);
extern SOCKET g_skSendData; //绑定网口IP地址
//+++END+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16

//+++START+++added by ym for DS-38309 SBO支持监听功能 2016/01/13
bool UpdateSboCallMonitor(int nIndex, PGWCH pgwCh);
//+++END+++added by ym for DS-38309 SBO支持监听功能 2016/01/13

void UpdateIntrusionDetectInfo(ULONG ul_addr, UCHAR ucType, ULONG ulValue, UCHAR ucFlag);

//+++start+++ added by ym for 集中管理 2015/11/11
CHSTATECOUNT g_ChStateCount_total;
CHSTATECOUNT g_ChStateCount_pcm[MAX_PCM_NUM];
SIPCOUNT g_ChStateCount_siptrunk[MAX_SIP_TRUNKS];
inline void CountChState(int nState, int nPcm);
inline void CountSIPTrunk(int nCh, int nState);
extern int g_nMaxCallOut;
//+++end+++ added by ym for 集中管理 2015/11/11

//+++START+++added by ym for DS-42042  ims外呼测试中加类似SsmSipMsgSetHeader功能，方便调试。 2015/12/21
InviteHeadField g_ipCallOutTestInviteField[IP_CALL_OUT_INVITE_FIELD_NUM];
//+++END+++added by ym for DS-42042  ims外呼测试中加类似SsmSipMsgSetHeader功能，方便调试。 2015/12/21

static BOOL g_bFirstTime = TRUE;
WORD g_wLine;
WORD g_wHighOrder;
WORD g_wLowOrder[63];


extern int g_nCDRType;
extern BOOL g_bEnableRec;	//总开关
extern int  g_RecMode;	//0: 在振铃时就开启录音 1:在通话时再开启录音
extern unsigned int g_unMinRecTime;
extern DWORD g_dwSerial;
extern CHAR g_szToken[16];	//记录注册设备时回复的token，后续命令需要
extern int g_RecState;
extern int g_RTPTrPort;	//0: 网口1转发 1:网口2转发
extern int g_nDeviceModel;

int g_nSBCMaxChNum = 0;	//sbc同时工作授权数，从加密文件读取

int GetSysRuntime();
int GetCpuTemperature(const char *fileName);
int GetMemoryUsage(const char *fileName);
void EMChStateChange(int nCh,int nDriverState);

IntrusionDetect g_IntrusionDetect[MAX_SIP_REMOTE_SIZE] = {0};//侵入检测
IntrusionDetect g_IntrusionDetectOld[MAX_SIP_REMOTE_SIZE] = {0};//侵入检测
int g_IntrusionDetectPos = 0;

UCHAR g_ucRemoteMac[6] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

int g_nSr500MaxChNum = 0;	//sr500同时工作授权数，从加密文件读取

int g_nIPtoIPMaxChNum = -1;
int g_nAuthMaxPCMNum = -1;
WORD g_wSipAccountStatus[MAX_EM_CH];
WORD g_wCorStatus[MAX_EM_CH];
extern map<int, string> g_mpCallerResIpToTelInfo;   //主叫号码变换保留池

//+++start +++ SBO500的主叫号码池，added zhahaobing for DS-63197,2018-07-09
extern PPOOLLIST g_CallerInfo_IP2IP_list;//SBO500的主叫号码池，added zhahaobing for DS-63197,2018-07-09
extern DWORD dwIP2IPRangeCount;//号码组数量,对应配置文件的CallerNum
extern DWORD dwIP2IPRealCount[128];//每组实际读取到的号码总数
extern int nIsModifyCallerpool;
extern char *findPOOLLIST(POOLLIST *pHead,int index,int group);
extern int operateResource(PPOOLLIST *pHead,int index,int group,int flag);
extern int maxResourceCallerid(PPOOLLIST *pHead,int* group,char *data);
//+++end+++ SBO500的主叫号码池，added zhahaobing for DS-63197,2018-07-09

char g_szChState[50];

const char* g_CntType[CNT_MAX] = 
{
	"CNT_TotalCall",
	"CNT_Success",
	"CNT_Busy",
	"CNT_NoAnswer",
	"CNT_CallFwd",
	"CNT_RouteFailed",
	"CNT_NoResource",
	"CNT_DialFailed",
	"CNT_RelCall",
	"CNT_EmpNum",
	"CNT_Reject",
	"CNT_Normal",
	"CNT_NorStit",
	"CNT_Unknown",
	"CNT_ShaiHao",
}; 
const char* g_szEnumState[GWS_IN_OUT_MAX] = 
{
	"GWS_IN_CALL_IN",
	"GWS_IN_WAIT_OUT_CALL",
	"GWS_IN_SEND_RING",
	"GWS_IN_WAIT_OUT_CONNECT",
	"GWS_IN_SEND_PICKUP",
	"GWS_IN_CONNECTED",
	"GWS_CALL_FINISHED",
	"GWS_CALL_CLEAR",
	"GWS_OUT_MAKE_CALL",
	"GWS_OUT_WAIT_CALL_RESULT",
	"GWS_OUT_WAIT_CONNECT",
	"GWS_OUT_CONNECTED",
	"GWS_IDLE",
	"GWS_OUT_CALLFLASH",
	"GWS_OUT_FLASH_RESULT_STEP1",
	"GWS_OUT_FLASH_RESULT_STEP2",
	"GWS_FXS_WAIT_HANGUP",
	"GWS_FXO_PICKUP_HANGUP",
	"GWS_UNUSABLE",
	"GWS_WAIT_TO_TRANSFER",
	"GWS_WAIT_TO_SETUPIPCH",
	"GWS_HOLD_ON",
	"GWS_TEMP_FOR_FLASH",
	"GWS_IP_CALLIN_HOLD",
	"GWS_WAIT_TO_FLASH",
	"GWS_FLASH_TO_NOANSWER_FWD",
	"GWS_IN_WAIT_OUT_RESOURCE",
	"GWS_WAIT_TO_IDLE",
	"GWS_IN_WAIT_MAKE_CALL",
	"GWS_IN_WAIT_NUM_CONVERSTION",
	"GWS_OUT_REAL_MAKE_CALL",
	"GWS_OUT_WAIT_RADIUS_AUTH",
	"GWS_IN_WAIT_RADIUS_AUTH",
	"GWS_OUT_START_SHAIHAO",
	"GWS_OUT_WAIT_SHAIHAO",
	"GWS_OUT_PAUSE_SHAIHAO",
	"GWS_OUT_END_SHAIHAO",
	"GWS_IN_WAIT_HTTPPOST_SERVER", //added zhb for DS-57810
	"GWS_IN_WAIT_SEND_PICKUP",
	"GWS_OUT_WAIT_HANGUP",
	"GWS_OUT_WAIT_POLICY",
	"GWS_OUT_WAIT_REGISTER",
	"GWS_OUT_WAIT_REDIAL",
	"GWS_WAIT_STOP_REDIAL"
};
const char* g_szEnumFinRsn[FIN_RSN_MAX] = 
{
	"FIN_RSN_STATE_IDLE",
	"FIN_RSN_STATE_PENDING",
	"FIN_RSN_ROUTE_FAILED",
	"FIN_RSN_BINDCH_FAILED",
	"FIN_RSN_MATCH_DIALDIGIT_FAILED",
	"FIN_RSN_FIND_PORT_BY_NAME_FAILED",
	"FIN_RSN_FIND_PORT_FROM_GROUP_FAILED",
	"FIN_RSN_CALL_TRANSFER",
	"FIN_RSN_DNT_DISTRUBT",
	"FIN_RSN_STATE_BUSY",
	"FIN_RSN_DIAL_FAILED",
	"FIN_RSN_NO_IDLE_CH",
	"FIN_RSN_NO_ANSWER_TRANSFER",
	"FIN_RSN_UNCONDITION_TRANSFER",
	"FIN_RSN_BUSY_TRANSFER",
	"FIN_RSN_BINDCH_FIN",
	"FIN_RSN_SETKB_FAILED",
	"FIN_RSN_CALLER_CANCELED",
	"FIN_RSN_SIPTRUNK_NORESOURCE",
	"FIN_RSN_DIGIT_UNAVAILABLE_CH",
	"FIN_RSN_RADIUS_AUTH_FAILED",
	"FIN_RSN_OVERCLOCKING",     // added by ykf for DS-49347 限制同一被叫号码外呼次数
	"FIN_RSN_PSTN_CALLEROUT_LIMIT",     // added by fangbo for DS-51651 限制同一主叫号码外呼次数
	"FIN_RSN_WAIT_PRACK_TIMEOUT",
	"FIN_RSN_MGCF_TRUNK_NO_ANS"   // added by ykf for DS-54799 客户对SBO改号功能新需求
};
extern int ReadHEXConfigToINT(char* szSectionName,char* szSubKey,char* szDefaultValue,char* szConfigFile);
extern int GetPcmNo(int nCh);
extern int WriteRunInfo(char *filename,char* info,int flag);
extern int CtiGetRTPLostPacket(u64 *pau64RTPData);
extern void ISUPBlockSendOption(int nPcm, int nTs, int nBlockType);

extern char g_szCatchNumber[256]; //rtp抓包号码，发现此号码进入通话（模糊匹配），则抓取相应的ip通道的rtp。
extern BOOL g_bSetCatchNumber;

//added by zhahaobing for DS-57810 2017.11.08 客户业务系统要控制呼叫
extern int g_nIsSetCallCtl;
extern int g_nIsCallCtlAlive;//客户业务系统是否活着
extern int g_nIsAllowRoute;//http请求超时，是否继续路由
extern char g_szcallCtlURL[4096];//客户业务系统的服务器地址
extern int g_ngwSerialNum;//网关id,序列号
extern char g_szcallCtlEncrypt[128];//呼叫控制服务器加密字符串
extern pthread_mutex_t mutexCDRbuf;
extern pthread_mutex_t mutexPostEndCDR;
extern vector<string> g_strcallCtlCDRbuf;//通话结束后保存的话单
extern vector<int> g_ncallCtlPGWCH;//通话开始前需要请求业务系统的PGWCH

/**
 * 用于PSTN呼转号码表中原被叫号码的匹配
 *
 **/
BOOL MatchOriginalCalled(char *srcStr, int srcLen, char *desStr, int desLen)
{
	//简单的三种匹配的可能 eg.  *11, 11*22, 22*    (其实 只有*号也是一种情况)
	char *pstr = NULL;

	pstr = strchr(desStr, '*');
	if (NULL == pstr)   //原被叫号码中没有* 
	{
		if(strcmp(srcStr, desStr) == 0)
			return TRUE;
		else
			return FALSE;     //
	}

	if (strcmp(desStr, "*") == 0)   //只有*
		return true;

	int i, j;
	if (desStr[0] == '*')   //1. 开头就是*号, 说明是匹配后面的
	{
		for (i = desLen-1, j = srcLen-1; desStr[i] != '*'; i--,j--)
		{
			if (desStr[i] == srcStr[j])
				continue;
			else
				return FALSE;    //返回FALSE 不匹配
		}
	}
	else if (desStr[desLen-1] == '*')     //2. 字符串最后一个字符是*号
	{
		for (i = 0, j = 0; desStr[i] != '*'; i++, j++)
		{
			if (desStr[i] == srcStr[j])
				continue;
			else
				return FALSE;    //返回FALSE 不匹配
		}
	}
	else                              //3. 字符串中间有*号
	{
		//I. 先从开头匹配
		for (i = 0, j = 0; desStr[i] != '*'; i++, j++)
		{
			if (desStr[i] == srcStr[j])
				continue;
			else
				return FALSE;    //返回FALSE 不匹配
		}

		//II. 接着从后匹配
		for (i = desLen-1, j = srcLen-1; desStr[i] != '*'; i--,j--)
		{
			if (desStr[i] == srcStr[j])
				continue;
			else
				return FALSE;    //返回FALSE 不匹配
		}
	}

	return TRUE;
}

/**
 *  字符串分割函数
 * inData    :    输入的字符串
 * outData   :    输出的字符串数组
 * return    :    返回数组元素的个数
 */
int Mystrtok(char *inData, char (*outData)[MAX_DATA_LEN])
{
    int arN = 0;    
	char *pdata = NULL;
	char *p = NULL;
	char* pSafe=NULL;

	p = inData;
	pdata = strtok_r(p, ",", &pSafe);
	while(pdata) 
	{    
		strncpy(outData[arN], pdata, MAX_DATA_LEN);  
		arN++;       
		pdata = strtok_r(NULL, ",", &pSafe); 
	}
	
	return arN;
}


VOID SMGRec_htonl(PUCHAR pucCmd, int nType)
{
	INVITE_CMD *pinvite_cmd;
	INVITE_ACK_CMD *pinvite_ackcmd;
	HEARTBEAT_CMD *pheartbeat_cmd;
	HEARTBEAT_ACK_CMD  *pheartbeat_ackcmd;
	NEWCALL_CMD *pnewcall_cmd;
	NEWCALL_ACK_CMD* pnewcall_ackcmd;
	ENDCALL_CMD* pendcall_cmd;
	ENDCALL_ACK_CMD* pendcall_ackcmd;

	switch (nType)
	{
	case ID_GS_INVITE:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwDevType;
			DWORD dwSerial;
			DWORD dwChNumber;
			CHAR szUserName[64];
			CHAR szPassword[16];
		*/
		pinvite_cmd = (INVITE_CMD *)pucCmd;
		pinvite_cmd->CmdId = Tranverse32(pinvite_cmd->CmdId);
		pinvite_cmd->CSeq = Tranverse32(pinvite_cmd->CSeq);
		pinvite_cmd->dwDevType = Tranverse32(pinvite_cmd->dwDevType);
		pinvite_cmd->dwSerial = Tranverse32(pinvite_cmd->dwSerial);
		pinvite_cmd->dwChNumber = Tranverse32(pinvite_cmd->dwChNumber);

		break;
	case ID_SG_INVITE_ACK:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwDevType;
			DWORD dwSerial;
			DWORD dwResult;
			DWORD dwRcvAddr;
			DWORD dwRcvPort;
			CHAR szToken[16];
			DWORD dwExpires;
		*/
		pinvite_ackcmd = (INVITE_ACK_CMD *)pucCmd;
		pinvite_ackcmd->CmdId = Tranverse32(pinvite_ackcmd->CmdId);
		pinvite_ackcmd->CSeq = Tranverse32(pinvite_ackcmd->CSeq);
		pinvite_ackcmd->dwDevType = Tranverse32(pinvite_ackcmd->dwDevType);
		pinvite_ackcmd->dwSerial = Tranverse32(pinvite_ackcmd->dwSerial);
		pinvite_ackcmd->dwResult = Tranverse32(pinvite_ackcmd->dwResult);
		pinvite_ackcmd->dwRcvAddr = Tranverse32(pinvite_ackcmd->dwRcvAddr);
		pinvite_ackcmd->dwRcvPort = Tranverse32(pinvite_ackcmd->dwRcvPort);
		pinvite_ackcmd->dwExpires = Tranverse32(pinvite_ackcmd->dwExpires);

		break;
	case ID_GS_HEARTBEAT:
		/*
			DWORD CmdId;
			DWORD CSeq;
			CHAR szToken[16];
			DWORD dwSerial;
		*/
		pheartbeat_cmd = (HEARTBEAT_CMD *)pucCmd;
		pheartbeat_cmd->CmdId = Tranverse32(pheartbeat_cmd->CmdId);
		pheartbeat_cmd->CSeq = Tranverse32(pheartbeat_cmd->CSeq);
		pheartbeat_cmd->dwSerial = Tranverse32(pheartbeat_cmd->dwSerial);

		break;
	case ID_SG_HEARTBEAT_ACK:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwSerial;
			DWORD dwExpires;
		*/
		pheartbeat_ackcmd = (HEARTBEAT_ACK_CMD*)pucCmd;
		pheartbeat_ackcmd->CmdId = Tranverse32(pheartbeat_ackcmd->CmdId);
		pheartbeat_ackcmd->CSeq = Tranverse32(pheartbeat_ackcmd->CSeq);
		pheartbeat_ackcmd->dwSerial = Tranverse32(pheartbeat_ackcmd->dwSerial);
		pheartbeat_ackcmd->dwExpires = Tranverse32(pheartbeat_ackcmd->dwExpires);

		break;
	case ID_GS_NEWCALL:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwSerial;
			CHAR szToken[16];
			DWORD dwSipCh;
			DWORD dwCallDir;
			CHAR szSIPTrunk[64];
			CHAR szCallerID[32];
			CHAR szCalleeID[32];
			CHAR szOrgCalleeID[32];
			CHAR szRedirectID[32];
			DWORD dwPayloadValue;
			DWORD dwPayloadDetail;		
		*/
		pnewcall_cmd = (NEWCALL_CMD *)pucCmd;
		pnewcall_cmd->CmdId = Tranverse32(pnewcall_cmd->CmdId);
		pnewcall_cmd->CSeq = Tranverse32(pnewcall_cmd->CSeq);
		pnewcall_cmd->dwSerial = Tranverse32(pnewcall_cmd->dwSerial);
		pnewcall_cmd->dwSipCh = Tranverse32(pnewcall_cmd->dwSipCh);
		pnewcall_cmd->dwCallDir = Tranverse32(pnewcall_cmd->dwCallDir);
		pnewcall_cmd->dwPayloadValue = Tranverse32(pnewcall_cmd->dwPayloadValue);
		pnewcall_cmd->dwPayloadDetail = Tranverse32(pnewcall_cmd->dwPayloadDetail);
		break;
	case ID_SG_NEWCALL_ACK:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwSerial;
			DWORD dwResult;
		*/
		pnewcall_ackcmd = (NEWCALL_ACK_CMD *)pucCmd;
		pnewcall_ackcmd->CmdId = Tranverse32(pnewcall_ackcmd->CmdId);
		pnewcall_ackcmd->CSeq = Tranverse32(pnewcall_ackcmd->CSeq);
		pnewcall_ackcmd->dwSerial = Tranverse32(pnewcall_ackcmd->dwSerial);
		pnewcall_ackcmd->dwResult = Tranverse32(pnewcall_ackcmd->dwResult);

		break;
	case ID_GS_ENDCALL:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwSerial;
			CHAR szToken[16];
			DWORD dwSipCh;
			DWORD dwPayloadValue;
			BOOL bTalked;
			DWORD ullTalkTime;  
			unsigned int unMinRecTime;
			
		*/
		pendcall_cmd = (ENDCALL_CMD *)pucCmd;
		pendcall_cmd->CmdId = Tranverse32(pendcall_cmd->CmdId); 
		pendcall_cmd->CSeq = Tranverse32(pendcall_cmd->CSeq);
		pendcall_cmd->dwSerial = Tranverse32(pendcall_cmd->dwSerial);
		pendcall_cmd->dwSipCh = Tranverse32(pendcall_cmd->dwSipCh);
		pendcall_cmd->dwPayloadValue = Tranverse32(pendcall_cmd->dwPayloadValue);
		pendcall_cmd->bTalked = Tranverse32(pendcall_cmd->bTalked);
		pendcall_cmd->ullTalkTime = Tranverse32(pendcall_cmd->ullTalkTime);
		pendcall_cmd->unMinRecTime = Tranverse32(pendcall_cmd->unMinRecTime);

		break;
	case ID_SG_ENDCALL_ACK:
		/*
			DWORD CmdId;
			DWORD CSeq;
			DWORD dwSerial;
		*/
		pendcall_ackcmd = (ENDCALL_ACK_CMD*)pucCmd;
		pendcall_ackcmd->CmdId = Tranverse32(pendcall_ackcmd->CmdId);
		pendcall_ackcmd->CSeq = Tranverse32(pendcall_ackcmd->CSeq);
		pendcall_ackcmd->dwSerial = Tranverse32(pendcall_ackcmd->dwSerial);

		break;
	default:
		
		break;
	}

	return;
} 

//+++start+++ added by lqf 根据号码变换前被叫号码前缀判断是发送180还是183
BOOL NeedSend180byCalledIdPrefix(char* pszCalledId, char *pszSend180Prefix, BOOL bSendSipMsg183)
{
	char szSend180Prefix[256] = {0};
    char *prefix; 
	char* pSafe=NULL;
	if (pszCalledId == NULL || strlen(pszSend180Prefix) == 0 || bSendSipMsg183 == FALSE)
	{
		return FALSE;
	}

	strncpy(szSend180Prefix, pszSend180Prefix, 256);

    prefix = strtok_r(szSend180Prefix, ":", &pSafe);  
    while(prefix != NULL)
	{  
		if (!strncmp(prefix, pszCalledId, strlen(prefix)))
		{
			return TRUE;
		}

        prefix = strtok_r(NULL, ":", &pSafe);  
    }
	
	return FALSE;
}
//+++end+++ added by lqf 根据号码变换前被叫号码前缀判断是发送180还是183

inline void CalcCallCnt(int nLine,int nLineSide,int nType,int nCh)
{
	char szLineType[256] = {0};
	char remote_addr_fromiplayer[256] = {0};
	int nStartAppCh = -1;
	int nEndAppCh = -1;
	int nSSxMode;
	int nUseTS16;
	int nPcmIndex = -1;
	int nOutPreState = -1;	//Out通道的上一个状态！
	int nOutState = -1;	//Out通道的当前状态！
	PGLOBALCALLCOUNT_ITEM pCallCnt;
	int nTdmCh = -1;
	PGWCH pgwCh = GetGwCh(nCh);
	PGWCH pgwBindCh;
	PGWCH pgwSipOutCh = NULL;
	DWORD dwTime;
	//+++ start+++ added by gb for DS-42218
	PGWCH pgwChTmp;
	int nLoop = 0;
	//+++ end +++ added by gb for DS-42218
	BOOL bMatched = FALSE;
	if (pgwCh == NULL)
	{
		return;
	}

	if(getInviteAddrFromIpLayer(nCh) != NULL)
	{
		strcpy(remote_addr_fromiplayer,(char *)getInviteAddrFromIpLayer(nCh));
	}
	else if(getInviteAddrFromIpLayer(pgwCh->nBindCh) != NULL)
	{
		strcpy(remote_addr_fromiplayer,(char *)getInviteAddrFromIpLayer(pgwCh->nBindCh));
	}

#if defined(SBC_500)|| defined(SBC_1000) ||defined(SBC60)

	//统计到SIP变量里
	if(pgwCh->nCallDir == CALL_IN)
	{
		pgwChTmp=pgwCh;
		pgwSipOutCh = pgwBindCh = GetGwCh(pgwCh->nBindCh);
	}
	else
	{
		pgwSipOutCh = pgwBindCh = pgwCh;
		pgwChTmp = GetGwCh(pgwCh->nBindCh);
	}

	if (pgwChTmp != NULL && pgwBindCh != NULL)
	{
		//当前通道是呼入通道
		if (pgwChTmp->nInSIPTrunkIndex >= 0 && pgwChTmp->nInSIPTrunkIndex < MAX_SIP_GROUPS) //IP呼入
		{			
			for (nLoop = 0; nLoop<g_nSipCallCntNum; nLoop++)
			{
				if(!g_globalrule.nCallCountByInviteAddr)
				{
					if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwChTmp->nInSIPTrunkIndex].szRemoteAddr))
					{
						bMatched = TRUE;
					}
					else
					{
						bMatched = FALSE;
					}
				}
				else
				{
					if (strlen(remote_addr_fromiplayer) > 0 && !strcmp(g_sipCallCnt[nLoop].szRemoteAddr, remote_addr_fromiplayer))
					{
						bMatched = TRUE;
					}
					else
					{
						bMatched = FALSE;
					}
				}

				//更新呼入中继统计
				if(bMatched)
				{
					g_sipCallCnt[nLoop].unTotalCallOut++;
					if (pgwBindCh->nPreState == GWS_OUT_CONNECTED
						|| pgwBindCh->nPreState == GWS_OUT_WAIT_CONNECT
						|| pgwBindCh->nState == GWS_OUT_CONNECTED
						|| pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
						|| nType == CNT_Busy
						|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
					{
						g_sipCallCnt[nLoop].unSuccessCallOut++;

						if ( pgwBindCh->nPreState == GWS_OUT_CONNECTED || pgwBindCh->nState == GWS_OUT_CONNECTED)
						{
							g_sipCallCnt[nLoop].unSuccessCallOut2++;
						}
					}
				}

				//更新呼出中继统计
				if(bMatched)
				{
					g_sipCallCnt[nLoop].unTotalCallIn++;
					if (pgwBindCh->nPreState == GWS_OUT_CONNECTED
						|| pgwBindCh->nPreState == GWS_OUT_WAIT_CONNECT
						|| pgwBindCh->nState == GWS_OUT_CONNECTED
						|| pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
						|| nType == CNT_Busy
						|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
					{
						g_sipCallCnt[nLoop].unSuccessCallIn++;

						if ( pgwBindCh->nPreState == GWS_OUT_CONNECTED || pgwBindCh->nState == GWS_OUT_CONNECTED)
						{
							g_sipCallCnt[nLoop].unSuccessCallIn2++;
						}
					}
				}

			}
		}
	}

	
	pCallCnt = &g_glbcallcnt.tel2ip_cnt;
	strcpy(szLineType, "TEL2IP");
	if (pgwCh != NULL)
		pgwCh->nFinalRsn = nType;
#else
	if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL && pgwBindCh->nChType == CTI_SIP_CH && pgwCh->nChType == CTI_SIP_CH) 
	{//2060l 等数字网关同时支持sbc的部分功能
		//统计到SIP变量里
		if(pgwCh->nCallDir == CALL_IN)
		{
			pgwChTmp=pgwCh;
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
		}
		else
		{
			pgwBindCh=pgwCh;
			pgwChTmp = GetGwCh(pgwCh->nBindCh);
		}

		if (pgwChTmp != NULL && pgwBindCh != NULL)
		{
			//当前通道是呼入通道
			if (pgwChTmp->nInSIPTrunkIndex >= 0 && pgwChTmp->nInSIPTrunkIndex < MAX_SIP_GROUPS) //IP呼入
			{
				for (nLoop = 0; nLoop<g_nSipCallCntNum; nLoop++)
				{
					//更新呼入中继统计
					if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwChTmp->nInSIPTrunkIndex].szRemoteAddr))
					{
						g_sipCallCnt[nLoop].unTotalCallOut++;
						if (pgwBindCh->nPreState == GWS_OUT_CONNECTED
							|| pgwBindCh->nPreState == GWS_OUT_WAIT_CONNECT
							|| pgwBindCh->nState == GWS_OUT_CONNECTED
							|| pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
							|| nType == CNT_Busy
							|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
						{
							g_sipCallCnt[nLoop].unSuccessCallOut++;

							if ( pgwBindCh->nPreState == GWS_OUT_CONNECTED || pgwBindCh->nState == GWS_OUT_CONNECTED)
							{
								g_sipCallCnt[nLoop].unSuccessCallOut2++;
							}
						}
					}

					//更新呼出中继统计
					if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr))
					{
						g_sipCallCnt[nLoop].unTotalCallIn++;
						if (pgwBindCh->nPreState == GWS_OUT_CONNECTED
							|| pgwBindCh->nPreState == GWS_OUT_WAIT_CONNECT
							|| pgwBindCh->nState == GWS_OUT_CONNECTED
							|| pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
							|| nType == CNT_Busy
							|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
						{
							g_sipCallCnt[nLoop].unSuccessCallIn++;

							if ( pgwBindCh->nPreState == GWS_OUT_CONNECTED || pgwBindCh->nState == GWS_OUT_CONNECTED)
							{
								g_sipCallCnt[nLoop].unSuccessCallIn2++;
							}
						}
					}

				}
			}
		}


		pCallCnt = &g_glbcallcnt.ip2ip_cnt;
		strcpy(szLineType, "IP2IP");
		if (pgwCh != NULL)
			pgwCh->nFinalRsn = nType;
	}
	else
	{//正常数字网关流程
		pgwCh->nFinalRsn = nType;
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			pgwBindCh->nFinalRsn = nType;

		if(pgwCh->nChType == CTI_SIP_CH)
		{
			nTdmCh = pgwCh->nBindCh;
			
			if (nLineSide == LINE_TYPE_TDM)	//PSTN->IP,IP is out
			{
				nOutPreState = pgwCh->nPreState;
				nOutState = pgwCh->nState;
			pgwSipOutCh = pgwCh;
			}
			else if (nLineSide == LINE_TYPE_IP) //IP->PSTN,PSTN is out
			{
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
				if (pgwBindCh != NULL)
				{
					nOutPreState = pgwBindCh->nPreState;
					nOutState = pgwBindCh->nState;
				}
			}
		}
		else
		{
			nTdmCh = nCh;

			if (nLineSide == LINE_TYPE_TDM)	//PSTN->IP,IP is out
			{
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
				if (pgwBindCh != NULL)
				{
					nOutPreState = pgwBindCh->nPreState;
					nOutState = pgwBindCh->nState;
				}
			pgwSipOutCh = pgwBindCh;
			}
			else if (nLineSide == LINE_TYPE_IP) //IP->PSTN,PSTN is out
			{
				nOutPreState = pgwCh->nPreState;
				nOutState = pgwCh->nState;
			}
		}
		if(nTdmCh > 0)
		{
			for (int i=0;i<g_nMaxPcmNum;i++)
			{
				CtiGetPcmInfoEx(i,&nSSxMode,&nUseTS16,&nStartAppCh,&nEndAppCh);
				if (nTdmCh >= nStartAppCh && nTdmCh <= nEndAppCh)
				{
					nPcmIndex = i;
					break;
				}
			}
			if (nPcmIndex < 0)
			{
				LogWrite(LOG_INFO,"ch %d not pcmindex line %d",nTdmCh, __LINE__);
				return;
			}

			if (nLineSide == LINE_TYPE_TDM)	//pstn->ip
			{
				g_pcmCallCnt[nPcmIndex].unTotalCallIn++;
				if (nOutPreState == GWS_OUT_CONNECTED 
					|| nOutPreState == GWS_OUT_WAIT_CONNECT
					|| nOutState == GWS_OUT_CONNECTED
					|| nOutState == GWS_OUT_WAIT_CONNECT
					|| nType == CNT_Busy
					|| nType == CNT_NoAnswer)	//ip侧的上个状态为通话，回铃，或者收到对方的用户忙，无应答信令
				{
					//+++START+++added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
					if (nOutPreState == GWS_OUT_CONNECTED || nOutState == GWS_OUT_CONNECTED)
					{
						g_pcmCallCnt[nPcmIndex].unSuccessCallIn2++;
					}
					//+++ END+++ added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
					g_pcmCallCnt[nPcmIndex].unSuccessCallIn++;
				}	
			}
			else if (nLineSide == LINE_TYPE_IP)	//ip->pstn
			{
				g_pcmCallCnt[nPcmIndex].unTotalCallOut++;
				if (nOutPreState == GWS_OUT_CONNECTED
					|| nOutPreState == GWS_OUT_WAIT_CONNECT
					|| nOutPreState == GWS_OUT_PAUSE_SHAIHAO
					|| nOutPreState == GWS_OUT_END_SHAIHAO
					|| nOutState == GWS_OUT_CONNECTED
					|| nOutState == GWS_OUT_WAIT_CONNECT
					|| nOutState == GWS_OUT_PAUSE_SHAIHAO
					|| nOutState == GWS_OUT_END_SHAIHAO
					|| nType == CNT_Busy
					|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
				{
					g_pcmCallCnt[nPcmIndex].unSuccessCallOut++;
					//+++START+++added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
					if (nOutPreState == GWS_OUT_CONNECTED || nOutState == GWS_OUT_CONNECTED)
					{
						g_pcmCallCnt[nPcmIndex].unSuccessCallOut2++;
					}
					//+++ END+++ added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
				}
			}	
		}

		//统计到SIP变量里，和上面做法类似
		//+++ start+++ added by gb for DS-42218
		pgwChTmp = GetGwCh(nCh);
		if (pgwChTmp != NULL)
		{
			if (nLineSide == LINE_TYPE_IP && pgwChTmp->nInSIPTrunkIndex >= 0 && pgwChTmp->nInSIPTrunkIndex < MAX_SIP_GROUPS) //IP->PSTN
			{
				for (nLoop = 0; nLoop<g_nSipCallCntNum; nLoop++)
				{
					if(!g_globalrule.nCallCountByInviteAddr)
					{
						if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwChTmp->nInSIPTrunkIndex].szRemoteAddr))
						{
							bMatched = TRUE;
						}
						else
						{
							bMatched = FALSE;
						}
					}
					else
					{
						if (strlen(remote_addr_fromiplayer) > 0 && !strcmp(g_sipCallCnt[nLoop].szRemoteAddr, remote_addr_fromiplayer))
						{
							bMatched = TRUE;
						}
						else
						{
							bMatched = FALSE;
						}
					}
					
					if(bMatched)
					{
						g_sipCallCnt[nLoop].unTotalCallOut++;
						if (nOutPreState == GWS_OUT_CONNECTED
							|| nOutPreState == GWS_OUT_WAIT_CONNECT
							|| nOutPreState == GWS_OUT_PAUSE_SHAIHAO
							|| nOutPreState == GWS_OUT_END_SHAIHAO
							|| nOutState == GWS_OUT_CONNECTED
							|| nOutState == GWS_OUT_WAIT_CONNECT
							|| nOutState == GWS_OUT_PAUSE_SHAIHAO
							|| nOutState == GWS_OUT_END_SHAIHAO
							|| nType == CNT_Busy
							|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
						{
							g_sipCallCnt[nLoop].unSuccessCallOut++;

							if (nOutPreState == GWS_OUT_CONNECTED || nOutState == GWS_OUT_CONNECTED)
							{
								g_sipCallCnt[nLoop].unSuccessCallOut2++;
							}
						}
						break;
					}
				}
			}
			else if (nLineSide == LINE_TYPE_TDM && pgwChTmp->nRemoteId >= 0 && pgwChTmp->nRemoteId < MAX_SIP_GROUPS) //PSTN->IP
			{
				for (nLoop = 0; nLoop<g_nSipCallCntNum; nLoop++)
				{
					if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwChTmp->nRemoteId].szRemoteAddr))
					{
						g_sipCallCnt[nLoop].unTotalCallIn++;
						if (nOutPreState == GWS_OUT_CONNECTED 
							|| nOutPreState == GWS_OUT_WAIT_CONNECT
							|| nOutState == GWS_OUT_CONNECTED
							|| nOutState == GWS_OUT_WAIT_CONNECT
							|| nType == CNT_Busy
							|| nType == CNT_NoAnswer)	//ip侧的上个状态为通话，回铃，或者收到对方的用户忙信令
						{
							g_sipCallCnt[nLoop].unSuccessCallIn++;

							if (nOutPreState == GWS_OUT_CONNECTED || nOutState == GWS_OUT_CONNECTED)
							{
								g_sipCallCnt[nLoop].unSuccessCallIn2++;
							}
						}
						break;
					}
				}
			}
		}
		//+++ end+++ added by gb for DS-42218

		if(nLineSide == LINE_TYPE_IP)
		{
			pCallCnt = &g_glbcallcnt.ip2tel_cnt;
			strcpy(szLineType,"IP2TEL");
		}
		else if (nLineSide == LINE_TYPE_TDM)
		{
			pCallCnt = &g_glbcallcnt.tel2ip_cnt;
			strcpy(szLineType,"TEL2IP");
		}
		else if (nLineSide == LINE_TYPE_OTHER)
		{
			pCallCnt = &g_glbcallcnt.ip2ip_cnt;
			strcpy(szLineType,"IP2IP");
		}
	}
#endif

	if (pgwSipOutCh != NULL)
	{
		for (int i=0; i<MAX_SIP_TRUNKS; i++)
		{

			if (g_sip4Call[i].bRegister)
			{
				if (0 == strcmp(pgwSipOutCh->sztmpCallerId, g_sip4Call[i].szUserName))
				{
					g_sip4Call[i].unSipRegistTotalCallOut++;
					if (pgwSipOutCh->nPreState == GWS_OUT_CONNECTED
						|| pgwSipOutCh->nPreState == GWS_OUT_WAIT_CONNECT
						|| pgwSipOutCh->nState == GWS_OUT_CONNECTED
						|| pgwSipOutCh->nState == GWS_OUT_WAIT_CONNECT
						|| nType == CNT_Busy
						|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
					{
						g_sip4Call[i].unSipRegistSuccessCallOut++;

						if ( pgwSipOutCh->nPreState == GWS_OUT_CONNECTED || pgwSipOutCh->nState == GWS_OUT_CONNECTED)
						{
							g_sip4Call[i].unSipRegistSuccessCallOut2++;
						}
					}
					break;
				}
			}
		}

		SmartLock smtLock(&g_csConfigLock);
		smtLock.SLock();
		for (vector<SIPACCOUNT>::iterator iterAcc = g_vSipAccount.begin();iterAcc != g_vSipAccount.end();++iterAcc)
		{
			if (0 == strcmp(pgwSipOutCh->sztmpCallerId, iterAcc->szUserName))
			{
				iterAcc->unSipRegistTotalCallOut++;
				if (pgwSipOutCh->nPreState == GWS_OUT_CONNECTED
					|| pgwSipOutCh->nPreState == GWS_OUT_WAIT_CONNECT
					|| pgwSipOutCh->nState == GWS_OUT_CONNECTED
					|| pgwSipOutCh->nState == GWS_OUT_WAIT_CONNECT
					|| nType == CNT_Busy
					|| nType == CNT_NoAnswer)	//pstn侧的上个状态为通话，回铃，或者收到对方的用户忙信令
				{
					iterAcc->unSipRegistSuccessCallOut++;

					if ( pgwSipOutCh->nPreState == GWS_OUT_CONNECTED || pgwSipOutCh->nState == GWS_OUT_CONNECTED)
					{
						iterAcc->unSipRegistSuccessCallOut2++;
					}
				}
				break;
			}
		}
		smtLock.SUnLock();
	}
	
	switch(nType)
	{
	case CNT_Success://呼叫成功总数,已经进入通话的才算是呼叫成功
		pCallCnt->unSuccess++;
		break;
	case CNT_Busy:	//忙总数
		pCallCnt->unBusy++;
		break;
	case CNT_NoAnswer:	//无应答总数
		pCallCnt->unNoAnswer++;
		break;
	case CNT_CallFwd:	//呼叫转接总数
		pCallCnt->unCallFwd++;
		break;
	case CNT_RouteFailed:	//路由失败
		pCallCnt->unRouteFailed++;
		break;
	case CNT_NoResource:	//无空闲资源
		pCallCnt->unNoResource++;
		break;
	case CNT_DialFailed:	//拨号失败
		pCallCnt->unDialFailed++;
		break;
	case CNT_RelCall:		//取消呼叫
		pCallCnt->unRelCall++;
		break;
	case CNT_EmpNum:		//未分配的号码
		pCallCnt->unEmpNum++;
		break;
	case CNT_NorStit:		//正常拆线
		pCallCnt->unNorStit++;
		break;
	case CNT_Reject:		//用户拒绝
		pCallCnt->unReject++;
		break;
	case CNT_Normal:		//正常未指定
		pCallCnt->unNormal++;
		break;
	case CNT_Unknown:	//未知原因，比如找不到绑定的通道
		pCallCnt->unUnknown++;
		break;
	case CNT_ShaiHao:
		pCallCnt->unShaiHao++;
		break;
	default:
		pCallCnt->unUnknown++;
		break;
	}
	pCallCnt->unTotalCall++;
	if(pgwCh != NULL)
	{
		dwTime = pgwCh->dwTalkingTime / 1000;
		if (pgwCh->dwTalkingTime % 1000 > 0)
			dwTime++;
		pCallCnt->unllTalkingTime += dwTime;
	}
	LogWrite(LOG_INFO,"ch %d %s CallCnt detail(%s) total %d at line %d",nCh,szLineType,g_CntType[nType],pCallCnt->unTotalCall,nLine);
}


void CalcCallCntSipStack503()
{
	PGLOBALCALLCOUNT_ITEM pCallCnt;
	int n503Count;

	if (g_nMaxPcmNum > 0)
	{
		pCallCnt = &g_glbcallcnt.ip2ip_cnt;
	} 
	else
	{
		pCallCnt = &g_glbcallcnt.tel2ip_cnt;
	}

	//更新sip协议栈发送的503统计信息
	pCallCnt->nSipStack503Count = CtiGetSipStackErrCount(503);
	if (pCallCnt->nSipStack503Count > 0 && pCallCnt->nSipStack503Count > pCallCnt->nOldSipStack503count)
	{
		n503Count = pCallCnt->nSipStack503Count - pCallCnt->nOldSipStack503count;
		pCallCnt->unNoResource = pCallCnt->unNoResource + n503Count;
		pCallCnt->nOldSipStack503count = pCallCnt->nSipStack503Count;
		RecordCallInfoSipStack503(n503Count);

		pCallCnt->unTotalCall = pCallCnt->unTotalCall + n503Count;
	}
}

//SS1通道设置挂起原因
inline void SetSS1HangupRzn(PGWCH pgwCh)
{
	PGWCH pgwSS1Ch = NULL;
	if(pgwCh->nChType == CTI_SIP_CH)
	{
		pgwSS1Ch = GetGwCh(pgwCh->nBindCh);
		if(pgwSS1Ch == NULL) return ;
		if(pgwSS1Ch->nChType != CTI_SS1_CH)
		{
			return;
		}
	}
	else 
	{
		if(pgwCh->nChType != CTI_SS1_CH)
		{
			return;
		}
		pgwSS1Ch = pgwCh;
	}
	
	if(FIN_RSN_ROUTE_FAILED == pgwCh->nFinRsn //路由失败
		|| FIN_RSN_MATCH_DIALDIGIT_FAILED == pgwCh->nFinRsn //匹配收号规则失败
		|| FIN_RSN_BINDCH_FAILED == pgwCh->nFinRsn    //找不到绑定的通道
		|| FIN_RSN_DIAL_FAILED == pgwCh->nFinRsn) 	//拨号失败
		pgwSS1Ch->nHangupRzn = 5;	//空号
	else if(FIN_RSN_NO_IDLE_CH == pgwCh->nFinRsn	//没有空闲通道
	   		|| FIN_RSN_STATE_BUSY == pgwCh->nFinRsn //忙
		    || FIN_RSN_SIPTRUNK_NORESOURCE == pgwCh->nFinRsn) //SIP中继没有空闲资源
		pgwSS1Ch->nHangupRzn = 4; //用户忙	
	 else if(FIN_RSN_STATE_PENDING == pgwCh->nFinRsn)
	{
		if(pgwCh->nChType == CTI_SIP_CH)
		{
			if(g_mfcr2_Protocol == 5) // 判断是不是巴西SS1 信令
			{
				int nFailReason=SsmGetAutoDialFailureReason(pgwCh->nCh); //sip nFailReason's value of range from 400 to 699	
				if(nFailReason >=400 && nFailReason <606)
				{
					switch(nFailReason)
					{
					case 486: 
						pgwSS1Ch->nHangupRzn = 2;
						break;
					case 410:
						pgwSS1Ch->nHangupRzn = 3;
						break;
					case 503:
						pgwSS1Ch->nHangupRzn = 4;
						break;
					case 404:
						pgwSS1Ch->nHangupRzn = 7;
						break;
					default:	
						pgwSS1Ch->nHangupRzn = 4;
						break;
					}
				}
				else 
					pgwSS1Ch->nHangupRzn = 4;
			}
			else
				pgwSS1Ch->nHangupRzn = 4;
		}
	}
	 else
	  pgwSS1Ch->nHangupRzn = 0;	//其他情况，正常挂起
}

//ISDN通道设置挂起原因
inline void SetISDNHangupRzn(PGWCH pgwCh)
{
	PGWCH pgwISDNCh = NULL;
	int nPendingReason = -1;
	if(pgwCh->nChType == CTI_SIP_CH)
	{
		pgwISDNCh = GetGwCh(pgwCh->nBindCh);
		if(pgwISDNCh == NULL) return ;
		if(pgwISDNCh->nChType != CTI_ISDN_USER_CH && pgwISDNCh->nChType != CTI_ISDN_NET_CH)
		{
			return;
		}
	}
	else 
	{
		if(pgwCh->nChType != CTI_ISDN_USER_CH && pgwCh->nChType != CTI_ISDN_NET_CH)
		{
			return;
		}
		pgwISDNCh = pgwCh;
	}
	if(FIN_RSN_ROUTE_FAILED == pgwCh->nFinRsn //路由失败
		|| FIN_RSN_MATCH_DIALDIGIT_FAILED == pgwCh->nFinRsn //匹配收号规则失败
		|| FIN_RSN_BINDCH_FAILED == pgwCh->nFinRsn    //找不到绑定的通道
		|| FIN_RSN_DIAL_FAILED == pgwCh->nFinRsn) 	//拨号失败
		pgwISDNCh->nHangupRzn = 1;	//空号
	else if(FIN_RSN_NO_IDLE_CH == pgwCh->nFinRsn	//没有空闲通道
	   		|| FIN_RSN_STATE_BUSY == pgwCh->nFinRsn //忙
		    || FIN_RSN_SIPTRUNK_NORESOURCE == pgwCh->nFinRsn) //SIP中继没有空闲资源
		pgwISDNCh->nHangupRzn = 17; //用户忙
	else if(FIN_RSN_STATE_PENDING == pgwCh->nFinRsn)
	{
		nPendingReason = CtiGetPendingReason(pgwCh->nCh);
		pgwCh->nPendingReason = nPendingReason;
		if(pgwCh->nChType == CTI_SIP_CH)
		{
			int nFailReason=SsmGetAutoDialFailureReason(pgwCh->nCh);
			pgwCh->nAutoDialFailureReason = nFailReason;
			if(nFailReason >=400 && nFailReason <=606)
			{
				pgwISDNCh->nHangupRzn = g_aSIPReason[nFailReason-400]; 
			}
			else if(nFailReason ==  65535)
			{
				pgwISDNCh->nHangupRzn = 0;
			}
			else
			{
				pgwISDNCh->nHangupRzn = 18;	
			}
		}
		else
		{
			if (nPendingReason == ISDN_INVALID_NUMBER_FOEMAT)
			{
				pgwISDNCh->nHangupRzn = 1;//空号
			}
			else if (nPendingReason == ISDN_NO_CIRCUIT_AVAILABLE)
			{
				pgwISDNCh->nHangupRzn = 17;//忙
			}
			else
			{
				pgwISDNCh->nHangupRzn = 0;	//其他情况，正常挂起
			}
		}
	}
	else
	{
		pgwISDNCh->nHangupRzn = 0;
	}
}

//ISUP通道设置挂起原因
inline void SetISUPHangupRzn(PGWCH pgwCh)
{
	PGWCH pgwISUPCh = NULL;
	if(pgwCh->nChType == CTI_SIP_CH)
	{
		pgwISUPCh = GetGwCh(pgwCh->nBindCh);
		if(pgwISUPCh == NULL) return ;
		if(pgwISUPCh->nChType != CTI_ISUP_CH)
		{
			return;
		}
	}
	else 
	{
		if(pgwCh->nChType != CTI_ISUP_CH)
		{
			return;
		}
		pgwISUPCh = pgwCh;
	}
	
	if(FIN_RSN_ROUTE_FAILED == pgwCh->nFinRsn //路由失败
		|| FIN_RSN_MATCH_DIALDIGIT_FAILED == pgwCh->nFinRsn //匹配收号规则失败
		|| FIN_RSN_BINDCH_FAILED == pgwCh->nFinRsn //找不到绑定的通道
		|| FIN_RSN_DIAL_FAILED == pgwCh->nFinRsn) //拨号失败
		pgwISUPCh->nHangupRzn = 0x01;	////空号
	else if(FIN_RSN_NO_IDLE_CH == pgwCh->nFinRsn	//没有空闲通道
			|| FIN_RSN_STATE_BUSY == pgwCh->nFinRsn //忙
		    || FIN_RSN_SIPTRUNK_NORESOURCE == pgwCh->nFinRsn) //SIP中继没有空闲资源
		pgwISUPCh->nHangupRzn = 0x11; //用户忙
	else if(FIN_RSN_NO_ANSWER_TRANSFER == pgwCh->nFinRsn)	//无应答
		pgwISUPCh->nHangupRzn = 0x12;
	else if(FIN_RSN_STATE_PENDING == pgwCh->nFinRsn)
	{
		if(pgwCh->nChType == CTI_SIP_CH)
		{

			int nFailReason=SsmGetAutoDialFailureReason(pgwCh->nCh); //sip nFailReason's value of range from 400 to 699
			pgwCh->nAutoDialFailureReason = nFailReason;
			pgwCh->nPendingReason = CtiGetPendingReason(pgwCh->nCh);
			if(nFailReason >=400 && nFailReason <=606)
			{
				pgwISUPCh->nHangupRzn = g_aSIPReason[nFailReason-400]; //55
			}
			else if(nFailReason == 65535) //正常挂机
			{
				pgwISUPCh->nHangupRzn = 0;
			}
			else
			{
				pgwISUPCh->nHangupRzn = 18;	
			}
		}
		else
		{
			pgwISUPCh->nHangupRzn = 0x1f;	//其他情况，正常挂起
		}
	}
	else
	{
		pgwISUPCh->nHangupRzn = 0x1f;	//其他情况，正常挂起
	}
}

//SIP通道设置挂起原因
inline void SetSIPHangupRzn(PGWCH pgwCh)
{
	PGWCH pgwSIPCh = NULL;
	PGWCH pgwTmp = NULL;
	int nAutoDialFailureReason = -1;
	int nFlag = 0;
#if defined(SBC_500)|| defined(SBC_1000) ||defined(SBC60)
	pgwSIPCh = GetGwCh(pgwCh->nBindCh);
	if (pgwSIPCh == NULL)
	{
		pgwSIPCh = pgwCh;
	}
	if (pgwSIPCh->nHangupRzn != 0)
	{
		return ;
	}
#else	
	if(pgwCh->nChType != CTI_SIP_CH)
	{
		pgwSIPCh = GetGwCh(pgwCh->nBindCh);
		if(pgwSIPCh == NULL) return ;
	}
	else 
	{
		pgwSIPCh = pgwCh;
		pgwTmp = GetGwCh(pgwCh->nBindCh);//数字网关 IP to IP 呼叫
		if (pgwTmp != NULL && pgwTmp->nChType == CTI_SIP_CH)
		{
			pgwSIPCh = pgwTmp;
		}
	}
#endif

	if(FIN_RSN_ROUTE_FAILED == pgwCh->nFinRsn) //路由失败
		pgwSIPCh->nHangupRzn = 488;	//这里请求不可接受
	else if(FIN_RSN_BINDCH_FAILED == pgwCh->nFinRsn)	//找不到绑定的通道	
		pgwSIPCh->nHangupRzn = 493;//这属于灵异事件，不可辨识
	else if(FIN_RSN_MATCH_DIALDIGIT_FAILED == pgwCh->nFinRsn)//拨号失败
		pgwSIPCh->nHangupRzn = 405;//方法不允许
	else if(FIN_RSN_FIND_PORT_BY_NAME_FAILED == pgwCh->nFinRsn)	//找不到指定的端口
		pgwSIPCh->nHangupRzn = 404;	//找不到指定名字
	else if(FIN_RSN_STATE_BUSY == pgwCh->nFinRsn	//忙
			/*|| FIN_RSN_NO_IDLE_CH == pgwCh->nFinRsn*/	//没有空闲通道，忙
			|| FIN_RSN_FIND_PORT_FROM_GROUP_FAILED == pgwCh->nFinRsn)	//端口组中没有空闲端口
	{
		nFlag = 1;
		pgwSIPCh->nHangupRzn = 486; //这里忙
	}
	else if(FIN_RSN_DNT_DISTRUBT == pgwCh->nFinRsn)	//免打扰
		pgwSIPCh->nHangupRzn = 403;//Decline
	else if(FIN_RSN_NO_IDLE_CH == pgwCh->nFinRsn || FIN_RSN_DIGIT_UNAVAILABLE_CH == pgwCh->nFinRsn
			|| FIN_RSN_SIPTRUNK_NORESOURCE == pgwCh->nFinRsn) //数字通道不可用
		pgwSIPCh->nHangupRzn = 503;
	else
		pgwSIPCh->nHangupRzn = 0;	//其他情况，正常挂起
	if(!nFlag && !g_globalrule.nBusyTone)
	{
		if(g_mfcr2_Protocol == 5)  //判断是不是巴西SS1 信令
		{
			if(pgwCh->nChType == CTI_SS1_CH)
			{
				int nKb =  SsmGetKB(pgwCh->nCh);
				switch(nKb)
				{
				case 2: 
					pgwSIPCh->nHangupRzn = 486;
					break;
				case 3:
					pgwSIPCh->nHangupRzn = 410;
					break;
				case 4:
					pgwSIPCh->nHangupRzn = 503;
					break;
				/*
				case 5:
					pgwSIPCh->nHangupRzn = 403;
					break;
				*/
				case 6:
					pgwSIPCh->nHangupRzn = 403;
					break;
				case 7:
					pgwSIPCh->nHangupRzn = 404;
					break;
				case 8:
					pgwSIPCh->nHangupRzn = 503;
					break;
				default:
					pgwSIPCh->nHangupRzn = 403;
					break;
				}
			}
		}

		if(pgwCh->nChType == CTI_ISUP_CH || pgwCh->nChType == CTI_ISDN_NET_CH 
			|| pgwCh->nChType == CTI_ISDN_USER_CH)
		{
			//16 isn't allow to modify,if user modify this parameter , we should to modify old value
			//init hangupRzn
			pgwSIPCh->nHangupRzn = 408;
			//fetch release reason
			//Sleep(10);
			pgwCh->nReleaseReason = CtiGetReleaseReason(pgwCh->nCh);
			if(pgwCh->nReleaseReason >= 0  && pgwCh->nReleaseReason < SIP_REASON_MAX)
			{     			
				if(g_aReason[pgwCh->nReleaseReason] >= 400 && g_aReason[pgwCh->nReleaseReason] <= 606)
				{
					pgwSIPCh->nHangupRzn = g_aReason[pgwCh->nReleaseReason];
				}				
			}
		}
		
		if(pgwCh->nChType == CTI_TUP_CH)
		{
			pgwCh->nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);

			int sipCode = 0;
			if (pgwCh->nAutoDialFailureReason != -1)
			{
				switch(pgwCh->nAutoDialFailureReason)
				{
				case ATDL_WaitRemotePickupTimeout:
                    sipCode = 603;
                    break;
				case ATDL_RcvSSB://默认值486
					sipCode = g_tupParam.SSBToSIPCode;
                    break;
				case ATDL_RcvSLB://默认值486
                    sipCode = g_tupParam.SLBToSIPCode;
                    break;
                case ATDL_RcvSTB://默认值486
                    sipCode = g_tupParam.STBToSIPCode;
                    break;
                case ATDL_RcvUNN://默认值404
                    sipCode = g_tupParam.UNNToSIPCode;
                    break;
                case ATDL_RcvADI://默认值404
                    sipCode = g_tupParam.ADIToSIPCode;
                    break;
                case ATDL_RcvSEC://默认值503
                    sipCode = g_tupParam.SECToSIPCode;
                    break;
                case ATDL_RcvCGC://默认值503
                    sipCode = g_tupParam.CGCToSIPCode;
                    break;
                case ATDL_RcvCFL://默认值504
                   sipCode = g_tupParam.CFLToSIPCode;
                    break;
				case ATDL_RcvLOS://默认值504
                    sipCode = g_tupParam.LOSToSIPCode;
                    break;
				case ATDL_RcvSST://默认值504
                   sipCode = g_tupParam.SSTToSIPCode;
					break;
                default:
                    sipCode = 500;
					break;
				}
                pgwSIPCh->nHangupRzn = sipCode;
			}
		}
	}

	if (pgwCh->nChType == CTI_SIP_CH)
	{
		nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);
		if (nAutoDialFailureReason != 65535 && nAutoDialFailureReason !=0)
		{
			pgwSIPCh->nHangupRzn = nAutoDialFailureReason;
		}
		
	}
	//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SMG3064_SH) && !defined(SMG3064_MO) && !defined(SMG3064_FR)	 && !defined(SBC60)			
	if (FIN_RSN_OVERCLOCKING==pgwCh->nFinRsn && g_globalrule.bPstnOutLimit)
	{
		pgwSIPCh->nHangupRzn = g_globalrule.nPstnOutLimitSipValue;
	}
#endif
	//+++end+++ added by ykf for DS-49347 限制同一被叫号码外呼次数

#if defined(SMG3016) || defined(P1010)
	//++start++ add by fangbo for DS-51651, 2017-02-17
	if (FIN_RSN_PSTN_CALLEROUT_LIMIT == pgwCh->nFinRsn && g_globalrule.bEnableCallerIdCnt)
	{
		pgwSIPCh->nHangupRzn = g_globalrule.nCallerIdCntSipValue;
	}
	//++end++ add by fangbo for DS-51651, 2017-02-17
#endif

	if (g_globalrule.bOverClockingEnable)
	{
		if (FIN_RSN_OVERCLOCKING==pgwCh->nFinRsn || CtiGetHangupReasonType(pgwCh->nCh) || CtiGetPendingReason(pgwCh->nCh)==CTI_PEND_IP_INVITE_NORESPONSE)
		{
			pgwSIPCh->nHangupRzn = g_globalrule.nOverClockFalseSipValue;
		}
	}

	if(FIN_RSN_WAIT_PRACK_TIMEOUT == pgwCh->nFinRsn && g_globalrule.nSend100rel)
	{
		pgwSIPCh->nHangupRzn = 504;
	}

	//+++start+++ added by ykf for for DS-54799 客户对sbo改号服务器的需求变更
	if (FIN_RSN_MGCF_TRUNK_NO_ANS == pgwCh->nFinRsn && g_globalrule.bEnableTrunkHeart)
	{
		pgwSIPCh->nHangupRzn = g_globalrule.nHeartSipValue;
	}
	//+++end+++ added by ykf for DS-54799 客户对sbo改号服务器的需求变更
	LogWrite(LOG_INFO,"SetSIPHangupRzn %d!", pgwSIPCh->nHangupRzn);
}

inline int GetUsernameForUrl(char *pszRemoteAddr,char *pszUsername)
{
	char szTmpCallerId[256];
	char* pStartStr = NULL;
	int nPassStr = 4;
	char* pEndStr = NULL;
	strcpy(szTmpCallerId, (const char*)strlwr(pszRemoteAddr));
	if((pStartStr = strstr(szTmpCallerId,"sip:")) == NULL)
	{
		if((pStartStr = strstr(szTmpCallerId,"sips:")) == NULL)
		{
			LogWrite(LOG_INFO,"GetUsernameForUrl(%s) failed",pszRemoteAddr);
			return -1;
		}
		nPassStr = 5;
	}
	pStartStr += nPassStr;
	if((pEndStr = strrchr(pStartStr,'@')) == NULL)
	{
		LogWrite(LOG_INFO,"GetUsernameForUrl(%s)) not found callerid!",pszRemoteAddr);
		return -1;
	}
	else
	{
		strncpy(pszUsername,pStartStr,pEndStr - pStartStr);
		pszUsername[pEndStr - pStartStr] = 0;
	}
	return 0;
}
//解析from URL,获取远端IP和端口
inline int GetRemoteAddr(int nCh,char* pszRemoteAddr,int* pnRemotePort)
{
	char szRemoteURL[256] = {0};
	char *pSrcIp = pszRemoteAddr;
	char *pFromIp = pszRemoteAddr + MAX_REMOTE_ADDRESS_LENGTH;
	char *pContactIp = pszRemoteAddr + 2*MAX_REMOTE_ADDRESS_LENGTH;
	char *pSipPortStr;
	char *pSipv6L;
	char *pSipv6R;
	char* pSafe=NULL;
	*pnRemotePort = 5060;
	CtiGetRemoteUri(nCh,pSrcIp);

	//获取远端地址、端口号
	pSipv6L = strstr(pSrcIp, "[");
	pSipv6R = strstr(pSrcIp, "]");
	if (pSipv6L != NULL &&  pSipv6R != NULL) //IPV6
	{	
		int len = pSipv6R-pSipv6L-1;
		strncpy(szRemoteURL, pSipv6L+1, len);
		*pnRemotePort = atoi(pSipv6R+2); //atoi遇到分号会截止，所以无需判断后面是否有分号了。
		strncpy(pSrcIp, szRemoteURL, len);
		pSrcIp[len] = '\0';

		return 0;
	}

	//下面是ipv4处理
	if(strlen(pSrcIp) > 0)
	{
		pSipPortStr = strstr(pSrcIp, ":");
		if(pSipPortStr != NULL)
		{
			*pnRemotePort = atoi(pSipPortStr+1);
		}
		strtok_r(pSrcIp,":",&pSafe);
		if(strlen(pSrcIp) >= MAX_REMOTE_ADDRESS_LENGTH)
			pSrcIp[MAX_REMOTE_ADDRESS_LENGTH-1] = '\0';
	}
	

	char szRemoteUserName[256] = {0};
	char* pstr;
	char* pstr1;
	int nTotalLen;
	char szPri[5]="sip:";
	//端口默认的采用5060，等找到真正的端口再重新赋值
	//CtiGetCallerId(nCh,szRemoteUserName);
	//URL: [sip:/sips:]user[@host[:port][;param=xxx]]
	CtiGetCallerIdEx(nCh,szRemoteURL);

	GetUsernameForUrl(szRemoteURL,szRemoteUserName);

	nTotalLen = strlen(szRemoteURL);
	//if not exit username@
	if (strstr(szRemoteURL,"@") == NULL)
	{
		pstr = strstr(szRemoteURL,szPri);
	}
	else
	{
		//find user@ first
		strcat(szRemoteUserName,"@");
		pstr = strstr(szRemoteURL,szRemoteUserName);
	}
	if(pstr == NULL) return -1;
	if (strstr(szRemoteURL,"@") != NULL)
	{
		pstr += strlen(szRemoteUserName);
	}
	else
	{
		pstr += strlen(szPri);
	}
	if(pstr - szRemoteURL >= nTotalLen) return -1;
	pstr1 = strchr(pstr,':');
	if(pstr1 == NULL)
	{
		pstr1 = strchr(pstr, ';');	//再查找有没有分号
		if (pstr1 == NULL)
		{
			char* pEndStr = strchr(pstr, '>');
			if (pEndStr){
				strncpy(pFromIp, pstr, pEndStr - pstr);
				pFromIp[pEndStr - pstr] = 0;
			}
			else
				strcpy(pFromIp, pstr);

			//return 0;
		}
		else  //有分号，再判断右尖括号
		{
			//再判断分号和尖括号哪个在前面，from和contract格式不同。哪个小就以谁做结束符。
			char* pEndStr = strchr(pstr, '>');
			if (pEndStr)
			{
				pstr1 = pstr1 < pEndStr ? pstr1 : pEndStr;
				strncpy(pFromIp, pstr, pstr1 - pstr);
				pFromIp[pstr1 - pstr] = 0;
			}
			else
			{
				strncpy(pFromIp, pstr, pstr1 - pstr);
				pFromIp[pstr1 - pstr] = 0;
			}
		}

	}
	else
	{
		strncpy(pFromIp, pstr, pstr1 - pstr);
		pFromIp[pstr1 - pstr] = 0;
		if (pstr1 - szRemoteURL + 1 >= nTotalLen)
		{
			return 0;
		}
		else
		{
			pstr1++;
			*pnRemotePort = atoi(pstr1); //atoi遇到分号会截止，所以无需判断后面是否有分号了。
		}
	}
	CtiGetContactId(nCh,szRemoteURL);

	GetUsernameForUrl(szRemoteURL,szRemoteUserName);

	nTotalLen = strlen(szRemoteURL);
	//if not exit username@
	if (strstr(szRemoteURL,"@") == NULL)
	{
		pstr = strstr(szRemoteURL,szPri);
	}
	else
	{
		//find user@ first
		strcat(szRemoteUserName,"@");
		pstr = strstr(szRemoteURL,szRemoteUserName);
	}
	if(pstr == NULL) return -1;
	if (strstr(szRemoteURL,"@") != NULL)
	{
		pstr += strlen(szRemoteUserName);
	}
	else
	{
		pstr += strlen(szPri);
	}
	if(pstr - szRemoteURL >= nTotalLen) return -1;
	pstr1 = strchr(pstr,':');
	if(pstr1 == NULL)
	{
		pstr1 = strchr(pstr, ';');	//再查找有没有分号
		if (pstr1 == NULL)
		{
			char* pEndStr = strchr(pstr, '>');
			if (pEndStr){
				strncpy(pContactIp, pstr, pEndStr - pstr);
				pContactIp[pEndStr - pstr] = 0;
			}
			else
				strcpy(pContactIp, pstr);

		}
		else  //有分号，再判断右尖括号
		{
			//再判断分号和尖括号哪个在前面，from和contract格式不同。哪个小就以谁做结束符。
			char* pEndStr = strchr(pstr, '>');
			if (pEndStr)
			{
				pstr1 = pstr1 < pEndStr ? pstr1 : pEndStr;
				strncpy(pContactIp, pstr, pstr1 - pstr);
				pContactIp[pstr1 - pstr] = 0;
			}
			else
			{
				strncpy(pContactIp, pstr, pstr1 - pstr);
				pContactIp[pstr1 - pstr] = 0;
			}
		}

	}
	else
	{
		strncpy(pContactIp, pstr, pstr1 - pstr);
		pContactIp[pstr1 - pstr] = 0;
		if (pstr1 - szRemoteURL + 1 >= nTotalLen)
		{
			return 0;
		}
		else
		{
			pstr1++;
			*pnRemotePort = atoi(pstr1); //atoi遇到分号会截止，所以无需判断后面是否有分号了。
		}
	}
	return 0;
}

void AnalyzeCallInInfo(PGWCH pgwCallInCh,int* nSrcGroup,bool* bSrcIsGroup)
{
	//if sip channel,get remote info
	if(pgwCallInCh->nChType == CTI_SIP_CH)
	{
		*nSrcGroup = pgwCallInCh->nGroupIndex;
		*bSrcIsGroup = true;
	}
	else if(pgwCallInCh->nChType == CTI_ANALOG_CH || pgwCallInCh->nChType == CTI_USER_CH)
	{
		PTDMPORT ptdmPort = (PTDMPORT)&g_tdmports[pgwCallInCh->nPortIndex];

		if(ptdmPort->nGroupIndex != -1)
		{
			*nSrcGroup = ptdmPort->nGroupIndex;
			*bSrcIsGroup = true;
		}
		else
		{
			*nSrcGroup = ptdmPort->nPortId;
			*bSrcIsGroup = false;
		}
	}
	else
	{
		*nSrcGroup = pgwCallInCh->nGroupIndex;
		*bSrcIsGroup = true;
	}
}

inline int CheckDialDigit(PGWCH pgwCh,char* pszDialNum,unsigned int unTimePass,char* pszMatchDial,struct matching_message *match_msg)
{
	int nDialRslt;
	char szInput[2] = {0};
	//printf("pszDialNum=%s\n",pszDialNum);
	if(pgwCh->nDialCheckIndex >= strlen(pszDialNum))
	{
		nDialRslt = MatchPrefixPacking(g_nDialRuleIndex,g_nDialTimeOutRuleIndex,
													pgwCh->nCh,
													szInput,
													unTimePass,
													pszMatchDial,
													match_msg);
		return nDialRslt;
	}
	while(pgwCh->nDialCheckIndex < strlen(pszDialNum))
	{
		szInput[0] = pszDialNum[pgwCh->nDialCheckIndex++];
		if((nDialRslt = MatchPrefixPacking(g_nDialRuleIndex,g_nDialTimeOutRuleIndex,
													pgwCh->nCh,
													szInput,
													unTimePass,
													pszMatchDial,
													match_msg)) <= 0) 
		{
			return -1;
		}

		if(nDialRslt == 1) continue;

		if(nDialRslt == 2) return nDialRslt;
	}

	return nDialRslt;

}
inline int GetSIPCalledId(PGWCH pgwCh,char* pszCallerId,char* pszCalledId,char* pszSIPCalledId)
{
	int nSrcGroup;
	bool bSrcIsGroup;
	int nDstGroup;
	bool bDstIsGroup;
	char szTmpCallerId[256];
	char szTmpCalledId[256];
	int nLineType = LINE_TYPE_TDM;
	//已经完全匹配了
	AnalyzeCallInInfo(pgwCh,&nSrcGroup,&bSrcIsGroup);

	//路由规则与号码变换规则，按配置顺序执行
	if(g_globalrule.nTelToIPFirstRule == ROUTE_FIRST)
	{
		strcpy(szTmpCallerId,pszCallerId);
		strcpy(szTmpCalledId,pszCalledId);
	}
	else
	{
		LogWrite(LOG_INFO, "%d\n", nSrcGroup);
		TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pszCallerId,pszCalledId,"",
										szTmpCallerId,DIR_CALLER,nLineType,FALSE);
		TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pszCallerId,pszCalledId,"",
										szTmpCalledId,DIR_CALLEE,nLineType,FALSE);
	}
	if((RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,"",
					&nDstGroup,&bDstIsGroup,nLineType, NULL
					)) == -1)
	{//路由失败
		g_tdmports[pgwCh->nPortIndex].bFlashSuccessed = FALSE;
		return -1;		
	}
	//如果不是中继，则是注册服务器
	if (IsIpv6(g_globalrule.sipRegister.szRemoteAddr))
	{
		if(bDstIsGroup)
		{
			if(g_globalrule.sipRegister.nRemotePort == 5060)
				wsprintf(pszSIPCalledId,"%s@[%s]",
							szTmpCalledId,
							g_globalrule.sipRegister.szRemoteAddr
							);
			else
				wsprintf(pszSIPCalledId,"%s@[%s]:%d",
							szTmpCalledId,
							g_globalrule.sipRegister.szRemoteAddr,
							g_globalrule.sipRegister.nRemotePort
							);
		}
		else
		{
			if(g_sip4Call[nDstGroup].nRemotePort == 5060)
				wsprintf(pszSIPCalledId,"%s@[%s]",
							szTmpCalledId,
							g_sip4Call[nDstGroup].szRemoteAddr
							);
			else
				wsprintf(pszSIPCalledId,"%s@[%s]:%d",
							szTmpCalledId,
							g_sip4Call[nDstGroup].szRemoteAddr,
							g_sip4Call[nDstGroup].nRemotePort
							);
		}
	}
	else
	{
		if(bDstIsGroup)
		{
			if(g_globalrule.sipRegister.nRemotePort == 5060)
				wsprintf(pszSIPCalledId,"%s@%s",
							szTmpCalledId,
							g_globalrule.sipRegister.szRemoteAddr
							);
			else
				wsprintf(pszSIPCalledId,"%s@%s:%d",
							szTmpCalledId,
							g_globalrule.sipRegister.szRemoteAddr,
							g_globalrule.sipRegister.nRemotePort
							);
		}
		else
		{
			if(g_sip4Call[nDstGroup].nRemotePort == 5060)
				wsprintf(pszSIPCalledId,"%s@%s",
							szTmpCalledId,
							g_sip4Call[nDstGroup].szRemoteAddr
							);
			else
				wsprintf(pszSIPCalledId,"%s@%s:%d",
							szTmpCalledId,
							g_sip4Call[nDstGroup].szRemoteAddr,
							g_sip4Call[nDstGroup].nRemotePort
							);
		}
	}

	return 0;
}

//将通道的数字信息写入数组
void WriteChNum(int nCh,int nType,int nData)
{
	if(nCh * CHINFO_OFFSET > CHINFO_STR_MAX) return;
	char szTemp[16];
	switch(nType)
	{
	case CHINFO_NUMBER:	//通道号
		wsprintf(szTemp,"%.4d",nData);
		szTemp[5] = 0;
		strncpy(g_szChInfo + nCh * CHINFO_OFFSET,szTemp,4);
		break;
	case CHINFO_TYPE:	//通道类型
		wsprintf(szTemp,"%.4d",nData);
		szTemp[5] = 0;
		strncpy(g_szChInfo + nCh * CHINFO_OFFSET + 5,szTemp,4);
		break;
	case CHINFO_STATE:	//通道状态
		wsprintf(szTemp,"%.4d",nData);
		szTemp[5] = 0;
		strncpy(g_szChInfo + nCh * CHINFO_OFFSET + 10,szTemp,4);
		break;
	case CHINFO_CALLDIR://呼叫方向
		if(nData != 1 && nData != 0)
			szTemp[0] = '2';
		else
			wsprintf(szTemp,"%d",nData);
		g_szChInfo[nCh * CHINFO_OFFSET + 32] = szTemp[0];
		break;
	case CHINFO_POPUP:	//是否需要弹屏
		if(nData == 0)
			*(g_szChInfo + nCh * CHINFO_OFFSET + CHINFO_OFFSET - 3) = '0';
		else
			*(g_szChInfo + nCh * CHINFO_OFFSET + CHINFO_OFFSET - 3) = '1';
	default:
		break;
	}
}
//将通道的远端号码写入数组
void WriteChStr(int nCh,int nType,char* szData)
{
	if(nCh * CHINFO_OFFSET > CHINFO_STR_MAX) return;

	char szTemp[18];
	switch(nType)
	{
	case CHINFO_REMOTENO:	//远端号码
		memset(szTemp,'x',16);
		if(szData != NULL)
		{
			int nLen = strlen(szData);
			if(nLen <= 16)
			{
				strncpy(szTemp + (16 - nLen),szData,nLen);
			}
			else
			{
				LogWrite(LOG_WARNING,"Ch %d PHONE Number(%s) too long,WEB side may can't monitor all the info",nCh,szData);
			}
		}
		strncpy(g_szChInfo + nCh * CHINFO_OFFSET + 15,szTemp,16);
		break;
	default:
		break;
	}
}
//将通道状态写入数组
void WriteChState(int nCh,int nState)
{
	char szTemp[4];
	switch(nState)
	{
	case 0:
		sprintf(szTemp,"ID");
		strncpy(g_szChState+nCh*2,szTemp,2);
		break;
	case 1:
		sprintf(szTemp,"PI");
		strncpy(g_szChState+nCh*2,szTemp,2);
		break;
	case 2:
		sprintf(szTemp,"RI");
		strncpy(g_szChState+nCh*2,szTemp,2);
		break;
	case 8:
		sprintf(szTemp,"OF");
		strncpy(g_szChState+nCh*2,szTemp,2);
		break;
	default:
		break;
	}
}

/******************************************************************************
 *	ChInfoInit
 * ----------------------------------------------------------------------------
 *	General: 通道信息初始化函数。
 *
 *	szCfgFile: 配置文件名
 *
 *	return:	 返回通道数
 *****************************************************************************/
int ChInfoInit(char* szCfgFile)
{
	int nChNum = CtiGetMaxCh();

	int i;
	for(i = 0; i < MAX_PCM_NUM; i++)
	{
		g_pcmInfo[i].nIndex = i;
		g_pcmInfo[i].nLinkIndex = -1;
		g_pcmInfo[i].nStartCh = -1;
		g_pcmInfo[i].nEndCh = -1;
		g_pcmInfo[i].nGroupIndex = -1;
	}

	for (i = 0;i < MAX_SIP_TRUNKS;++i)
	{
		g_sip4Call[i].nGroupIndex = -1;
		g_sip4Call[i].bEnable = TRUE;
	}
	g_nMaxCh = nChNum;
	g_pchmng = new _tagGWCH[nChNum];
	memset(g_pchmng,0,nChNum * sizeof(_tagGWCH));

	//通道初始化
	for(i = 0; i < nChNum; i++)
	{
		g_pchmng[i].nGroupIndex = -1;
		g_pchmng[i].nBindCh = -1;
		g_pchmng[i].nCallDir = -1;
		g_pchmng[i].nCh = i;
		g_pchmng[i].nChType = CtiGetChType(i);
#ifdef OLD_SESSION_MACHINE
		g_pchmng[i].bGetActive = FALSE;
#else
		g_pchmng[i].nSessionState = 0;
#endif
		g_pchmng[i].nDstGroup = -1;
		g_pchmng[i].nRemoteId = -1;
		g_pchmng[i].nDstPcmId = -1;
		g_pchmng[i].nInSIPTrunkIndex = -1;
		g_pchmng[i].bCallTest = FALSE;
		g_pchmng[i].nCallerPoolPos = -1;
		g_pchmng[i].nTone = -1;
		g_pchmng[i].bPlay_stop = TRUE;
		//统计模拟通道总数
		if(g_pchmng[i].nChType == CTI_USER_CH 
			|| g_pchmng[i].nChType == CTI_ANALOG_CH
			|| g_pchmng[i].nChType == 20)
		{
			g_pchmng[i].nPortIndex = g_nMaxAnalogCh;
			g_tdmports[g_nMaxAnalogCh].nAppId = i;
			g_nMaxAnalogCh++;
		}
		if(g_pchmng[i].nChType == CTI_USER_CH 
			|| g_pchmng[i].nChType == CTI_ANALOG_CH
			|| g_pchmng[i].nChType == CTI_SS1_CH
			|| g_pchmng[i].nChType == CTI_TUP_CH
			|| g_pchmng[i].nChType == CTI_ISDN_USER_CH
			|| g_pchmng[i].nChType == CTI_ISDN_NET_CH
			|| g_pchmng[i].nChType == CTI_ISUP_CH
			)
		{
			g_nMaxDGTCh++;
			g_pchmng[i].nLineType = LINE_TYPE_TDM;
			if(g_nPSTNChStart == -1) g_nPSTNChStart = i;
			CtiStopSendTone(g_pchmng[i].nCh);
		}
		else if(g_pchmng[i].nChType == CTI_SIP_CH)
		{
			g_pchmng[i].nLineType = LINE_TYPE_IP;
		}
		g_pchmng[i].bIPToIP = FALSE;
		g_pchmng[i].nGroup = -1;
		g_pchmng[i].nState = GWS_IDLE;
		g_pchmng[i].nPreState = GWS_IDLE;
		g_pchmng[i].nPCMIndex = -1;
		g_pchmng[i].nLine = __LINE__;
		g_pchmng[i].bTalked = FALSE;
		g_pchmng[i].nDriverStateKeepTime=0;
		g_pchmng[i].nOldDriverState=-1;
		g_pchmng[i].nPendingReason = -1;
		g_pchmng[i].nAutoDialFailureReason = -1;
		g_pchmng[i].nReleaseReason = -1;
		g_pchmng[i].nFinalRsn = CNT_NorStit;
		g_pchmng[i].bSendVOS183 = FALSE;
		g_pchmng[i].bSend180byPrefix = FALSE;
		g_pchmng[i].dwSend183Start = -1;
		g_pchmng[i].nIsCPSFor180Or183 = -1;


		g_pchmng[i].dwRecCSeq = (i<<16) & 0xFFFF0000;
		g_pchmng[i].dwRecRSeq = (i<<16) & 0xFFFF0000;
		g_pchmng[i].nLastCmdBufferLen = 0;
		g_pchmng[i].bRecording = FALSE;
		g_pchmng[i].bRecvPrack = FALSE;
		g_pchmng[i].bChPreferenced = FALSE;
		g_pchmng[i].dwWaitPrackCount = 0;
		g_pchmng[i].nQueryResult = -1;
		g_pchmng[i].bCallForward = FALSE;
		g_pchmng[i].nQueryFlag = 0;
		
		memset(g_pchmng[i].szCalledId,0,sizeof(g_pchmng[i].szCalledId));
		memset(g_pchmng[i].szCallerId,0,sizeof(g_pchmng[i].szCallerId));
		memset(g_pchmng[i].sztmpCallerId,0,sizeof(g_pchmng[i].sztmpCallerId));
		memset(g_pchmng[i].szUsertoUserInfo,0,sizeof(g_pchmng[i].szUsertoUserInfo));
		ClearMatchStat(i);
		CtiSetBindFlag(i, FALSE);
	}

	char szShConfig[] = "ShConfig.ini";
	char strRead[20] = "";
	int  n1 = 0;
	//获取数字卡的信息
	if(g_nGatewayType == GATEWAY_TYPE_DIGIT)
	{
		g_nSendDtmfType = GetPrivateProfileInt("BoardId=0", "SendDtmfType", 0, szShConfig);
		g_nSendDtmfBySipinfo = GetPrivateProfileInt("BoardId=0", "SendDtmfBySipinfo", 0, szShConfig);
		g_nMaxPcmNum = GetPrivateProfileInt("SystemConfig","TotalPcmNum",0,szShConfig);
		g_nEnableCpg183180 = GetPrivateProfileInt("ISUP","Cpg183180",0,szShConfig);
	    GetPrivateProfileString("ISUP","RedirectingParam", "0x0331", strRead, 20, szShConfig);
	    sscanf(strRead, "%x", &n1);
		g_RedirectingParam = (WORD)n1;

		for(i = 0; i < g_nMaxPcmNum; i++)
		{
			CtiGetPcmInfoEx(i,
							&g_pcmInfo[i].nSSxMode,
							&g_pcmInfo[i].bUseTS16,
							&g_pcmInfo[i].nStartCh,
							&g_pcmInfo[i].nEndCh);

			g_pcmInfo[i].nIndex = i;
			{
				int j;
				for(j = g_pcmInfo[i].nStartCh; j <= g_pcmInfo[i].nEndCh; j++)
					g_pchmng[j].nPCMIndex = i;

				//先获取默认的主被叫号码参数
				if(g_pchmng[g_pcmInfo[i].nStartCh].nChType == CTI_ISUP_CH)
				{
					g_isupParam.dwOrgDefaultIAM_CalleeParam = ReadHEXConfigToINT("ISUP","DefaultIAM_CalleeParam","0x1001",szShConfig);

					g_isupParam.dwOrgDefaultIAM_CallerParam = ReadHEXConfigToINT("ISUP","DefaultIAM_CallerParam","0x1001",szShConfig);
				}
				else if(g_pchmng[g_pcmInfo[i].nStartCh].nChType == CTI_TUP_CH)
				{
					g_tupParam.dwOrgCallerAddrInd = ReadHEXConfigToINT("TUP","CallerAddrInd","0x00",szShConfig);
				}
				else if(g_pchmng[g_pcmInfo[i].nStartCh].nChType == CTI_ISDN_NET_CH)
				{
					char szKeyName[100];

					sprintf(szKeyName,"NetCallingNoSet[%d]",i);
					g_isdnParam.dwOrgNETCallerParam[i] = ReadHEXConfigToINT("ISDN",szKeyName,"0x21",szShConfig);

					sprintf(szKeyName,"NetCalledNoSet[%d]",i);
					g_isdnParam.dwOrgNETCalleeParam[i] = ReadHEXConfigToINT("ISDN",szKeyName,"0xA1",szShConfig);
				}
				else if(g_pchmng[g_pcmInfo[i].nStartCh].nChType == CTI_ISDN_USER_CH)
				{
					char szKeyName[100];

					sprintf(szKeyName,"UserCallingNoSet[%d]",i);
					g_isdnParam.dwOrgUSERCallerParam[i] = ReadHEXConfigToINT("ISDN",szKeyName,"0x21",szShConfig);

					sprintf(szKeyName,"UserCalledNoSet[%d]",i);
					g_isdnParam.dwOrgUSERCalleeParam[i] = ReadHEXConfigToINT("ISDN",szKeyName,"0xA1",szShConfig);
				}
			}
		}
	}
	//将最新的通道信息写到配置文件上
	WritePortType(szCfgFile);

	//fetch sip total number 
	memset(&g_glbcallcnt,0,sizeof(GLOBALCALLCOUNT));
	memset(&g_pcmCallCnt,0,MAX_PCM_NUM*sizeof(GLOBALCALLCOUNT_PCM));
	memset(&g_sipCallCnt,0, MAX_SIP_GROUPS*sizeof(GLOBALCALLCOUNT_SIP)); //gb

	//+++ start+++ added by ym for 集中管理 2015/11/11
	memset(&g_ChStateCount_total, 0, sizeof(CHSTATECOUNT));
	g_ChStateCount_total.nTotalCh = g_nMaxDGTCh;
	memset(g_ChStateCount_siptrunk, 0, sizeof(SIPCOUNT)*MAX_SIP_TRUNKS);
	memset(g_ChStateCount_pcm, 0, sizeof(CHSTATECOUNT)*MAX_PCM_NUM);
	for (i = 0; i<g_nMaxPcmNum; i++)
	{
		g_ChStateCount_pcm[i].nTotalCh = g_pcmInfo[i].nEndCh - g_pcmInfo[i].nStartCh + 1;
	}
	//+++ end+++ added by ym for 集中管理 2015/11/11

	memset(&g_sipCallCnt3064,0,MAX_SIP_GROUPS*sizeof(GLOBALCALLCOUNT_SIP3064));
	InitializeCriticalSection(&g_csConfigLock);

	memset(g_nDisconnect,0,sizeof(g_nDisconnect));

	return nChNum;
}

/******************************************************************************
 *	ChInfoUnInit
 * ----------------------------------------------------------------------------
 *	General: 通道信息卸载函数。
 *
 *	return:	 无
 *****************************************************************************/
void ChInfoUnInit()
{
	//卸载回调函数
	CtiChStateCB(NULL);
}

void GetRTPLostPacket(u64 *pau64RTPData)
{
	CtiGetRTPLostPacket(pau64RTPData);
	return;
}

void UpdateSipAccountRegStatus()
{
	char szSubKey[256];
	char szWriteValue[256];
	int nRegStatus;
	WORD cmdBuffer[MAX_EM_CH+1];
	char* infoFile = "/usr/local/apache/htdocs/Config/info";
	int i = 0;
	
	SmartLock smtLock(&g_csConfigLock);
	smtLock.SLock();
	
	for (vector<SIPACCOUNT>::iterator iterAcc = g_vSipAccount.begin();iterAcc != g_vSipAccount.end();++i,++iterAcc)
	{
		if(iterAcc->nRegId > 0)
		{
			nRegStatus = CtiSipGetRegStatus(iterAcc->nRegId);
			if(nRegStatus < 0)
			{
				nRegStatus = -1; 
				g_wSipAccountStatus[iterAcc->nWebIndex] = 0;
			}
			else
			{
				nRegStatus = 1;
				iterAcc->nRegTiming = 0;
				g_wSipAccountStatus[iterAcc->nWebIndex] = 1;
				//判断是否在通话中
				PGWCH pgwCh = GetGwCh(iterAcc->nWebIndex+MAX_IP_CH);
				if(pgwCh)
				{
					if(pgwCh->nState == GWS_IN_CONNECTED || pgwCh->nState == GWS_OUT_CONNECTED)
						g_wSipAccountStatus[iterAcc->nWebIndex] = 2;
				}
				
			}
		}
		else
		{
			nRegStatus = -1;
			g_wSipAccountStatus[iterAcc->nWebIndex] = 0;
		}
		if(g_wCorStatus[iterAcc->nWebIndex] == 1)
			g_wSipAccountStatus[iterAcc->nWebIndex] = 3;
		wsprintf(szWriteValue,"%d",nRegStatus);
		wsprintf(szSubKey,"sipaccount_regstatus%d",iterAcc->nWebIndex);
		WritePrivateProfileString("SipAccount",szSubKey,szWriteValue,infoFile);
		if (-1==nRegStatus)
		{	
			if(g_globalrule.bEnableTrunkHeart && iterAcc->nSipTrunkIndex >= 0
				&& g_sip4Call[iterAcc->nSipTrunkIndex].nTrunkHeartMode != 0
				&& g_sip4Call[iterAcc->nSipTrunkIndex].bAvailable == FALSE)
			{
				//注册服务器不可用时不用重新发起注册
			}
			else
			{
				g_vSipRegOperate.push_back(*iterAcc);
				iterAcc = g_vSipAccount.erase(iterAcc);
				iterAcc --;
			}
		}
	}
	cmdBuffer[0] = 14;
	memcpy(&cmdBuffer[1],g_wSipAccountStatus,sizeof(WORD)*MAX_EM_CH);
	CtiDeviceIOCmd2(0, cmdBuffer);
	smtLock.SUnLock();
}


//校验温度
void CheckAlarmCpuTemperature()
{
	int nCurCpuTemprature = -1;
	int i = 0;
	int nCheckNo = 1;
	BOOL bFlag = false;   //表示 FR 和 SLV 是否存在高温
	const char szFileName[5][256] = {"/usr/local/apache/htdocs/Config/temp1_input"
						     , "/usr/local/apache/htdocs/Config/temp1_input_slv1"
							 , "/usr/local/apache/htdocs/Config/temp1_input_slv2"
							 , "/usr/local/apache/htdocs/Config/temp1_input_slv3"
							 , "/usr/local/apache/htdocs/Config/temp1_input_slv4" };
							
#if defined(SMG3064_FR) || defined(SBO2000_FR)
	char szCmd[512] = {0};
	char szSlvIP[SLV_NUM][128] = {"169.254.1.101"
							, "169.254.1.102"
							, "169.254.1.103"
							, "169.254.1.104" };
	for (i=0; i<SLV_NUM; i++)
	{
		memset(szCmd, 0, sizeof(szCmd));
		snprintf(szCmd, sizeof(szCmd), 
				"ftpget -u root -p root13173137 %s %s %s -v 2>ftplog 1>&2",
				szSlvIP[i], szFileName[i+1], szFileName[0]);
		system(szCmd);
	}
	nCheckNo = 5;
#endif

	for (i=0; i<nCheckNo; i++)
	{
		nCurCpuTemprature = GetCpuTemperature(szFileName[i]);
		if (nCurCpuTemprature >= g_SNMPInfo.nMaxCpuTemprature)
		{
			bFlag = true;
			if (g_SNMPInfo.nPreCpuTempratureAlarmType != 1)
			{
				SendSNMPTrap(TRAP_CPU_TEMPRATURE, -1, -1);
				g_SNMPInfo.nPreCpuTempratureAlarmType = 1;
				break;
			}
		}
	}
	if (!bFlag && 1==g_SNMPInfo.nPreCpuTempratureAlarmType)
	{
		SendSNMPTrap(TRAP_CPU_TEMPRATURE, -1, 0);
		g_SNMPInfo.nPreCpuTempratureAlarmType = 0;
	}
}


void CheckAlarmMemUsage()
{
	int nCurMemUsage = -1;
	int i = 0;
	int nCheckNo = 1;
	BOOL bFlag = false; 
	const char szFileName[5][256] = {"/usr/local/apache/htdocs/Config/meminfo"
						     		, "/usr/local/apache/htdocs/Config/meminfo_slv1"
							 		, "/usr/local/apache/htdocs/Config/meminfo_slv2"
							 		, "/usr/local/apache/htdocs/Config/meminfo_slv3"
									, "/usr/local/apache/htdocs/Config/meminfo_slv4" };

#if defined(SMG3064_FR) || defined(SBO2000_FR)
	char szCmd[512] = {0};
	char szSlvIP[SLV_NUM][128] = {"169.254.1.101"
								 , "169.254.1.102"
								 , "169.254.1.103"
								 , "169.254.1.104" };
	for (i=0; i<SLV_NUM; i++)
	{
		memset(szCmd, 0, sizeof(szCmd));
		snprintf(szCmd, sizeof(szCmd), 
				"ftpget -u root -p root13173137 %s %s %s -v 2>ftplog 1>&2",
				szSlvIP[i], szFileName[i+1], szFileName[0]);
		system(szCmd);
	}
	nCheckNo = 5;
#endif

	for (i=0; i<nCheckNo; i++)
	{
		nCurMemUsage = GetMemoryUsage(szFileName[i]);
		if (nCurMemUsage >= g_SNMPInfo.nMaxMemUsage)
		{
			bFlag = true;
			if (g_SNMPInfo.nPreMemUsageAlarmType != 1)
			{
				SendSNMPTrap(TRAP_MEM_USAGE, -1, -1);
				g_SNMPInfo.nPreMemUsageAlarmType = 1;
				break;
			}
		}
	}
	if (!bFlag && 1==g_SNMPInfo.nPreMemUsageAlarmType)
	{
		SendSNMPTrap(TRAP_MEM_USAGE, -1, 0);
		g_SNMPInfo.nPreMemUsageAlarmType = 0;
	}
}

void CheckAlarmCpuUsage()
{
	g_usage =1;
	int nCurCpuUsage = g_usage;
	if (nCurCpuUsage >= g_SNMPInfo.nMaxCpuUsage  && g_SNMPInfo.nPreCpuUsageAlarmType != 1)
	{
		SendSNMPTrap(TRAP_CPU_USAGE, -1, -1);
		g_SNMPInfo.nPreCpuUsageAlarmType = 1;
	}
	else if (nCurCpuUsage < g_SNMPInfo.nMaxCpuUsage && g_SNMPInfo.nPreCpuUsageAlarmType == 1 )
	{
		SendSNMPTrap(TRAP_CPU_USAGE, -1, 0);
		g_SNMPInfo.nPreCpuUsageAlarmType = 0;
	}
}

int CheckAlarmSysReoot()
{
	int nTime = GetSysRuntime();
	printf("nTime:%d\n", nTime);
	if (nTime < 90)
	{
		int nFlg = GetPrivateProfileInt("GWGLOBAL","SYSREBOOT", 1, "svrinfo.ini");
		printf("CheckAlarmSysReoot:%d\n", nFlg);
		if (nFlg == 1)
		{
			SendSNMPTrap(TRAP_SYS_REBOOT, -1, -1);
			WritePrivateProfileString("GWGLOBAL","SVRREBOOT","1","svrinfo.ini");
			return 1;
		}
	}
	WritePrivateProfileString("GWGLOBAL","SYSREBOOT","1","svrinfo.ini");
	return 0;
}

void CheckAlarmSvrReoot()
{
	int nFlg = GetPrivateProfileInt("GWGLOBAL","SVRREBOOT", 1, "svrinfo.ini");
	printf("CheckAlarmSvrReoot:%d\n", nFlg);
	if (nFlg == 1)
	{
		SendSNMPTrap(TRAP_SVR_REBOOT, -1, -1);
	}
	WritePrivateProfileString("GWGLOBAL","SVRREBOOT","1","svrinfo.ini");
}

void CheckAlarmLowConnectionUsage()
{
	unsigned int unCurLowConnectionUsage = -1;
	int nCallConnect = 0;
	int nCallTotal = 0;

	for(int sip=0;sip<g_nSipCallCntNum; sip++)
	{  
#if defined(SMG3064_FR) || defined(SBO2000_FR)
		nCallConnect += g_sipCallCnt3064[sip].unSuccessCallIn + g_sipCallCnt3064[sip].unSuccessCallOut;
		nCallTotal += g_sipCallCnt3064[sip].unTotalCallIn + g_sipCallCnt3064[sip].unTotalCallOut;
#else 
		nCallConnect += g_sipCallCnt[sip].unSuccessCallIn + g_sipCallCnt[sip].unSuccessCallOut;
		nCallTotal += g_sipCallCnt[sip].unTotalCallIn + g_sipCallCnt[sip].unTotalCallOut;
#endif
	}

	unCurLowConnectionUsage = nCallConnect * 100  / nCallTotal;
	if (nCallTotal > 1)
	{
		if (unCurLowConnectionUsage < g_SNMPInfo.nMinLowConnectionUsage  && g_SNMPInfo.nPreLowConnectionUsageAlarmType != 1)
		{
			SendSNMPTrap(TRAP_CALL_CONNECT_RATE, -1, -1);
			g_SNMPInfo.nPreLowConnectionUsageAlarmType = 1;
		}
		else if (unCurLowConnectionUsage >= g_SNMPInfo.nMinLowConnectionUsage  && g_SNMPInfo.nPreLowConnectionUsageAlarmType == 1)
		{
			SendSNMPTrap(TRAP_CALL_CONNECT_RATE, -1, 0);
			g_SNMPInfo.nPreLowConnectionUsageAlarmType = 0;
		}
	}
}

void CheckAlarmCallRate()
{
	int nCurCallRate = 0;
	int nCurCall = 0;
	int nTotal = 1;
	for(int sip=0;sip<g_nSipCallCntNum; sip++)
	{  
#if defined(SBO2000_FR) || defined(SMG3064_FR)
		nCurCall += g_sipCallCnt3064[sip].unCurCallOutNum + g_sipCallCnt3064[sip].unCurCallInNum;
#else
		nCurCall += g_sipCallCnt[sip].unCurCallOutNum + g_sipCallCnt[sip].unCurCallInNum;
#endif
	}

	nTotal = g_ChStateCount_total.nTotalCh;

#ifdef SBO_500
	nTotal = 1024;
#endif

#if defined(SMG3064_FR)
	for (int i = 0; i< MAX_PCM_NUM; i++)
	{
		nTotal += g_nUseChSizeList[i];
	}
#endif

#if defined(SBO2000_FR)
	nTotal = 4096;
#endif
	
	nCurCallRate = nCurCall*100 / nTotal;
	
	if (nCurCallRate >= g_SNMPInfo.nMaxHighCallUsage && g_SNMPInfo.nPreHighCallUsageAlarmType != 1)
	{
		SendSNMPTrap(TRAP_CALL_RATE, -1, -1);
		g_SNMPInfo.nPreHighCallUsageAlarmType = 1;
	}
	else if (nCurCallRate < g_SNMPInfo.nMaxHighCallUsage && g_SNMPInfo.nPreHighCallUsageAlarmType == 1)
	{
		SendSNMPTrap(TRAP_CALL_RATE, -1, 0);
		g_SNMPInfo.nPreHighCallUsageAlarmType = 0;
	}
}


//通过socket发送命令，给指定的ip和端口
int SmgSendCmd(char *szCmd,char * szDestIp,int nDestPort)
{
	if (g_skCtrl != -1)
	{
		struct sockaddr_in addrSvr;
		memset(&addrSvr, 0, sizeof(addrSvr));
		addrSvr.sin_addr.s_addr = inet_addr(szDestIp);
		addrSvr.sin_port = htons(nDestPort);
		addrSvr.sin_family = AF_INET;
		if(0> sendto(g_skCtrl, szCmd, strlen(szCmd), 0, (struct sockaddr*)&addrSvr, 
			sizeof(struct sockaddr_in)))
		{
			char szAddr[64];
			memset(szAddr,0,sizeof(szAddr));
			sprintf(szAddr,"%s:%d",inet_ntoa(addrSvr.sin_addr),ntohs(addrSvr.sin_port));
			printf("send data to %s failed,ErrCode = %d!",szAddr,errno);
		}
	
		return 0;
	}

	return 1;
}

void UpdateSipTrunkRegStatus()
{
	int i;
	int nRegStatus = -1;
	int nRegId = -1;
	char szSubKey[256];
	char szWriteValue[256];
	char infoFile[256];
	char cfgFile[256];
	char szRemoterInfo[256];
	bool bIsRegFailed = false;
	struct sockaddr_in addr;
	memset(infoFile,0,sizeof(infoFile));
	memset(cfgFile,0,sizeof(infoFile));
#ifdef PPC_LINUX
	strcpy(infoFile,"/usr/local/apache/htdocs/Config/info");
	strcpy(cfgFile,"/usr/local/apache/htdocs/Config/info");
#else 
	SetAbsPath("info",infoFile);
	SetAbsPath("SMGConfig.ini",cfgFile);
#endif
	for(i = 0; i < MAX_SIP_TRUNKS; i++)
	{
		if(g_sip4Call[i].bUsed)
		{
			if(g_sip4Call[i].nRegId > 0 && g_sip4Call[i].bRegister)
			{
				nRegStatus = CtiSipGetRegStatus(g_sip4Call[i].nRegId);
				{
					if(nRegStatus >= 0)
					{
						nRegStatus = 1;
						g_sip4Call[i].nRegTiming = 0;
						g_sip4Call[i].bEnable = TRUE;
					}
					else
					{
						LogWrite(LOG_INFO, "CtiSipGetRegStatus iterAcc->nRegId %d szUserName %s", g_sip4Call[i].nRegId, g_sip4Call[i].szUserName);
						g_sip4Call[i].nRegTiming++ ;
						nRegStatus = -1;
						// sip注册中的账户失效时，不 应该影响整个sip中继,DS-57194
						if (g_sip4Call[i].nRegTiming >= g_nRegTimeInterval)
						{
							if (IsIpv6(g_sip4Call[i].szRegisterAddr))
							{	
								if(g_sip4Call[i].nRegisterPort != 5060)
									sprintf(szRemoterInfo,"[%s]:%d",g_sip4Call[i].szRegisterAddr,g_sip4Call[i].nRegisterPort);
								else
									sprintf(szRemoterInfo,"[%s]",g_sip4Call[i].szRegisterAddr);
							}
							else
							{
								if(g_sip4Call[i].nRegisterPort != 5060)
									sprintf(szRemoterInfo,"%s:%d",g_sip4Call[i].szRegisterAddr,g_sip4Call[i].nRegisterPort);
								else
									sprintf(szRemoterInfo,"%s",g_sip4Call[i].szRegisterAddr);
							}
							nRegId = CtiSipRegisterIgnoreBId(FALSE,szRemoterInfo,
																			g_sip4Call[i].szOutBoundAddr,
																			g_sip4Call[i].szUserName,
																			g_sip4Call[i].szAuthUserName,
																			g_sip4Call[i].szPassword,
																			g_sip4Call[i].szRealm,
																			g_sip4Call[i].nRegExpires,
																			g_sip4Call[i].bIms,
																			g_sip4Call[i].nIPId,
																			g_sip4Call[i].nPortId,
																			g_sip4Call[i].nSipTransportProtocol,
																			i);
							if(nRegId > 0)
								g_sip4Call[i].nRegId = nRegId;
							g_sip4Call[i].nRegTiming = 0;
						}
					}
				}
				if (g_vecSipRegStatus[i] != nRegStatus)
				{
					g_vecSipRegStatus[i] = nRegStatus;
					SendSNMPTrap(TRAP_SIP_TRUNK_REG, i, nRegStatus);
				}
			}
			else if(!g_sip4Call[i].bRegister)
			{
				nRegStatus = 0;
				g_sip4Call[i].nRegTiming = 0;
			}
			else
			{
				g_sip4Call[i].nRegTiming++;
				nRegStatus = -1;
				// sip注册中的账户失效时，不 应该影响整个sip中继,DS-57194
				if (g_sip4Call[i].nRegTiming >= g_nRegTimeInterval)
				{
					if (IsIpv6(g_sip4Call[i].szRegisterAddr))
					{
						if(g_sip4Call[i].nRegisterPort != 5060)
							sprintf(szRemoterInfo,"[%s]:%d",g_sip4Call[i].szRegisterAddr,g_sip4Call[i].nRegisterPort);
						else
							sprintf(szRemoterInfo,"[%s]",g_sip4Call[i].szRegisterAddr);
					}
					else
					{
						if(g_sip4Call[i].nRegisterPort != 5060)
							sprintf(szRemoterInfo,"%s:%d",g_sip4Call[i].szRegisterAddr,g_sip4Call[i].nRegisterPort);
						else
							sprintf(szRemoterInfo,"%s",g_sip4Call[i].szRegisterAddr);
					}
					g_sip4Call[i].nRegId = CtiSipRegisterIgnoreBId(FALSE,szRemoterInfo,
																	g_sip4Call[i].szOutBoundAddr,
																	g_sip4Call[i].szUserName,
																	g_sip4Call[i].szAuthUserName,
																	g_sip4Call[i].szPassword,
																	g_sip4Call[i].szRealm,
																	g_sip4Call[i].nRegExpires,
																	g_sip4Call[i].bIms,
																	g_sip4Call[i].nIPId,
																	g_sip4Call[i].nPortId,
																	g_sip4Call[i].nSipTransportProtocol,
																	i);
					g_sip4Call[i].nRegTiming = 0;
				}
			}
			wsprintf(szWriteValue,"%d",nRegStatus);
			wsprintf(szSubKey,"siptrunk_regstatus%d",i);
			WritePrivateProfileString("SipTrunk",szSubKey,szWriteValue,infoFile);
			g_sip4Call[i].nRegStatus = nRegStatus;
#if defined(SMG3064_FR)|| defined(SBO2000_FR)
			if(g_sip4Call[i].nAutoModSipPort == 1 && nRegStatus == -1)
#else
			if(nRegStatus == -1)
#endif
			{
				bIsRegFailed = true;
			}
		}
	}
	
	//sip注册失败，更改sip信令端口，重启服务，至到注册成功
	if(g_nIsRestart == 1)
	{
		fCloseCfgA(SMG_BOARD_CONFIG_FILE);
		g_globalrule.nAllowModSipPort = GetPrivateProfileInt("SIP", "AllowModSipPort", 0, SMG_BOARD_CONFIG_FILE);
		g_nIsRestart = 0;
	}

#if defined(SMG3064_FR)|| defined(SBO2000_FR)
	//
#else
	if(g_globalrule.nAllowModSipPort == 1)
#endif
	{
		if(bIsRegFailed && 1 == g_globalrule.nLocalSipPortCnt)
		{//只有在SIP端口数为1的时候才有用， 多SIP端口不支持
			int nTlsLocalPort = GetPrivateProfileInt("SIP", "LocalSipTlsPort", 5061, SMG_BOARD_CONFIG_FILE);
			int nLocalPort = GetPrivateProfileInt("GWGLOBAL","global_localport",5060,SMG_CH_CONFIG_FILE);
			int nCount = GetPrivateProfileInt("GWGLOBAL","sipSetupTimes",0,SMG_CH_CONFIG_FILE);
			g_iTimes++;
			if(g_iTimes == 60) //如果注册失败，每分钟修改一次SIP 信令端口
			{
				nCount++;
				nLocalPort ++;
				
				if(nLocalPort >= 6000) //端口应该小于6000
				{
					nLocalPort = 5060;
					nCount = 0;
				}
				if(nCount == 11) 
				{
					nLocalPort = nLocalPort - 11;
					nCount = 0;
				}	
				
				if (nLocalPort == nTlsLocalPort)
				{
					nLocalPort ++;
				}

				fCloseCfgA(SMG_CH_CONFIG_FILE);
				fCloseCfgA(SMG_BOARD_CONFIG_FILE);

				wsprintf(szWriteValue,"%u",nCount);
				WritePrivateProfileString("GWGLOBAL","sipSetupTimes",szWriteValue,SMG_CH_CONFIG_FILE);
				wsprintf(szWriteValue,"%u",nLocalPort);
				WritePrivateProfileString("GWGLOBAL","global_localport",szWriteValue,SMG_CH_CONFIG_FILE);
				fWriteCfgA(SMG_CH_CONFIG_FILE);
				fCloseCfgA(SMG_CH_CONFIG_FILE);
				WritePrivateProfileString("SIP","LocalSipPort",szWriteValue,SMG_BOARD_CONFIG_FILE);
				fWriteCfgA(SMG_BOARD_CONFIG_FILE);
				fCloseCfgA(SMG_BOARD_CONFIG_FILE);

#if defined(SMG3064_FR)|| defined(SBO2000_FR)
				char szModfyPort[128] = "";
				char szSMGConfig[128] = "";
				char szShConfig[128] = "";
				sprintf(szModfyPort, "MDPT:%d", nLocalPort);
				SmgSendCmd(szModfyPort, "169.254.1.101", 1001);
				SmgSendCmd(szModfyPort, "169.254.1.102", 1001);
				SmgSendCmd(szModfyPort, "169.254.1.103", 1001);
				SmgSendCmd(szModfyPort, "169.254.1.104", 1001);

				for (int s=1; s<=4; s++)
				{
					wsprintf(szWriteValue, "%u", nLocalPort);
					wsprintf(szSMGConfig, "%s%u", SMG_CH_CONFIG_FILE, s);
					wsprintf(szShConfig, "%s%u", SMG_BOARD_CONFIG_FILE, s);
					WritePrivateProfileString("GWGLOBAL", "global_localport", szWriteValue, szSMGConfig);
					WritePrivateProfileString("SIP4CALLOUT", "siptrunk_port0", szWriteValue, szSMGConfig);
					fWriteCfgA(szSMGConfig);
					fCloseCfgA(szSMGConfig);

					WritePrivateProfileString("SIP","LocalSipPort",szWriteValue,szShConfig);
					fWriteCfgA(szShConfig);
					fCloseCfgA(szShConfig);
				}
#endif
				
				//重新加载配置，不再重启服务
				g_bDoReload = TRUE;
				CtiSetSipPara("LocalSipPort");

				g_iTimes = 0;
				bIsRegFailed = 0;

				WriteRunInfo("/mnt/flash/runinfo.log","SMGSvr: Switch Signal Port for SIP Registration Failed!",1);

			}
		}
	}
	
//FR消息发给MO更改sip端口
#if defined(SMG3064_MO)|| defined(SBO2000_MO)
	if (g_nModifySipPort != 0)
	{
		fCloseCfgA(SMG_CH_CONFIG_FILE);
		wsprintf(szWriteValue,"%u",g_nModifySipPort);
		WritePrivateProfileString("GWGLOBAL","global_localport",szWriteValue,SMG_CH_CONFIG_FILE);
		WritePrivateProfileString("SIP4CALLOUT","siptrunk_port0",szWriteValue,SMG_CH_CONFIG_FILE);
		fWriteCfgA(SMG_CH_CONFIG_FILE);
		fCloseCfgA(SMG_CH_CONFIG_FILE);

		fCloseCfgA(SMG_BOARD_CONFIG_FILE);
		WritePrivateProfileString("SIP","LocalSipPort",szWriteValue,SMG_BOARD_CONFIG_FILE);
		fWriteCfgA(SMG_BOARD_CONFIG_FILE);
		fCloseCfgA(SMG_BOARD_CONFIG_FILE);
		
		//清零
		g_nModifySipPort = 0;
		
		//重新加载配置，不再重启服务
		g_bDoReload = TRUE;
		CtiSetSipPara("LocalSipPort");
		
		LogWrite(LOG_INFO, "Switch Signal Port to %s for SIP Registration Failed!", szWriteValue);
	}
#endif
	
}

void GetCallInfo()
{
	char szMainKey[64]={0};
	char szSubKey[64]={0};
	char infoFile[256] = "/usr/local/apache/htdocs/Config/info";
	int pcm;
	int sip;
	
	sprintf(szMainKey,"GLOBALCALLCOUNT");
	//IP2TEL
	g_glbcallcnt.ip2tel_cnt.unTotalCall   = GetPrivateProfileInt(szMainKey,"IPToTel_Total",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unSuccess     = GetPrivateProfileInt(szMainKey,"IPToTel_Success",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unBusy        = GetPrivateProfileInt(szMainKey,"IPToTel_Busy",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unNoAnswer    = GetPrivateProfileInt(szMainKey,"IPToTel_NoAnswer",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unCallFwd     = GetPrivateProfileInt(szMainKey,"IPToTel_CallFwd",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unRouteFailed = GetPrivateProfileInt(szMainKey,"IPToTel_RouteFailed",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unNoResource  = GetPrivateProfileInt(szMainKey,"IPToTel_NoResource",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unDialFailed  = GetPrivateProfileInt(szMainKey,"IPToTel_DialFailed",0,infoFile);

	g_glbcallcnt.ip2tel_cnt.unRelCall  =	GetPrivateProfileInt(szMainKey,"IPToTel_RelCall",0,infoFile);

	g_glbcallcnt.ip2tel_cnt.unEmpNum  =	GetPrivateProfileInt(szMainKey,"IPToTel_EmpNum",0,infoFile);

	g_glbcallcnt.ip2tel_cnt.unNorStit  =	GetPrivateProfileInt(szMainKey,"IPToTel_NorStit",0,infoFile);

	g_glbcallcnt.ip2tel_cnt.unReject  =	GetPrivateProfileInt(szMainKey,"IPToTel_Reject",0,infoFile);

	g_glbcallcnt.ip2tel_cnt.unNormal  =	GetPrivateProfileInt(szMainKey,"IPToTel_Normal",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unUnknown     = GetPrivateProfileInt(szMainKey,"IPToTel_Unknown",0,infoFile);

	g_glbcallcnt.ip2tel_cnt.unShaiHao   = GetPrivateProfileInt(szMainKey,"IPToTel_ShaiHao",0,infoFile);
	
	g_glbcallcnt.ip2tel_cnt.unllTalkingTime = GetPrivateProfileInt(szMainKey, "IPToTel_TalkingTime", 0, infoFile);

	//TEL2IP 同上
	g_glbcallcnt.tel2ip_cnt.unTotalCall   = GetPrivateProfileInt(szMainKey,"TelToIP_Total",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unSuccess     = GetPrivateProfileInt(szMainKey,"TelToIP_Success",0,infoFile);

	g_glbcallcnt.tel2ip_cnt.unNorStit  =	GetPrivateProfileInt(szMainKey,"TelToIP_NorStit",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unBusy        = GetPrivateProfileInt(szMainKey,"TelToIP_Busy",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unNoAnswer    = GetPrivateProfileInt(szMainKey,"TelToIP_NoAnswer",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unCallFwd     = GetPrivateProfileInt(szMainKey,"TelToIP_CallFwd",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unRouteFailed = GetPrivateProfileInt(szMainKey,"TelToIP_RouteFailed",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unNoResource  = GetPrivateProfileInt(szMainKey,"TelToIP_NoResource",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unDialFailed  = GetPrivateProfileInt(szMainKey,"TelToIP_DialFailed",0,infoFile);

	g_glbcallcnt.tel2ip_cnt.unRelCall  =	GetPrivateProfileInt(szMainKey,"TelToIP_RelCall",0,infoFile);
	
	g_glbcallcnt.tel2ip_cnt.unUnknown     = GetPrivateProfileInt(szMainKey,"TelToIP_Unknown",0,infoFile);

	g_glbcallcnt.tel2ip_cnt.unllTalkingTime = GetPrivateProfileInt(szMainKey, "TelToIP_TalkingTime", 0, infoFile);

	//IP2IP 数字网关增加SBC功能增加
	g_glbcallcnt.ip2ip_cnt.unTotalCall   = GetPrivateProfileInt(szMainKey,"IPToIP_Total",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unSuccess     = GetPrivateProfileInt(szMainKey,"IPToIP_Success",0,infoFile);

	g_glbcallcnt.ip2ip_cnt.unNorStit  =	GetPrivateProfileInt(szMainKey,"IPToIP_NorStit",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unBusy        = GetPrivateProfileInt(szMainKey,"IPToIP_Busy",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unNoAnswer    = GetPrivateProfileInt(szMainKey,"IPToIP_NoAnswer",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unCallFwd     = GetPrivateProfileInt(szMainKey,"IPToIP_CallFwd",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unRouteFailed = GetPrivateProfileInt(szMainKey,"IPToIP_RouteFailed",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unNoResource  = GetPrivateProfileInt(szMainKey,"IPToIP_NoResource",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unDialFailed  = GetPrivateProfileInt(szMainKey,"IPToIP_DialFailed",0,infoFile);

	g_glbcallcnt.ip2ip_cnt.unRelCall  =	GetPrivateProfileInt(szMainKey,"IPToIP_RelCall",0,infoFile);
	
	g_glbcallcnt.ip2ip_cnt.unUnknown     = GetPrivateProfileInt(szMainKey,"IPToIP_Unknown",0,infoFile);

	g_glbcallcnt.ip2ip_cnt.unllTalkingTime = GetPrivateProfileInt(szMainKey, "IPToIP_TalkingTime", 0, infoFile);

	for (pcm = 0; pcm < g_nMaxPcmNum; pcm++)
	{
		wsprintf(szSubKey,"IPToTel_PcmTotal%d",pcm);
		g_pcmCallCnt[pcm].unTotalCallOut = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_PcmTotal%d",pcm);
		g_pcmCallCnt[pcm].unTotalCallIn = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"IPToTel_PcmSuccess%d",pcm);
		g_pcmCallCnt[pcm].unSuccessCallOut = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_PcmSuccess%d",pcm);
		g_pcmCallCnt[pcm].unSuccessCallIn = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);		
		//+++START+++added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
		wsprintf(szSubKey, "IPToTel_PcmSuccess_Snmp%d", pcm);
		g_pcmCallCnt[pcm].unSuccessCallOut2 = GetPrivateProfileInt(szMainKey, szSubKey, 0, infoFile);
		wsprintf(szSubKey, "TelToIP_PcmSuccess_Snmp%d", pcm);
		g_pcmCallCnt[pcm].unSuccessCallIn2 = GetPrivateProfileInt(szMainKey, szSubKey, 0, infoFile);
		//+++ END+++ added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
	}
	//+++ start+++ added by gb for DS-42218
	strcpy(szSubKey,"SipTrunkNum");
	g_nSipCallCntNum = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
	for(sip =0;sip<g_nSipCallCntNum;sip++)
	{
		wsprintf(szSubKey,"RemoteAddr%d",sip);
		GetPrivateProfileString("SIPCALLCOUNT",szSubKey,"0.0.0.0",g_sipCallCnt[sip].szRemoteAddr,MAX_REMOTE_ADDRESS_LENGTH-1,infoFile);
		//+++ end+++ added by gb for DS-42218
		wsprintf(szSubKey,"IPToTel_SipCur%d",sip);
		g_sipCallCnt[sip].unCurCallOutNum = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipCur%d",sip);
		g_sipCallCnt[sip].unCurCallInNum = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"IPToTel_SipTotal%d",sip);
		g_sipCallCnt[sip].unTotalCallOut = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipTotal%d",sip);
		g_sipCallCnt[sip].unTotalCallIn = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"IPToTel_SipSuccess%d",sip);
		g_sipCallCnt[sip].unSuccessCallOut = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipSuccess%d",sip);
		g_sipCallCnt[sip].unSuccessCallIn = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);	
		wsprintf(szSubKey, "IPToTel_SipSuccessA%d", sip);
		g_sipCallCnt[sip].unSuccessCallOut2 = GetPrivateProfileInt("SIPCALLCOUNT", szSubKey, 0, infoFile);
		wsprintf(szSubKey, "TelToIP_SipSuccessA%d", sip);
		g_sipCallCnt[sip].unSuccessCallIn2 = GetPrivateProfileInt("SIPCALLCOUNT", szSubKey, 0, infoFile);
		//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		wsprintf(szSubKey,"IPToTel_SipTotalTalking%d",sip);
		g_sipCallCnt[sip].dwTotalCallOutTalking = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipTotalTalking%d",sip);
		g_sipCallCnt[sip].dwTotalCallInTalking =GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		wsprintf(szSubKey,"SipReceiveInviteNum%d",sip);
		g_sipCallCnt[sip].dwSipReceiveInviteNum = GetPrivateProfileInt("SIPCALLCOUNT",szSubKey,0,infoFile);
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
	}	
	

#if defined(SMG3064_FR)|| defined(SBO2000_FR)  || defined(SBC200) ||defined(SBC60)

	strcpy(szMainKey,"SIPCALLCOUNT3064");
	strcpy(szSubKey,"SipTrunkNum");
	g_nSipCallCntNum = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
	for(sip =0; sip<g_nSipCallCntNum; sip++)
	{
		wsprintf(szSubKey,"RemoteAddr%d",sip);
		GetPrivateProfileString(szMainKey,szSubKey,"0.0.0.0",g_sipCallCnt3064[sip].szRemoteAddr,MAX_REMOTE_ADDRESS_LENGTH-1,infoFile);
		wsprintf(szSubKey,"IPToTel_SipCur%d",sip);
		g_sipCallCnt3064[sip].unCurCallInNum = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipCur%d",sip);
		g_sipCallCnt3064[sip].unCurCallOutNum = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"IPToTel_SipTotal%d",sip);
		g_sipCallCnt3064[sip].unTotalCallIn = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipTotal%d",sip);
		g_sipCallCnt3064[sip].unTotalCallOut = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"IPToTel_SipSuccess%d",sip);
		g_sipCallCnt3064[sip].unSuccessCallIn = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipSuccess%d",sip);
		g_sipCallCnt3064[sip].unSuccessCallOut = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);

		wsprintf(szSubKey,"IPToTel_SipSuccessA%d",sip);
		g_sipCallCnt3064[sip].unSuccessCallIn2 = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TelToIP_SipSuccessA%d",sip);
		g_sipCallCnt3064[sip].unSuccessCallOut2 = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);

		wsprintf(szSubKey,"TotalCallSuccess%d",sip);
		g_sipCallCnt3064[sip].unTotalCallSuccess = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);
		wsprintf(szSubKey,"TotalCallTalking%d",sip);
		g_sipCallCnt3064[sip].ullTotalCallTalking = GetPrivateProfileInt(szMainKey,szSubKey,0,infoFile);

		g_sipCallCnt3064[sip].unTotalCallInSave = g_sipCallCnt3064[sip].unTotalCallIn;
		g_sipCallCnt3064[sip].unTotalCallOutSave = g_sipCallCnt3064[sip].unTotalCallOut;
		g_sipCallCnt3064[sip].unSuccessCallInSave = g_sipCallCnt3064[sip].unSuccessCallIn;
		g_sipCallCnt3064[sip].unSuccessCallOutSave = g_sipCallCnt3064[sip].unSuccessCallOut;
		g_sipCallCnt3064[sip].unSuccessCallInSave2 = g_sipCallCnt3064[sip].unSuccessCallIn2;
		g_sipCallCnt3064[sip].unSuccessCallOutSave2 = g_sipCallCnt3064[sip].unSuccessCallOut2;

		g_ChStateCount_total.nUsedCh = g_sipCallCnt3064[sip].unCurCallInNum + g_sipCallCnt3064[sip].unCurCallOutNum;
	}

#endif
}

//查询通道是否处于认证状态，并采取认证动作
int g_LastCh=0;
void UpdateAuthStatus()
{
	int i;
	int nServiceUnvailable = 0;
	DWORD ulAddr;
	DWORD dwTick = GetTickCount();
	for (i = g_LastCh; i < g_nMaxCh; i++)
	{
		PGWCH pgwCh = (PGWCH)&g_pchmng[i];
		PGWCH pgwBindCh = NULL;
		if (pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH)
		{
			char szcmd[256] = { 0 };
			if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
				NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				continue;
			}
#ifdef MARVELL_LINUX
			ulAddr = htonl(inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr));
#else
			ulAddr = inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr);
#endif
			if(nServiceUnvailable && g_RadiusConfig.nAccessIfNoReply)
			{//radius服务器无响应，先不认证
				NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
			}
			else
			{
				int nPcm = -1;
				nPcm = GetPcmByCh(pgwCh->nCh);
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x auth %s %s", pgwBindCh->szCallerId, pgwBindCh->szCalledId, nPcm, ulAddr, g_LocalSipIP, g_RadiusConfig.ShareSecret);
				sighandler_t old_handler;
				old_handler = signal(SIGCHLD, SIG_DFL);
				int res = system(szcmd);
				signal(SIGCHLD, old_handler);
				if (WEXITSTATUS(res) != 0)	//认证失败了
				{
					if(g_RadiusConfig.nAccessIfNoReply && WEXITSTATUS(res) == 2)
					{
						nServiceUnvailable = 1;
						NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
					}
					else
					{
						pgwCh->nFinRsn = FIN_RSN_RADIUS_AUTH_FAILED;
						CalcCallCnt(__LINE__, LINE_TYPE_IP, CNT_Unknown, pgwBindCh->nCh);
						NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					}
				}
				else
				{
					NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
				}
				if (GetTickCount() - dwTick > 5000 && !g_RadiusConfig.nAccessIfNoReply)	//本轮认证耗时超过5秒,直接跳出来！
				{
					break;
				}
			}
		}
	}
	g_LastCh = i%g_nMaxCh;
}

void *ProcessAuth(void *Ch)
{
	int nServiceUnvailable = 0;
	DWORD ulAddr;
	int nCh = *((int*)Ch);
	char szWarning[256] = {0};
	while(1)
	{
		PGWCH pgwCh = (PGWCH)&g_pchmng[nCh];
		PGWCH pgwBindCh = NULL;
		if (pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH || pgwCh->nState == GWS_IN_WAIT_RADIUS_AUTH)
		{
			char szcmd[256] = { 0 };
			if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
				NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				continue;
			}
#ifdef MARVELL_LINUX
			ulAddr = htonl(inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr));
#else
			ulAddr = inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr);
#endif
			if(nServiceUnvailable && g_RadiusConfig.nAccessIfNoReply)
			{//radius服务器无响应，先不认证
				if(pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH)
				{//IP->PSTN
					NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
				}
				else
				{//PSTN->IP
					NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
					NextStat(__LINE__, pgwCh, GWS_IN_WAIT_OUT_CALL);
				}
			}
			else
			{
				int nPcm = -1;
				int res;
				nPcm = GetPcmByCh(pgwCh->nCh);
				if(pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH)
					sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x auth %s %s", pgwBindCh->szCallerId, pgwBindCh->szCalledId, nPcm, ulAddr, g_LocalSipIP, g_RadiusConfig.ShareSecret);
				else
					sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x auth %s %s", pgwCh->szCallerId, pgwCh->szCalledId, nPcm, ulAddr, g_LocalSipIP, g_RadiusConfig.ShareSecret);

				for(int i=0; i<3; i++)
				{
					res = system(szcmd);
					if(res == -1)
						signal(SIGCHLD, SIG_DFL);
					else
						break;
				}

				if (WEXITSTATUS(res) != 0)	//认证失败了
				{
					if(g_RadiusConfig.nAccessIfNoReply && WEXITSTATUS(res) == 2)
					{
						nServiceUnvailable = 1;
						if(pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH)
						{//IP->PSTN
							NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
						}
						else
						{//PSTN->IP
							NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
							NextStat(__LINE__, pgwCh, GWS_IN_WAIT_OUT_CALL);
						}
						
					}
					else
					{
						pgwCh->nFinRsn = FIN_RSN_RADIUS_AUTH_FAILED;
						if(pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH)
							CalcCallCnt(__LINE__, LINE_TYPE_IP, CNT_Unknown, pgwBindCh->nCh);
						else
							CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwBindCh->nCh);
						NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
						sprintf(szWarning,"ERROR:Radius authentication failed,siptrunk(%s)!",pgwBindCh->szRemoteAddr);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
					}
				}
				else
				{
					if(pgwCh->nState == GWS_OUT_WAIT_RADIUS_AUTH)
					{//IP->PSTN
						NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
					}
					else
					{//PSTN->IP
						NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
						NextStat(__LINE__, pgwCh, GWS_IN_WAIT_OUT_CALL);
					}
				}
			}
		}
		
		usleep(16000);
	}
}

int GetOperatorInfo(char *phonenum)
{
	char *tmpnum = NULL;
	char szPrefix[5] = {0};
	int nPrefix = -1;
	if(phonenum == NULL)
		return CHINA_OTHER;
	if(phonenum[0] == '0')
		phonenum += 1;
	tmpnum = phonenum;
	strncpy(szPrefix,tmpnum,3);
	nPrefix = atoi(szPrefix);
	switch (nPrefix)
	{
	case 134:
	case 135:
	case 136:
	case 137:
	case 138:
	case 139:
	case 150:
	case 151:
	case 152:
	case 157:
	case 158:
	case 159:
	case 178:
	case 182:
	case 183:
	case 184:
	case 187:
	case 188:
	case 147:
		return CHINA_MOBILE;
	case 130:
	case 131:
	case 132:
	case 145:
	case 155:
	case 156:
	case 176:
	case 185:
	case 186:
		return CHINA_UNICOM;
	case 133:
	case 153:
	case 177:
	case 180:
	case 181:
	case 189:
		return CHINA_TELECOM;
	default:
		break;	
	}
	strncpy(szPrefix,tmpnum,4);
	nPrefix = atoi(szPrefix);
	switch (nPrefix)
	{
	case 1705:
		return CHINA_MOBILE;
	case 1709:
		return CHINA_UNICOM;
	case 1349:
	case 1700:
		return CHINA_TELECOM;
	default:
		return CHINA_OTHER;
	}
	return CHINA_OTHER;
}
extern ShaihaoInfo g_ShaihaoInfo[MAX_IP_CH_NUM];
int Writetofile(char *filename,char* info,int len,int flag)
{
	FILE* pFile = NULL;
	if(flag)
		pFile =	fopen(filename,"a+");
	else
		pFile = fopen(filename,"w+");
	if(pFile == NULL)
	{
		LogWrite(LOG_ERROR,"Writetofile %s failed to %s",info,filename);
		return -1;
	}
	fwrite(info,len,1,pFile);
	fclose(pFile);
	
	return 0;
}
#if	defined(SMG3064_SH)||defined(SR500)
//flag :0 表示从头写 1表示追加
int Writetobuf(int nTs, char* data, int len, int flag)
{
	if (flag) //追加
	{
		if (g_ShaihaoInfo[nTs].nRecordLen + len < MAX_SH_RECORD_TIME * 8000)
		{
			memcpy(g_ShaihaoInfo[nTs].ucRecordBuf + g_ShaihaoInfo[nTs].nRecordLen, data, len);
			g_ShaihaoInfo[nTs].nRecordLen += len;
		}
	}
	else
	{
		if (len < MAX_SH_RECORD_TIME * 8000)
		{
			memcpy(g_ShaihaoInfo[nTs].ucRecordBuf, data, len);
			g_ShaihaoInfo[nTs].nRecordLen = len;
		}
	}
	return 0;
}
#endif

int a_step[8] = {2,2,4,8,16,32,64,128};
int dea_table[8] = {1,33,66,132,264,528,1056,2112};
int demiu_table[8] = {0, 33, 99, 231, 495, 1023, 2079, 4191};
int TransUlawToLinear(unsigned char input)
{
	int flag,seg,level, out;

	if(input>0x7f) flag = 1;
	else           flag = 0;

	seg = 7-((input>>4)&0x07);
	level = 15-(input&0x0f);

	out = demiu_table[seg] + level*(2<<seg);
	if(flag) return out;
	return -out;
}

int TransAlawToLinear(unsigned char input)
{
	int flag,seg,level;
	int out;

	if(input>0x7f) flag = 1;
	else           flag = 0;

	input^=0x55;

	seg = (input>>4)&0x07;
	level = input&0x0f;

	out = dea_table[seg] + level*(a_step[seg]);
	if(flag) return out;
	return -out;
}
#if	defined(SMG3064_SH)||defined(SR500)
int	fPcm_AorULawConvertPcm16(char* pSourceFile, char* pTargetFile, int nVoiceFormat,int nTs)
{
	char	*pszData;
	short	*pnBuf;
	DWORD	i;
	DWORD	dwDataLen;
	FILE* 	pFileS = NULL;
	FILE*	pFileT = NULL;
	struct stat statbuf;
	dwDataLen = 0;
	
	if (nTs != -1) //转换内存
	{
		dwDataLen = g_ShaihaoInfo[nTs].nRecordLen;
		pFileT = fopen(pTargetFile, "w+");
		if (pFileT == NULL)
		{
			LogWrite(LOG_ERROR, "Open File(%s) fail!", pTargetFile);
			return -1;
		}
		pszData = (PCHAR)g_ShaihaoInfo[nTs].ucRecordBuf;
		pnBuf = (short *)malloc(dwDataLen * sizeof(short));

		for (i = 0; i < dwDataLen; i++)
		{
			if (nVoiceFormat == 6)	//Alaw
				pnBuf[i] = TransAlawToLinear((UCHAR)pszData[i]) * 8;
			else
				pnBuf[i] = TransUlawToLinear((UCHAR)pszData[i]) * 4;
		}

		fwrite(pnBuf, dwDataLen * 2, 1, pFileT);
		free(pnBuf);
		fclose(pFileT);
		return 1;
	}

	pFileS = fopen(pSourceFile,"r");
	if(pFileS == NULL)
	{
		LogWrite(LOG_ERROR, "Open File(%s) fail!", pSourceFile);
		return -1;
	}
	
	stat(pSourceFile,&statbuf);
	dwDataLen = statbuf.st_size;
	pFileT = fopen(pTargetFile,"w+");
	if(pFileT == NULL)
	{
		LogWrite(LOG_ERROR, "Open File(%s) fail!", pTargetFile);
		fclose(pFileS);
		return -1;
	}
	pszData = (PCHAR) malloc(dwDataLen * sizeof(char));
	pnBuf	= (short *)malloc(dwDataLen * sizeof(short));

	fread(pszData, dwDataLen, 1, pFileS);
	for(i=0; i < dwDataLen; i++)
	{
		if(nVoiceFormat == 6)	//Alaw
			pnBuf[i] = TransAlawToLinear((UCHAR)pszData[i]) * 8;
		else
			pnBuf[i] = TransUlawToLinear((UCHAR)pszData[i])*4;
	}
	fwrite(pnBuf,dwDataLen * 2,1,pFileT);
	free(pszData);
	free(pnBuf);
	fclose(pFileT);
	fclose(pFileS);
	return 1;
}
#endif

int pointsCount[MAX_IP_CH_NUM] = {0};

int engy0[MAX_IP_CH_NUM] = {0};
int engy1[MAX_IP_CH_NUM] = {0};
int engy2[MAX_IP_CH_NUM] = {0};

int carryStat[MAX_IP_CH_NUM] = {0}; //0 未发现语音 1发现语音
int engyFlag[MAX_IP_CH_NUM][2] = {0}; //能量标记0 只是用于计算能量值，计算时等于2。 能量标记1，用于标记能量计算的位置。

void RcvCarry(int ts, int data) 
{    
	int tmpdata;    
	pointsCount[ts]++;    
	tmpdata=abs(data);    
	engy2[ts]+=tmpdata;    
	if(pointsCount[ts]==256)       
	{       
		pointsCount[ts]=0;       
		engy2[ts]=engy2[ts]/256+20;                 
		if(engyFlag[ts][0]==2)       
		{          
			if (engy2[ts] / engy0[ts] >= 6 || (engy0[ts] > 500 && engy2[ts]>500)) //能量跳跃6倍或者能量平均值都大于500（准确检测到能量，提早开始筛号，正常也需要筛出来！）
			{
				carryStat[ts]=1; //检测到能量了，可以开始保存数据了
			}            
		}      
		else
		{
			engyFlag[ts][0]++;  //只是为了计数，统计了两个能量之后，开始计算它们之间的倍数！加到2之后，该值就不再变化，而是持续的计算能量点2与能量点0的倍数。
		}
		engy0[ts]=engy1[ts];       
		engy1[ts]=engy2[ts];       
		engy2[ts]=0;             
	} 

	return; 
}

#define MAX_WRITE_SIZE 8192
#define MAX_SAVE_SIZE 256*4
#ifdef SR500  //多定义一个干啥呢，不方便后面理解算法
char writebuf[MAX_IP_CH_NUM][MAX_WRITE_SIZE] = {0};
#else
char writebuf[MAX_IP_CH_NUM][MAX_WRITE_SIZE+1] = {0};
#endif
void *ProcessCarrydata(void *arg)
{
	int j;
	int i,pcm16;
	DWORD dwDataLen;
	
	while(1)
	{
#ifdef SR500
		for(i = 0; i < MAX_RTP_CHANNEL/2; i++)
#else
		for(i = 16; i < MAX_IP_CH_NUM; i++)
#endif
		{
			if(g_ShaihaoInfo[i].nState == 1)
			{
				dwDataLen = g_ShaihaoInfo[i].dwDataLen%MAX_WRITE_SIZE;
				if(engyFlag[i][1] == 0) //能量标记1还是0,需要继续计算能量，直到engyFlag[i][1]等于1，则停止计算
				{
					carryStat[i] = 0;

					if (g_ShaihaoInfo[i].nPos == dwDataLen) //没有新数据，直接跳过！
					{
						 continue; //继续下一个筛号通道
					}
					else if(g_ShaihaoInfo[i].nPos < dwDataLen)
					{
						for(j = g_ShaihaoInfo[i].nPos; j < dwDataLen; j++)
						{
							if ((UCHAR)writebuf[i][j] == 0)	//遇到0,说明现在是垃圾数据，不进行检测！
							{
								continue;
							}
							if(g_ShaihaoInfo[i].nVoiceFormat == 6)	//Alaw
								pcm16 = TransAlawToLinear((UCHAR)writebuf[i][j])*8;
							else
								pcm16 = TransUlawToLinear((UCHAR)writebuf[i][j])*4;
							RcvCarry(i,pcm16);
							if(carryStat[i] == 1)
							{
								g_ShaihaoInfo[i].nPos = j;
								g_ShaihaoInfo[i].dwStatetime = 0;
								engyFlag[i][1] = 1;	//标记为1，表示已经检测到能量点，
								break;
							}
						}
					}
					else
					{
#ifdef SR500
						for (j = g_ShaihaoInfo[i].nPos; j < MAX_WRITE_SIZE; j++)
#else
						for(j = g_ShaihaoInfo[i].nPos; j <= MAX_WRITE_SIZE; j++)
#endif
						{
							if ((UCHAR)writebuf[i][j] == 0)	//遇到0,说明现在是垃圾数据，不进行检测！
							{
								continue;
							}
							if(g_ShaihaoInfo[i].nVoiceFormat == 6)	//Alaw
								pcm16 = TransAlawToLinear((UCHAR)writebuf[i][j])*8;
							else
								pcm16 = TransUlawToLinear((UCHAR)writebuf[i][j])*4;
							RcvCarry(i,pcm16);
							if(carryStat[i] == 1)
							{
								g_ShaihaoInfo[i].nPos = j;
								g_ShaihaoInfo[i].dwStatetime = 0;
								engyFlag[i][1] = 1;	//标记为1，表示已经检测到能量点，
								break;
							}
						}

						//上一个循环没有检测到能量点
						if (engyFlag[i][1] == 0)
						{
							for (j = 0; j < dwDataLen; j++)
							{
								if ((UCHAR)writebuf[i][j] == 0)	//遇到0,说明现在是垃圾数据，不进行检测！
								{
									continue;
								}
								if (g_ShaihaoInfo[i].nVoiceFormat == 6)	//Alaw
									pcm16 = TransAlawToLinear((UCHAR)writebuf[i][j]) * 8;
								else
									pcm16 = TransUlawToLinear((UCHAR)writebuf[i][j]) * 4;
								RcvCarry(i, pcm16);
								if (carryStat[i] == 1)
								{
									g_ShaihaoInfo[i].nPos = j;
									g_ShaihaoInfo[i].dwStatetime = 0;
									engyFlag[i][1] = 1;	//标记为1，表示已经检测到能量点，
									break;
								}
							}
						}
					}

					if (engyFlag[i][1] == 0) //如果这个循环里没有检测到能量点，则追平指针，如果计算到了，则nPos不再变化！
					{
						g_ShaihaoInfo[i].nPos = dwDataLen;
						g_ShaihaoInfo[i].dwStatetime = 0;
					}
				}
			}
		}
		usleep(16000);
	}
}

#if	defined(SMG3064_SH)||defined(SR500)
void *ProcessRecvdata(void *arg)
{
	int i,fd,nLen = -1,invalidlen = 0;
	
	char recvbuf[1024] = { 0 }, tempbuf[MAX_WRITE_SIZE + 1] = { 0 };
	
	DWORD dwDataLen,dwSavePos;
	struct sockaddr_in servaddr,addr;
	int nSrcPort=0;
	int nMaxRecvBufLen = 1900 * 1024;
	char szResponse[64] = { 0 };

	unsigned int nRcvLen = sizeof(addr);
	if( (fd = socket(AF_INET, /*SOCK_STREAM*/SOCK_DGRAM, 0)) == -1 )
	{
	    printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
	    exit(0);
    }

	setsockopt(fd, SOL_SOCKET, SO_RCVBUF, (const char*)&nMaxRecvBufLen, sizeof(int));


	memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	
#ifdef SR500
	int port = 50000+((int)arg)*2; //分到两个线程接收数据！
#else
	int port = 50000;
#endif
    servaddr.sin_port = htons(port);
	
	memset(&addr,0,sizeof(addr));
	if( bind(fd, (struct sockaddr*)&servaddr, sizeof(servaddr)) == -1)
	{
	    printf("bind socket error: %s(errno: %d)\n",strerror(errno),errno);
	    close(fd);
	    exit(0);
    }
	while(1)
	{
		if((nLen = recvfrom(fd,recvbuf,sizeof(recvbuf),0,(struct sockaddr*)&addr,&nRcvLen)) > 0)
		{}
		else break;

#ifdef SR500 //SR500数据为OCT发来的RTP包，数据格式变了，需要适应！
		nSrcPort = ntohs(addr.sin_port); //来自于通道2/4,4/4,所以要计算出真正的通道号
		
		//源端口规定：
		//以SR500为例，SR500总共有1024个IP通道，也就是1024个RTP端口。
		//SR这边的RTP接收是从6000开始的，1024个端口的前1/4端口用来接收非alaw的原始RTP包，2/4的的端口用来接收前1/4经过OCT转码后的Alaw数据（本函数只能处理alaw或者ulaw数据）。
		//3/4范围的端口用来接收后一半非alaw的原始数据包，4/4处的同理。 
		//后续做了优化，可以让网关直接发送alaw数据到2/4和4/4处的端口号，1/4和3/4的基本上不转码时用不到。
		//延续到SR120，计划支持256路筛号，但是转码资源不够，只有128路。所以，这么分前128路支持转码，0-127端口用于接收数据，128-255用于筛号。
		//256-384不使用，384-512为后128路。



#if defined(SR120) //SR120总IP通道数为256，转码资源只有128路，为了最大支持筛号，前128路的筛号支持转码，后128路不支持转码。

		if (
			(nSrcPort >= (6000+(MAX_RTP_CHANNEL/4)*4)) 
			&& (nSrcPort < (6000+(MAX_RTP_CHANNEL/2)*4))
			) //2/4
		{
			i=(nSrcPort-(6000+(MAX_RTP_CHANNEL/4)*4))/4;
		}
		else if (
			(nSrcPort >= (6000+(MAX_RTP_CHANNEL/4*3)*4))
			&& (nSrcPort < (6000+(MAX_RTP_CHANNEL)*4))
			) //4/4
		{
			i=((nSrcPort-(6000+(MAX_RTP_CHANNEL/4*3)*4))/4)+MAX_RTP_CHANNEL/4;
		}
		else //不是alaw端口的包
		{
			continue;
		}
#else
		if (
			(nSrcPort >= (6000+(MAX_RTP_CHANNEL/4)*4)) 
			&& (nSrcPort < (6000+(MAX_RTP_CHANNEL/2)*4))
			) //2/4
		{
			i=(nSrcPort-(6000+(MAX_RTP_CHANNEL/4)*4))/4; //0-255
		}
		else if (
			(nSrcPort >= (6000+4096+(MAX_RTP_CHANNEL/4*3)*4))
			&& (nSrcPort < (6000+4096+(MAX_RTP_CHANNEL)*4))
			) //4/4
		{
			i=((nSrcPort-(6000+4096+(MAX_RTP_CHANNEL/4*3)*4))/4)+256; //256-511 
		}
		else //不是alaw端口的包
		{
			continue;
		}
#endif

		if (nLen != 172)	//收到什么奇怪的包了，忘记它吧
			continue;

		//SR500数据接收方式不同，所以，现在尝试采用更高效的接收算法。
		dwDataLen = g_ShaihaoInfo[i].dwDataLen; //注意：dwDataLen实际为上一次数据写的位置
		if(g_ShaihaoInfo[i].nState == 1) //开始根据能量点写文件
		{
			if(carryStat[i] == 1) //检测能量点
			{
				if(engyFlag[i][1] == 1) //检测到能量点了，把能量点前4包数据保留！
				{
					//记录下写文件的起始位置，下次越过该位置前，就要把数据写到文件里去
					if (g_ShaihaoInfo[i].nPos >= MAX_SAVE_SIZE) //能量点位置前数据够长，那把写位置直接移到前面
					{
						if(dwDataLen < (g_ShaihaoInfo[i].nPos-MAX_SAVE_SIZE) || dwDataLen > g_ShaihaoInfo[i].nPos)	//data指针远离这片空间
						{
							dwSavePos=g_ShaihaoInfo[i].nPos-MAX_SAVE_SIZE;
						}
						else //不巧，这片空间已经有数据被覆盖了！
						{
							dwSavePos=dwDataLen;	//那么说明整个缓冲区都是有效数据了！
						}
					}
					else //能量点前数据不够了，那么需要回退到尾部
					{
						if (dwDataLen > g_ShaihaoInfo[i].nPos || dwDataLen< (MAX_WRITE_SIZE-(MAX_SAVE_SIZE-g_ShaihaoInfo[i].nPos-1))) //data指针远离这片空间
						{
							dwSavePos=MAX_WRITE_SIZE-(MAX_SAVE_SIZE-g_ShaihaoInfo[i].nPos-1);
						}
						else  //不巧，这片空间已经有数据被覆盖了！
						{
							dwSavePos=dwDataLen;	//那么说明整个缓冲区都是有效数据了！
						}
					}

					//把当前有效数据写入文件，然后把data指针置为0，从头开始写数据,方便后面写文件。
					if (dwSavePos < dwDataLen) //保存起点在data指针前面，说明只需要保存这么点数据。
					{
						Writetobuf(i, writebuf[i]+dwSavePos, dwDataLen-dwSavePos, g_ShaihaoInfo[i].nFlag);
						if (g_ShaihaoInfo[i].nFlag == 0)
							g_ShaihaoInfo[i].nFlag = 1;
					}
					else //data指针在保存点一起或者前面，说明保存点开始，到data指针结束，都要保存！
					{
						//写尾部
						Writetobuf(i, writebuf[i]+dwSavePos, MAX_WRITE_SIZE-dwSavePos, g_ShaihaoInfo[i].nFlag);
						if (g_ShaihaoInfo[i].nFlag == 0)
							g_ShaihaoInfo[i].nFlag = 1;

						//写头部
						Writetobuf(i, writebuf[i], dwDataLen, g_ShaihaoInfo[i].nFlag);
						if (g_ShaihaoInfo[i].nFlag == 0)
							g_ShaihaoInfo[i].nFlag = 1;
					}

					dwDataLen=0;	//好了，上面已经把有效数据写完了，缓冲区可以从0开始了！

					engyFlag[i][1] = 2; //上次写的位置标记好了
				}
			}
			else if (g_ShaihaoInfo[i].dwStatetime > 40000)
			{
				printf("ts %d 40s can't detect engy\n", i);
				g_ShaihaoInfo[i].nResult = 0;

				RecordShModuleInfo(i);

				sprintf(szResponse, "SREP%d:%d:%d:%d", g_ShaihaoInfo[i].nCh, i, 0, g_ShaihaoInfo[i].nBindCh);
				if (sendto(g_Cmdfd, szResponse, strlen(szResponse) + 1,
					0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in))  < 0)
				{
					LogWrite(LOG_WARNING, "send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
				}
				g_ShaihaoInfo[i].nState = 4;
				g_ShaihaoInfo[i].dwStatetime = 0;
			}


			//将数据写入缓冲区
			if (dwDataLen + 160 < (MAX_WRITE_SIZE-1))	//缓冲区还不会满，那么写吧
			{
				memcpy(writebuf[i] + dwDataLen, recvbuf + 12, 160);
				dwDataLen += 160;
				//还没到越界的时候，那么不写文件
			}
			else //要越界了
			{
				//把尾部填满
				memcpy(writebuf[i] + dwDataLen, recvbuf + 12, MAX_WRITE_SIZE - dwDataLen);

				if (carryStat[i] == 1 && engyFlag[i][1] == 2) //检测到能量点,规整好，且发生越界的时候，写文件！
				{
					Writetobuf(i, writebuf[i], MAX_WRITE_SIZE, g_ShaihaoInfo[i].nFlag);
					if (g_ShaihaoInfo[i].nFlag == 0)
						g_ShaihaoInfo[i].nFlag = 1;
				}
				//把剩下的填到头部
				memcpy(writebuf[i], recvbuf + (12 + (MAX_WRITE_SIZE - dwDataLen)), 160 - (MAX_WRITE_SIZE - dwDataLen));
				dwDataLen = 160 - (MAX_WRITE_SIZE - dwDataLen) - 1;
			}


			g_ShaihaoInfo[i].dwDataLen=dwDataLen;
		}
		else if (g_ShaihaoInfo[i].nState == 2) //录音时间到，写文件即将结束
		{
			if (dwDataLen > 0) //缓冲区还有剩余数据，当前包不要了
			{
				Writetobuf(i, writebuf[i], dwDataLen + 1, g_ShaihaoInfo[i].nFlag);
			}

			g_ShaihaoInfo[i].nState = 3;
			g_ShaihaoInfo[i].dwStatetime = 0;
			carryStat[i] = 0;
			engyFlag[i][0] = 0;
			engyFlag[i][1] = 0;
		}

#else
		if (ntohs(addr.sin_port) != 50000 || nLen > MAX_IP_CH_NUM)
			continue;
		for (i = 16; i < nLen; i++)	//没有从0开始因为0-15为同步时隙
		{
			dwDataLen = g_ShaihaoInfo[i].dwDataLen%MAX_WRITE_SIZE;
			if(g_ShaihaoInfo[i].nState == 1)
			{
				writebuf[i][dwDataLen] = recvbuf[i];

				if(carryStat[i] == 1)
				{
					if(engyFlag[i][1] == 1) //检测到能量点了，把能量点前4包数据保留！
					{
						dwSavePos = g_ShaihaoInfo[i].nPos+1;
						if(dwSavePos >= MAX_SAVE_SIZE)	//判断能量点的位置是否在buf的头部
						{
							invalidlen = dwSavePos - MAX_SAVE_SIZE;
							if(dwDataLen >= g_ShaihaoInfo[i].nPos) //判断当前收到的点与能量点是否分布在buf的两头
							{
								memmove(writebuf[i],writebuf[i]+invalidlen,MAX_SAVE_SIZE+dwDataLen-g_ShaihaoInfo[i].nPos);
								dwDataLen = MAX_SAVE_SIZE+dwDataLen-g_ShaihaoInfo[i].nPos-1;
							}
							else
							{
								if (dwDataLen < invalidlen) //如果data当前在无效区，那么需要把这一点点data移到后面去。
								{
									memcpy(tempbuf, writebuf[i], dwDataLen + 1);
									memmove(writebuf[i], writebuf[i] + invalidlen, MAX_WRITE_SIZE - invalidlen); //整体向前移动，干掉无效区
									memcpy(writebuf[i] + (MAX_WRITE_SIZE - invalidlen), tempbuf, dwDataLen + 1);
									dwDataLen = MAX_WRITE_SIZE - invalidlen + dwDataLen;
								}
								else //要把整个缓冲区排序，后面马上要写文件了
								{
									memcpy(tempbuf, writebuf[i], dwDataLen + 1);
									memmove(writebuf[i], writebuf[i] + (dwDataLen + 1), MAX_WRITE_SIZE - (dwDataLen + 1)); //整体向前移动
									memcpy(writebuf[i] + (MAX_WRITE_SIZE - (dwDataLen + 1)), tempbuf, dwDataLen + 1);
									dwDataLen = MAX_WRITE_SIZE - 1;
								}
							}
						}
						else
						{
							invalidlen = MAX_WRITE_SIZE + dwSavePos - MAX_SAVE_SIZE;
							memcpy(tempbuf,writebuf[i]+invalidlen,MAX_SAVE_SIZE-dwSavePos);
							memcpy(tempbuf+MAX_SAVE_SIZE-dwSavePos,writebuf[i],dwDataLen+1); //将datalen之前的有效数据都拷贝到tempbuf

							memcpy(writebuf[i],tempbuf,MAX_SAVE_SIZE+dwDataLen+1-dwSavePos);
							memset(tempbuf,0,sizeof(tempbuf));
							dwDataLen = MAX_SAVE_SIZE+dwDataLen-g_ShaihaoInfo[i].nPos-1;
						}
						g_ShaihaoInfo[i].dwDataLen = dwDataLen;
						engyFlag[i][1] = 2; //规整缓冲区的动作只做一次哦！
					}
					if(dwDataLen+1 == MAX_WRITE_SIZE)
					{
						Writetobuf(i, writebuf[i], dwDataLen + 1, g_ShaihaoInfo[i].nFlag);
						memset(writebuf[i],0,sizeof(writebuf[i]));
						if(g_ShaihaoInfo[i].nFlag == 0)
							g_ShaihaoInfo[i].nFlag = 1;
					}
				}
				else if(g_ShaihaoInfo[i].dwStatetime > 40000)
				{
					printf("[%s %d] ts %d 40s can't detect engy\n", __FILE__, __LINE__, i);
					g_ShaihaoInfo[i].nResult = 0;

					RecordShModuleInfo(i);

					sprintf(szResponse, "SREP%d:%d:%d:%d", g_ShaihaoInfo[i].nCh, i, 0, g_ShaihaoInfo[i].nBindCh);
					if (sendto(g_Cmdfd, szResponse, strlen(szResponse) + 1,
						0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in))  < 0)
					{
						LogWrite(LOG_WARNING, "send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
					}
					g_ShaihaoInfo[i].nState = 4;
					g_ShaihaoInfo[i].dwStatetime = 0;
				}
				g_ShaihaoInfo[i].dwDataLen ++;
			}
			else if(g_ShaihaoInfo[i].nState == 2)
			{
				if(dwDataLen > 0)
				{
					writebuf[i][dwDataLen] = recvbuf[i];
					Writetobuf(i, writebuf[i], dwDataLen + 1, g_ShaihaoInfo[i].nFlag);
					memset(writebuf[i],0,sizeof(writebuf[i]));
					g_ShaihaoInfo[i].dwDataLen ++;
				}
				g_ShaihaoInfo[i].nState = 3;
				g_ShaihaoInfo[i].dwStatetime = 0;
				carryStat[i] = 0;
				engyFlag[i][0] = 0;
				engyFlag[i][1] = 0;
			}
		}
#endif
	}
	close(fd);
}
#endif

int g_StartShai = 0;
void *ProcessRecvcmd(void *arg)
{
	int i,nLen = -1;
	char recvbuf[1024]={0};
	struct sockaddr_in servaddr,addr;
	unsigned int nRcvLen = sizeof(addr);
	int nTs,nCh,nOperator,nResult,nVoiceFormat,nBindCh;
	int nCurrPayload, nRtpPayload, nPtime, nAmrAlign;
	char szCalledId[PHONE_NO_LENGTH];	//被叫号码
	char *pstr = NULL;
	char szResponse[64] = {0};
	if( (g_Cmdfd = socket(AF_INET, SOCK_DGRAM, 0)) == -1 ){
	    printf("create socket error: %s(errno: %d)\n",strerror(errno),errno);
	    exit(0);
    }
	memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
	int port = g_nLocalPort+4;
    servaddr.sin_port = htons(port);
	
	addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
	addr.sin_port = htons(port);
	addr.sin_family = AF_INET;

	printf("shaihaoaddr=%s,port=%d\n",g_globalrule.szShaihaoAddr,port);

	if( bind(g_Cmdfd, (struct sockaddr*)&servaddr, sizeof(servaddr)) == -1)
	{
	    printf("bind socket error: %s(errno: %d)\n",strerror(errno),errno);
	    close(g_Cmdfd);
	    exit(0);
    }
	g_StartShai = 1;
	while(1)
	{
		if((nLen = recvfrom(g_Cmdfd,recvbuf,sizeof(recvbuf),0,(struct sockaddr*)&addr,&nRcvLen)) > 0)
		{}
		else break;

		pstr = recvbuf;
		char *pSrcIP = inet_ntoa(addr.sin_addr);
		int  nSrcPort = ntohs(addr.sin_port);

		if(ntohs(addr.sin_port) != port)
			continue;

		if(nLen < 4)
		{
			LogWrite(LOG_WARNING,"recv commond too short(%d:%s) from %s:%d", nLen,recvbuf,pSrcIP,nSrcPort);
			memset(recvbuf,0,sizeof(recvbuf));
			memset(&addr,0,sizeof(addr));
			continue;
		}
		
		LogWrite(LOG_INFO, "recv cmd %s from %s:%d\n", pstr, pSrcIP, nSrcPort);
		
#if defined(SMG3064_MO)||defined(SH_SUPPORT)
		PGLOBALCALLCOUNTSH_ITEM pCallCnt = NULL;
		pCallCnt = &g_glbcallcnt.shInfo_cnt;
		time_t rawTime;
		if(strncmp(pstr,"SRSTCB",6) == 0)
		{
			pstr += 6;
			sscanf(pstr,"%d:%d:%d",&nCh,&nTs,&nBindCh);
			PGWCH pgwCh = (PGWCH)&g_pchmng[nCh];
			PGWCH pgwBindCh = NULL;
			if (pgwCh->nState == GWS_OUT_START_SHAIHAO && pgwCh->nBindCh == nBindCh)
			{
				if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					continue;
				}
				pgwBindCh->nShaihaoResult = 0;
				NextStat(__LINE__, pgwCh, GWS_OUT_WAIT_SHAIHAO);
				pCallCnt->unTotalNum ++;
				gettimeofday(&pgwCh->stShStartTime, NULL); 
			}
		}
		else if(strncmp(pstr,"SRPR",4) == 0) //回铃音和彩铃检测器有结果，1 彩铃 2回铃音
		{
			pstr += 4;
			sscanf(pstr,"%d:%d:%d:%d",&nCh,&nTs,&nResult,&nBindCh);
			PGWCH pgwCh = (PGWCH)&g_pchmng[nCh];
			PGWCH pgwBindCh = NULL;

			if (pgwCh->nState == GWS_OUT_WAIT_SHAIHAO && pgwCh->nBindCh == nBindCh)
			{
				if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					continue;
				}

				//呼入测试必须是回复过183，当筛号结果正常时才发送183！
				//并且需要开启发送181/182的开关
				if (pgwBindCh->nState == GWS_IN_WAIT_OUT_CONNECT && 1 == g_globalrule.nSend181or182) 
				{
					if (nResult == 1) //彩铃回复181,1是彩铃，2是回铃
					{
						CtiSetKB(pgwBindCh->nCh,6); //回复181
						LogWrite(LOG_INFO, "ch=%04d send 181 line %d", pgwBindCh->nCh, __LINE__);
					}
					else
					{
						CtiSetKB(pgwBindCh->nCh,7);  //回复182
						LogWrite(LOG_INFO, "ch=%04d send 182 line %d", pgwBindCh->nCh, __LINE__);
					}
				}
				
			}
		}
		else if(strncmp(pstr,"SREP",4) == 0)
		{
			pstr += 4;
			sscanf(pstr,"%d:%d:%d:%d",&nCh,&nTs,&nResult,&nBindCh);
			PGWCH pgwCh = (PGWCH)&g_pchmng[nCh];
			PGWCH pgwBindCh = NULL;
			gettimeofday(&pgwCh->stShEndTime, NULL);
			sprintf(szResponse,"SREPCB%d:%d:%d",nCh,nTs,nBindCh);
			if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
					0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in)) < 0)
			{
				LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
			}
			if (pgwCh->nState == GWS_OUT_WAIT_SHAIHAO && pgwCh->nBindCh == nBindCh)
			{
				NextStat(__LINE__, pgwCh, GWS_OUT_END_SHAIHAO);
				if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					continue;
				}
				if(nResult < 24)
				{
					pgwBindCh->nHangupRzn = g_ShaihaoConfig.nRelation[nResult];
					pgwBindCh->nShaihaoResult = nResult;
				}
				else
				{
					pgwBindCh->nHangupRzn = 0;
					pgwBindCh->nShaihaoResult = 0;
				}

#ifdef SH_SUPPORT	//需要停止RTP转发
				LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
					pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0, __LINE__);

				SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0);
#endif
				if(pgwBindCh->nHangupRzn != 0)  //筛出非正常的被叫状态，那么进行挂机动作！同时回复设置的sip拆线原因值。
				{
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
				else //正常状态，那么回复一个183，带个正常的原因。
				{
					//呼入测试必须是回复过183，当筛号结果正常时才发送183！
					//开启发送181/182开关
					if (pgwBindCh->nState == GWS_IN_WAIT_OUT_CONNECT && 1 == g_globalrule.nSend181or182) 
					{
						CtiSetKB(pgwBindCh->nCh,8);  //183 带上Reason字段
						LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwBindCh->nCh, __LINE__);
					}
				}


				memset(pgwCh->szResult, 0, sizeof(pgwCh->szResult));
				switch (nResult)
				{    
					case 0:
						pCallCnt->unTelNornmal++;
						strcpy(pgwCh->szResult, "正常");
						break;
					case 1:
						pCallCnt->unVacantNum++;
						strcpy(pgwCh->szResult, "空号");
						break;
					case 2:
						pCallCnt->unShutDown++;
						strcpy(pgwCh->szResult, "关机");
						break;
					case 3:
						pCallCnt->unMachineHalt++;
						strcpy(pgwCh->szResult, "停机");
						break;
					case 4:
						pCallCnt->unCallng++;
						strcpy(pgwCh->szResult, "正在通话");
						break;
					case 5:
						pCallCnt->unAnswerNo++;
						strcpy(pgwCh->szResult, "无人接听");
						break;
					case 6:
						pCallCnt->unWrongNum++;
						strcpy(pgwCh->szResult, "号码有误");
						break;
					case 7:
						pCallCnt->unOverDueNum++;
						strcpy(pgwCh->szResult, "号码过期");
						break;
					case 8:
						pCallCnt->unConnectNo++;
						strcpy(pgwCh->szResult, "无法接通");
						break;
					case 9:
						pCallCnt->unUserBusy++;
						strcpy(pgwCh->szResult, "用户忙");
						break;
					case 10:
						pCallCnt->unStopSvr++;
						strcpy(pgwCh->szResult, "暂停服务");
						break;
					case 11:
						pCallCnt->unCallWaite++;
						strcpy(pgwCh->szResult, "呼叫等待");
						break;
					case 12:
						pCallCnt->unCallrReminde++;
						strcpy(pgwCh->szResult, "来电提醒");
						break;
					case 13:
						pCallCnt->unAnsNo++;
						strcpy(pgwCh->szResult, "不方便接听");
						break;
					case 14:
						pCallCnt->unDisturbNo++;
						strcpy(pgwCh->szResult, "免打扰");
						break;
					case 15:
						pCallCnt->unLocalNum++;
						strcpy(pgwCh->szResult, "本地号码");
						break;
					case 16:
						pCallCnt->unForeignNum++;
						strcpy(pgwCh->szResult, "外地号码");
						break;
					case 17:
						pCallCnt->unSuccBeforeNo++;
						strcpy(pgwCh->szResult, "呼叫前转不成功");
						break;
					case 18:
						pCallCnt->unLineBusy++;
						strcpy(pgwCh->szResult, "线路忙");
						break;
					default:
						strcpy(pgwCh->szResult, "未知");
						pCallCnt->unOther++;
						break;
				}
#if !defined(SBO2000_MO) && !defined(SBO2000_FR) && !defined(SR500) 
				RecordCallInfoSh(pgwCh, true);
#endif
				pCallCnt->unFinshNum ++; 
			}
		}

#elif defined(SMG3064_SH)||defined(SR500)
		if(strncmp(pstr,"SRST",4) == 0)
		{
			pstr += 4;
#ifdef SR500

			//统计当前进行筛号路数
			int nTotalWorking=0;
			int nTotalSessionWorking=0;
			for(i=0;i<MAX_RTP_CHANNEL/2;i++)
			{
				if (g_ShaihaoInfo[i].nState !=0)
				{
					nTotalWorking++;
				}

				if (g_ShaihaoInfo[i].nStartSession !=0)
				{
					nTotalSessionWorking++;
				}
			}

			if (nTotalWorking >= g_nSr500MaxChNum) //当前路数已经超过授权数，直接回复一个cb，让远端能够继续下去，但是本端什么都不干
			{
				sprintf(szResponse,"SRSTCB%d:%d:%d",nCh,nTs,nBindCh);
				if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
					0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
				{
					LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
				}

				LogWrite(LOG_WARNING,"shaihao ch reach max working %d ,total %d!", nTotalWorking, g_nSr500MaxChNum);

				continue; //死循环不能退出，必须continue
			}

			if (nTotalSessionWorking >= 200) //当前session的数量已经超过1半了，再加就会承受不了了，放弃吧。
			{
				sprintf(szResponse,"SRSTCB%d:%d:%d",nCh,nTs,nBindCh);
				if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
					0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
				{
					LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
				}

				LogWrite(LOG_WARNING,"shaihao total session create will reach max cpu resource %d", nTotalSessionWorking);

				continue; //死循环不能退出，必须continue
			}


			sscanf(pstr,"%d:%d:%d:%d:%d:%d:%d:%d:%d:%s",&nCh,&nTs,&nOperator,&nVoiceFormat,&nBindCh,&nCurrPayload, &nRtpPayload, &nPtime, &nAmrAlign,szCalledId);

			if (-1 == nTs)
			{
				sprintf(szResponse,"SRSTCB%d:%d:%d",nCh,nTs,nBindCh);
				if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
					0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
				{
					LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
				}

				LogWrite(LOG_WARNING,"nTs is (%d)! continue!", nTs);

				continue; //死循环不能退出，必须continue

			}

			if(nCurrPayload == 0) //除了ulaw的包设置外，其他都用alaw模式。
			{
				nVoiceFormat=7; //ulaw
			}
			else
			{
				nVoiceFormat=6;	//alaw
			}

			if (nCurrPayload == 8 || nCurrPayload == 0)
			{
				//do nothing
			}
			else
			{
				if(g_ShaihaoInfo[nTs].nStartSession == 0)
				{
#if defined(SR120)
					//将IP通道绑定好，然后开启rtp session，前一半通道使用远端rtp参数开启，后一半通道使用alaw开启，开启后，驱动应该能够自动进行connect！
					//这些参数传递到a3处理。
					if (nTs < MAX_RTP_CHANNEL/4) //远端0-128支持转码绑定
					{
						CtiSetIPOctId(nTs,nTs+(MAX_RTP_CHANNEL/4));

						SsmSipSessionAndBind(nTs,nCurrPayload, nRtpPayload, nPtime, nAmrAlign,g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000+nTs*4, 1);
						SsmSipSessionAndBind(nTs+(MAX_RTP_CHANNEL/4),8, 8, 20, 0,0, NULL, 0, 1);
					}
					else //不支持！
					{
						//CtiSetIPOctId(nTs+(MAX_RTP_CHANNEL/4),nTs+(MAX_RTP_CHANNEL/2));
						//SsmSipSessionAndBind(nTs+(MAX_RTP_CHANNEL/4),nCurrPayload, nRtpPayload, nPtime, nAmrAlign,g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000+(nTs+(MAX_RTP_CHANNEL/4))*4+4096, 1);
						//SsmSipSessionAndBind(nTs+(MAX_RTP_CHANNEL/2),8, 8, 20, 0,0, NULL, 0, 1);
					}
#else
					//将IP通道绑定好，然后开启rtp session，前一半通道使用远端rtp参数开启，后一半通道使用alaw开启，开启后，驱动应该能够自动进行connect！
					//这些参数传递到a3处理。
					if (nTs < MAX_RTP_CHANNEL/4) //远端0-255绑定到->本端0-512通道
					{
						CtiSetIPOctId(nTs,nTs+(MAX_RTP_CHANNEL/4));

						SsmSipSessionAndBind(nTs,nCurrPayload, nRtpPayload, nPtime, nAmrAlign,g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000+nTs*4, 1);
						SsmSipSessionAndBind(nTs+(MAX_RTP_CHANNEL/4),8, 8, 20, 0,0, NULL, 0, 1);
					}
					else //远端256-512绑定到->本端512-1023通道的
					{
						CtiSetIPOctId(nTs+(MAX_RTP_CHANNEL/4),nTs+(MAX_RTP_CHANNEL/2));
						SsmSipSessionAndBind(nTs+(MAX_RTP_CHANNEL/4),nCurrPayload, nRtpPayload, nPtime, nAmrAlign,g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000+(nTs+(MAX_RTP_CHANNEL/4))*4+4096, 1);
						SsmSipSessionAndBind(nTs+(MAX_RTP_CHANNEL/2),8, 8, 20, 0,0, NULL, 0, 1);
					}
#endif
					g_ShaihaoInfo[nTs].nStartSession = 1;
				}
			}

			g_ShaihaoInfo[nTs].nLastSeq = 0;
			g_ShaihaoInfo[nTs].nLastSSRC = 0;


#else
			sscanf(pstr,"%d:%d:%d:%d:%d:%s",&nCh,&nTs,&nOperator,&nVoiceFormat,&nBindCh,szCalledId);
#endif
			g_ShaihaoInfo[nTs].nCh = nCh;
			g_ShaihaoInfo[nTs].nBindCh = nBindCh;
			g_ShaihaoInfo[nTs].nState = 1;
			g_ShaihaoInfo[nTs].nFlag = 0;
			g_ShaihaoInfo[nTs].nOperator = nOperator;
			g_ShaihaoInfo[nTs].nVoiceFormat = nVoiceFormat;
			g_ShaihaoInfo[nTs].dwStatetime = 0;
			g_ShaihaoInfo[nTs].dwDataLen = 0;
			g_ShaihaoInfo[nTs].nPos = 0;
			g_ShaihaoInfo[nTs].nResult = -1;
			strcpy(g_ShaihaoInfo[nTs].szCalledId,szCalledId);
			memset(g_ShaihaoInfo[nTs].szSRResult,0,sizeof(g_ShaihaoInfo[nTs].szSRResult));
			memset(g_ShaihaoInfo[nTs].szSRFileName,0,sizeof(g_ShaihaoInfo[nTs].szSRFileName));

			//相关变量需要初始化！
			pointsCount[nTs]=0;
			engy0[nTs]=0;
			engy1[nTs]=0;
			engy2[nTs]=0;
			carryStat[nTs] = 0;
			engyFlag[nTs][0] = 0;
			engyFlag[nTs][1] = 0;
			g_ShaihaoInfo[nTs].nRecordLen = 0;

			sprintf(szResponse,"SRSTCB%d:%d:%d",nCh,nTs,nBindCh);
			if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
					0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
			{
				LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", pSrcIP, nSrcPort, WSAGetLastError());
			}
		}
		else if(strncmp(pstr,"SREPCB",6) == 0)
		{
			pstr += 6;
			sscanf(pstr,"%d:%d:%d",&nCh,&nTs,&nBindCh);
			g_ShaihaoInfo[nTs].nCh = -1;
			g_ShaihaoInfo[nTs].nBindCh = -1;
			g_ShaihaoInfo[nTs].nState = 0;
			g_ShaihaoInfo[nTs].nFlag = 0;
			g_ShaihaoInfo[nTs].nPos = 0;
			g_ShaihaoInfo[nTs].nOperator = CHINA_OTHER;
			g_ShaihaoInfo[nTs].nVoiceFormat = 6;
			g_ShaihaoInfo[nTs].nResult = -1;
			g_ShaihaoInfo[nTs].dwStatetime = 0;
			g_ShaihaoInfo[nTs].dwDataLen = 0;
			//相关变量需要初始化！
			pointsCount[nTs]=0;
			engy0[nTs]=0;
			engy1[nTs]=0;
			engy2[nTs]=0;
			carryStat[nTs] = 0;
			engyFlag[nTs][0] = 0;
			engyFlag[nTs][1] = 0;
			g_ShaihaoInfo[nTs].nRecordLen = 0;
		}
		else if(strncmp(pstr,"SREL",4) == 0)
		{
			pstr += 4;
			sscanf(pstr,"%d:%d:%d",&nCh,&nTs,&nBindCh);
			
			LogWrite(LOG_INFO,"ShaiHao nTs=%d,operator=%d,recordlen=%d(%fs),State=%d,StateTime=%d,carryStat=%d",nTs,g_ShaihaoInfo[nTs].nOperator,g_ShaihaoInfo[nTs].nRecordLen,((float)g_ShaihaoInfo[nTs].nRecordLen)/8000,g_ShaihaoInfo[nTs].nState,g_ShaihaoInfo[nTs].dwStatetime,carryStat[nTs]);

			g_ShaihaoInfo[nTs].nCh = -1;
			g_ShaihaoInfo[nTs].nBindCh = -1;
			g_ShaihaoInfo[nTs].nState = 0;
			g_ShaihaoInfo[nTs].nFlag = 0;
			g_ShaihaoInfo[nTs].nPos = 0;
			g_ShaihaoInfo[nTs].nOperator = CHINA_OTHER;
			g_ShaihaoInfo[nTs].nVoiceFormat = 6;
			g_ShaihaoInfo[nTs].nResult = -1;
			g_ShaihaoInfo[nTs].dwStatetime = 0;
			g_ShaihaoInfo[nTs].dwDataLen = 0;
			//相关变量需要初始化！
			pointsCount[nTs] = 0;
			engy0[nTs] = 0;
			engy1[nTs] = 0;
			engy2[nTs] = 0;
			carryStat[nTs] = 0;
			engyFlag[nTs][0] = 0;
			engyFlag[nTs][1] = 0;
			g_ShaihaoInfo[nTs].nRecordLen = 0;

#ifdef SR500
			//收到停止筛号命令
			if (g_ShaihaoInfo[nTs].nStartSession == 1)
			{
				if (nTs < MAX_RTP_CHANNEL / 4) //远端0-255绑定到->本端0-512通道
				{
					SsmSipSessionAndBind(nTs, 0, 0, 0, 0, 0, NULL, 0, 0);
					SsmSipSessionAndBind(nTs + (MAX_RTP_CHANNEL / 4), 0, 0, 0, 0, 0, NULL, 0, 0);
				}
				else //远端256-512绑定到->本端512-1023通道的
				{
					SsmSipSessionAndBind(nTs + (MAX_RTP_CHANNEL / 4), 0, 0, 0, 0, 0, NULL, 0, 0);
					SsmSipSessionAndBind(nTs + (MAX_RTP_CHANNEL / 2), 0, 0, 0, 0, 0, NULL, 0, 0);
				}
				g_ShaihaoInfo[nTs].nStartSession = 0;
			}
#endif

		}
#endif
		memset(recvbuf, 0, sizeof(recvbuf));
	}
	close(g_Cmdfd);
}
void *ProcessSettime(void *arg)
{
	int nTs;
	DWORD dwTime;
	struct sockaddr_in addr;
	char szResponse[64] = {0};
	memset(&addr, 0, sizeof(addr));
	int port = g_nLocalPort+4;
	addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
	addr.sin_port = htons(/*g_nLocalPort+2*/port);
	addr.sin_family = AF_INET;
	while(1)
	{
		if(g_Cmdfd == -1)
			continue;
#ifdef SR500
		for(nTs = 0; nTs < MAX_RTP_CHANNEL/2; nTs++)
#else
		for(nTs = 16; nTs < MAX_IP_CH_NUM; nTs++)
#endif
		{
			dwTime = GetRunCount();
			g_ShaihaoInfo[nTs].dwStatetime += dwTime - g_ShaihaoInfo[nTs].dwTime;
			g_ShaihaoInfo[nTs].dwTime = dwTime;

			if(g_ShaihaoInfo[nTs].nState == 1)
			{
				if (g_ShaihaoInfo[nTs].nRecordLen > g_ShaihaoConfig.nRectime * 8000) //录音数据长度超过设定长度
				{
					g_ShaihaoInfo[nTs].nState = 2;
					g_ShaihaoInfo[nTs].dwStatetime = 0;
				}
			}
			else if(g_ShaihaoInfo[nTs].nState == 4)
			{
				if(g_ShaihaoInfo[nTs].dwStatetime > 2000)	//超过2s状态还没切换就需要自己切换回去
				{
					printf("too long recv response,auto change self\n");
					g_ShaihaoInfo[nTs].nCh = -1;
					g_ShaihaoInfo[nTs].nBindCh = -1;
					g_ShaihaoInfo[nTs].nState = 0;
					g_ShaihaoInfo[nTs].nFlag = 0;
					g_ShaihaoInfo[nTs].nPos = 0;
					g_ShaihaoInfo[nTs].nOperator = CHINA_OTHER;
					g_ShaihaoInfo[nTs].nVoiceFormat = 6;
					g_ShaihaoInfo[nTs].nResult = -1;
					g_ShaihaoInfo[nTs].dwStatetime = 0;
					g_ShaihaoInfo[nTs].dwDataLen = 0;
					//相关变量需要初始化！
					pointsCount[nTs] = 0;
					engy0[nTs] = 0;
					engy1[nTs] = 0;
					engy2[nTs] = 0;
					carryStat[nTs] = 0;
					engyFlag[nTs][0] = 0;
					engyFlag[nTs][1] = 0;
					g_ShaihaoInfo[nTs].nRecordLen = 0;
				}
				else if(g_ShaihaoInfo[nTs].dwStatetime > 1000)	//超过1s状态还没切换就需要继续发送
				{
					sprintf(szResponse,"SREP%d:%d:%d:%d",g_ShaihaoInfo[nTs].nCh,nTs,g_ShaihaoInfo[nTs].nResult,g_ShaihaoInfo[nTs].nBindCh);
					if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
							0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
					{
						LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
					}
				}
			}
		}
		usleep(16000);
	}
}

#define FRAME_SIZE 128

//传递pcm16格式的文件，去除第一段,文件名不变，老文件备份为bak
BOOL CutVoiceHead(char* szFileName)
{
	FILE * fSource = fopen(szFileName,"r");
	if(fSource == NULL)
	{
		return FALSE;
	} 
	
	unsigned char ucBuffer[200*1024];
	
	char szDest[1024];
	char szCmd[1024];
	sprintf(szDest, "%s2",szFileName);
	FILE * fDest = fopen(szDest,"w");
	if(fDest == NULL)
	{
		fclose(fSource);
		return FALSE;
	} 
	BOOL bFoundEngry = FALSE;
	int nReadCount=0;
	short temp=0;
	int engry=0;
	
	BOOL bStartCopy=FALSE;
	int reallen=0;
	
	while(!feof(fSource))
	{
			nReadCount++;
			fread(&temp,2,1,fSource); //read a short
			
			if(!bStartCopy)
			{
					engry+=abs(temp);
					if ((nReadCount % FRAME_SIZE) == 0) //cal engry every 256 point
					{
						if(!bFoundEngry)
						{
							if (engry / FRAME_SIZE > 50) //find engry
							{
								bFoundEngry=TRUE;
							}
						}
						else
						{
							if (engry / FRAME_SIZE < 50) //find silence
								{
									bStartCopy=TRUE;
								}
						}
						engry=0;
					}
			}
			else
			{
				fwrite(&temp,2,1,fDest);
			}
	}
	
	fclose(fSource);
	fclose(fDest);

	if(bStartCopy)
	{
		sprintf(szCmd,"mv %s2 %s",szFileName,szFileName);
		system(szCmd);
		return TRUE;
	}
	else
	{
		sprintf(szCmd,"rm -f %s2",szFileName);
		system(szCmd);
		return FALSE;
	}	
}


int g_currentdebugfile = 0;

int g_debugname = 0;
#if	defined(SMG3064_SH)||defined(SR500)
//这个算法就是切除有声音的头部，并记录切除声音的能量起点！ 因为是内存操作，必须要记录下来！
BOOL CutVoiceHeadForMem(char* szDest, int nTs)
{
	FILE * fDest = fopen(szDest, "w");
	if (fDest == NULL)
	{
		return FALSE;
	}
	BOOL bFoundEngry = FALSE;
	BOOL bFoundEngryWhenCopy = FALSE;
	int nReadCount = 0;
	short temp = 0;
	unsigned int engry = 0;

	BOOL bStartCopy = FALSE;
	int reallen = 0;
	int nTempLastStartCopyPos = 0;


	if (g_ShaihaoInfo[nTs].nRecordLen < 16000) //数据长度小于2秒，不要cut了
	{
		fclose(fDest);
		return FALSE;
	}


	//进来就是切头的！
	nReadCount = g_ShaihaoInfo[nTs].nStartCutPos; //上次拷贝的起始位置，开始跳过一个新的头了！

	LogWrite(LOG_INFO, "ShaiHao Ts=%d,nReadCount=%d,line=%d nStartCutPos\n", nTs, nReadCount, __LINE__);


	//从内存数据直接搜索头部，搜索到之后，只取后面2秒数据！因为巴西筛号只需要这么多！
	while (nReadCount + FRAME_SIZE < g_ShaihaoInfo[nTs].nRecordLen) //alaw或者ulaw的数据，一个字节一个点
	{
		if (g_ShaihaoInfo[nTs].nVoiceFormat == 6)	//Alaw
			temp = TransAlawToLinear((UCHAR)g_ShaihaoInfo[nTs].ucRecordBuf[nReadCount]) * 8;
		else
			temp = TransUlawToLinear((UCHAR)g_ShaihaoInfo[nTs].ucRecordBuf[nReadCount]) * 4;

		if (!bStartCopy)
		{
			engry += abs(temp);
			if ((nReadCount % FRAME_SIZE) == FRAME_SIZE-1) //cal engry every 864 point
			{
				if (!bFoundEngry)
				{
					if (engry / FRAME_SIZE > 50) //find engry
					{
						bFoundEngry = TRUE;
						LogWrite(LOG_INFO, "ShaiHao Ts=%d,nReadCount=%d,line=%d bFoundEngry\n", nTs, nReadCount, __LINE__);
					}
				}
				else
				{
					if (engry / FRAME_SIZE < 50) //find silence
					{
						bStartCopy = TRUE;
						g_ShaihaoInfo[nTs].nStartCutPos = nReadCount; //记录循环内下次切头位置
						LogWrite(LOG_INFO, "ShaiHao Ts=%d,g_ShaihaoInfo[nTs].nStartCutPos=%d,line=%d find silence\n", nTs, g_ShaihaoInfo[nTs].nStartCutPos, __LINE__);
					}
				}
				engry = 0;
			}
		}
		else
		{
			//开始拷贝数据到文件
			fwrite(&temp, 2, 1, fDest);
		}

		nReadCount++;
	}

	fclose(fDest);

	if (bStartCopy) //有数据，那么继续，否则这个文件不要。
	{

		if (g_ShaihaoInfo[nTs].nCh == 512) //专门为3016+sr500环境提供的调试接口!保留10个切头文件!方便制作样本!
		{
			g_debugname++;
			g_debugname = (g_debugname % 10);
			char szDebugCmd[1024] = "";
			sprintf(szDebugCmd, "cp -rf %s debug%d.pcm", szDest, g_debugname);
			system(szDebugCmd);
		}

		return TRUE;
	}
	else
	{
		return FALSE;
	}
}
#endif
#if	defined(SMG3064_SH)||defined(SR500)
//输入一段声音，判断该声音是否包含回铃音，或者判断该声音是否为彩铃。
//-2 包含回铃音 1 是彩铃 0 非彩铃 
int ProcessData(int nTs)
{

	//将数据转成pcm16
	short sRecordBuf[6 * 8000]; //最多只处理6秒数据

	int position = 0;
	int flength = g_ShaihaoInfo[nTs].nRecordLen<6 * 8000 ? g_ShaihaoInfo[nTs].nRecordLen : 6 * 8000;
	short lastdata = 1;
	int SameNum = 1;
	int ContinueTimes = 0;
	int i = 0;

	for (i = 0; i < flength; i++)
	{
		if (g_ShaihaoInfo[nTs].nVoiceFormat == 6)	//Alaw
		{
			sRecordBuf[i] = TransAlawToLinear((UCHAR)g_ShaihaoInfo[nTs].ucRecordBuf[i]) * 8;
		}
		else
		{
			sRecordBuf[i] = TransUlawToLinear((UCHAR)g_ShaihaoInfo[nTs].ucRecordBuf[i]) * 4;
		}
	}


	while (position < flength)
	{
		short sdata = sRecordBuf[position];
		long multvalue = lastdata*sdata;

		if (multvalue>0) //count 
		{
			SameNum = SameNum + 1;
		}
		else if (multvalue <= 0) //cross zero point
		{
			if ((SameNum>7) && (SameNum<11)) //find 450hz cross zero point
			{
				ContinueTimes++;
			}
			else
			{
				ContinueTimes = 0;
			}

			SameNum = 1; //清零

			if (ContinueTimes>60)
			{
				//find ringback tone
				return 2;
			}
		}

		lastdata = sdata;
		position++;
	}

	///////////////////////////////////////////////////////////////////

	//start colorring detect

	long Energy = 0;//clear energy
	position = 0;
	i = 0;
	int HNum = 0;
	int LNum = 0;
	int EStatus = 0;
	while (position < flength)
	{
		Energy = 0;
		for (i = 0; i<128; i++)
		{
			short sdata = sRecordBuf[position + i];
			Energy = Energy + abs(sdata);//get energy (128points)
		}

		if (Energy>128 * 300)
		{
			HNum++;
			if ((LNum > 2) && (EStatus == 1) && (HNum > 1))
			{
				EStatus = 0;
				break;
			}

			if ((HNum > 20) && (EStatus != 1)) //above 0.32s high energy
			{
				EStatus = 1;
			}

			if ((LNum != 0) && (HNum > 2))
			{
				LNum = 0;// continue High energy,clear Lnum
			}
		}
		else
		{
			LNum++;
			if ((EStatus == 1) && (LNum>4))
			{
				EStatus = 0;
				break;
			}
			if ((HNum != 0) && (LNum>2))
			{
				HNum = 0;// continue Ligh energy,clear Hnum
			}
		}

		position += 128;
	}


	return EStatus;
}
#endif



#define MAXCURSH 240
void *ProcessShaihao(void *arg)  //这个线程非常占用cpu，那么只给它最多三个cpu，防止接收线程来不及收包！
{
	cpu_set_t mask;
    cpu_set_t get;
	int k,j;

#if 0//def SR500 //筛号只给他两个cpu！2,3 两个！
	k = ((((*((int*)arg)) / g_ShaihaoConfig.nMaxNumOneThread) % (g_maxCPU - 2))) + 2;
#else	
	k = (*((int*)arg))%(g_maxCPU-1)+1;
#endif
	
	
	//k = (*((int*)arg))%g_maxCPU;
    CPU_ZERO(&mask);
    CPU_SET(k, &mask);
    if (pthread_setaffinity_np(pthread_self(), sizeof(mask), &mask) < 0) {
        printf("set thread affinity failed at line %d\n",__LINE__);
    }
    CPU_ZERO(&get);
    if (pthread_getaffinity_np(pthread_self(), sizeof(get), &get) < 0) {
        printf("get thread affinity failed at line %d\n",__LINE__);
    }
	
    for (j = 0; j < g_maxCPU; j++) {
        if (CPU_ISSET(j, &get)) {
            printf("ProcessShaihao thread %d is running in processor %d\n", (int)pthread_self(), j);
        }
    }
    
	struct sockaddr_in addr;
	char szResponse[64] = {0};
	int nLen = -1;
	int nOperator;
	int para = *((int*)arg);
#if defined(SMG3064_MO) || defined(SH_SUPPORT)
	int nCh;
	char szShaihaoInfo[200]={0};
	int ts,pcm;
#elif defined(SMG3064_SH) || defined(SR500)
	int n;
	int nTs;
	DWORD dwTime;
	char file[32]={0};
	char szCmd[1280]={0};
	char szTempBuf[128]={0};
	int i,nResult = 0;
	FILE *fd=NULL;
	char szFileS[32]={0};
	char szFileT[32]={0};
	char szFileW[64]={0};
	char szFileDebug[64]={0};
	char stream[128]={0};
	char szOperator[3][10]={0};
	strcpy(szOperator[0],"0-yd");
	strcpy(szOperator[1],"1-lt");
	strcpy(szOperator[2],"2-dx");
#endif
	char *pstr = NULL;
	memset(&addr, 0, sizeof(addr));
	int port = g_nLocalPort+4;

	addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
	addr.sin_port = htons(port);
	addr.sin_family = AF_INET;
	while(1)
	{
		if(g_StartShai == 0)
		{
			usleep(16000);
			continue;
		}

		for (j = para; j < para + g_threadmaxch; j++)
		{
#if defined(SMG3064_MO)||defined(SH_SUPPORT) 
			if (j >= g_nMaxCh)
			{
				//配置31话路时导致g_pchmng越界
				continue;
			}
			nCh = j;
			PGWCH pgwCh = (PGWCH)&g_pchmng[nCh];
			PGWCH pgwBindCh = NULL;
			if (pgwCh->nState == GWS_OUT_START_SHAIHAO)
			{
				if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					continue;
				}
				pgwBindCh->nShaihaoResult=0;
				nOperator = GetOperatorInfo(pgwCh->szCalledId); 
#if defined(SH_SUPPORT)
				//发送数字通道号，ts（也用ip通道号）IP通道号，以及相应的编码参数
			#if (defined(SBC200) || defined(SBC60))
				sprintf(szShaihaoInfo,"SRST%d:%d:%d:%d:%d:%d:%d:%d:%d:%s",
					nCh,pgwCh->nBindCh,nOperator,g_globalrule.nVoiceFormat,pgwCh->nBindCh,pgwCh->nCurrPayload,pgwCh->nRtpPayload,pgwBindCh->nPtime,pgwBindCh->nAmrAlign,pgwCh->szCalledId);
			#else	
				sprintf(szShaihaoInfo,"SRST%d:%d:%d:%d:%d:%d:%d:%d:%d:%s",
					nCh,pgwCh->nBindCh,nOperator,g_globalrule.nVoiceFormat,pgwCh->nBindCh,pgwBindCh->nCurrPayload,pgwBindCh->nRtpPayload,pgwBindCh->nPtime,pgwBindCh->nAmrAlign,pgwCh->szCalledId);
			#endif
#else
				CtiChToPcmTs(nCh,&pcm,&ts);
				ts = ts*16 + pcm%16;
				sprintf(szShaihaoInfo,"SRST%d:%d:%d:%d:%d:%s",nCh,ts,nOperator,g_globalrule.nVoiceFormat,pgwCh->nBindCh,pgwCh->szCalledId);
#endif
				//数据以0结尾
				if(sendto(g_Cmdfd, szShaihaoInfo, strlen(szShaihaoInfo)+1,
					0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in)) < 0)
				{
					LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
				}
			}
#elif defined(SMG3064_SH)|| defined(SR500)
			nTs = j;
			dwTime = GetRunCount();
			if(g_ShaihaoInfo[nTs].nState == 3)
			{
#ifdef SR500
				//开始筛号之前就把session停止，防止下次筛号开始时创建session时失败！
				if (g_ShaihaoInfo[nTs].nStartSession == 1)
				{
					if (nTs < MAX_RTP_CHANNEL / 4) //远端0-255绑定到->本端0-512通道
					{
						SsmSipSessionAndBind(nTs, 0, 0, 0, 0, 0, NULL, 0, 0);
						SsmSipSessionAndBind(nTs + (MAX_RTP_CHANNEL / 4), 0, 0, 0, 0, 0, NULL, 0, 0);
					}
					else //远端256-512绑定到->本端512-1023通道的
					{
						SsmSipSessionAndBind(nTs + (MAX_RTP_CHANNEL / 4), 0, 0, 0, 0, 0, NULL, 0, 0);
						SsmSipSessionAndBind(nTs + (MAX_RTP_CHANNEL / 2), 0, 0, 0, 0, 0, NULL, 0, 0);
					}
					g_ShaihaoInfo[nTs].nStartSession = 0;
				}

#endif
				//to do shaihao
				if(1)
				{
					int ProcResult = ProcessData(nTs);

					LogWrite(LOG_INFO,"ShaiHao ProcessData return %d",ProcResult);


					if (ProcResult > 0) //0 正常提示音 1 彩铃 2 450hz回铃音
					{
						sprintf(szResponse,"SRPR%d:%d:%d:%d",g_ShaihaoInfo[nTs].nCh,nTs,ProcResult,g_ShaihaoInfo[nTs].nBindCh);	
						if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
							0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
						{
							LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
						}
					}


					//1次筛号,使用长样本


					sprintf(szFileT,"%d.pcm16",nTs);

					fPcm_AorULawConvertPcm16(szFileS,szFileT,g_ShaihaoInfo[nTs].nVoiceFormat,nTs);

					//先备份原始文件，筛出来后将它删除。
					sprintf(szFileW,"tmp-%d-%d.pcm",nTs,g_ShaihaoInfo[nTs].nOperator);
					sprintf(szCmd,"cp -rf %s %s",szFileT,szFileW);
					system(szCmd);

					sprintf(file,"%d.pcm16.result",nTs);
					remove(file);
					memset(stream,0,sizeof(stream));
					memset(g_ShaihaoInfo[nTs].szSRResult,0,sizeof(g_ShaihaoInfo[nTs].szSRResult));
					LogWrite(LOG_INFO,"ShaiHao nTs=%d,operator=%d,recordlen=%d(%fs),firstsr",nTs,g_ShaihaoInfo[nTs].nOperator,g_ShaihaoInfo[nTs].nRecordLen,((float)g_ShaihaoInfo[nTs].nRecordLen)/8000);
					if(g_ShaihaoInfo[nTs].nOperator != CHINA_OTHER)
					{
						switch(g_ShaihaoInfo[nTs].nOperator)
						{
						case CHINA_MOBILE:
							sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/0-yd/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
							break;
						case CHINA_UNICOM:
							sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/1-lt/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
							break;
						case CHINA_TELECOM:
							sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/2-dx/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
							break;
						}
						system(szCmd);
						fd = fopen(file, "r");
						if (fd == NULL)
						{
							LogWrite(LOG_ERROR,"fopen file failed!\n");
							nResult = 0;
						}
						else
						{
					        fread(stream, 127, 1, fd);
							strcpy(g_ShaihaoInfo[nTs].szSRResult,stream);
							if(strcmp(stream,"notmatch"))
							{
								sscanf(stream,"%d-%s",&nResult,szTempBuf);
								sprintf(szCmd,"touch have_%s",stream);
								system(szCmd);
							}
							else
							{
								nResult = 0;
							}
							fclose(fd);
						}
					}
					else
					{
						for(i = 0;i < 3;i++)
						{
							sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/%s/ /usr/local/apache/htdocs/Config/%d.pcm16",szOperator[i],nTs);
							system(szCmd);
							fd = fopen(file, "r");
							if (fd == NULL)
							{
								LogWrite(LOG_ERROR,"fopen file failed!\n");
								nResult = 0;
							}
							else
							{
						        fread(stream, 127, 1, fd);
								strcpy(g_ShaihaoInfo[nTs].szSRResult,stream);
								if(strcmp(stream,"notmatch"))
								{
									sscanf(stream,"%d-%s",&nResult,szTempBuf);
									sprintf(szCmd,"touch have_%s",stream);
									system(szCmd);
									fclose(fd);
									break;
								}
								else
								{
									nResult = 0;
								}
								fclose(fd);
							}
						}
					}
					
					//二次筛号,使用丢头样本
						//没有筛出结果，那么使用裁剪过的样本再筛一遍，原始数据也重新处理一遍，去掉头部的一段声音！
						
						if(nResult == 0)
						{
							sprintf(file,"%d.pcm16",nTs);
							int cutresult=CutVoiceHead(file);
							if(cutresult)
							{
								sprintf(file,"%d.pcm16.result",nTs);
								remove(file);
								memset(stream,0,sizeof(stream));
								//printf("cpu %d ts=%d,converttime=%d,datalen=%d,operator=%d\n",k,nTs,GetRunCount()-dwTime,g_ShaihaoInfo[nTs].dwDataLen,g_ShaihaoInfo[nTs].nOperator);
								LogWrite(LOG_INFO,"ShaiHao nTs=%d,operator=%d,recordlen=%d(%fs),secondsr",nTs,g_ShaihaoInfo[nTs].nOperator,g_ShaihaoInfo[nTs].nRecordLen,((float)g_ShaihaoInfo[nTs].nRecordLen)/8000);
								if(g_ShaihaoInfo[nTs].nOperator != CHINA_OTHER)
								{
									switch(g_ShaihaoInfo[nTs].nOperator)
									{
									case CHINA_MOBILE:
										sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/0-yd2/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
										break;
									case CHINA_UNICOM:
										sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/1-lt2/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
										break;
									case CHINA_TELECOM:
										sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/2-dx2/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
										break;
									}
									system(szCmd);
									fd = fopen(file, "r");
									if (fd == NULL)
									{
										LogWrite(LOG_ERROR,"fopen file failed!\n");
										nResult = 0;
									}
									else
									{
								        fread(stream, 127, 1, fd);
										strcpy(g_ShaihaoInfo[nTs].szSRResult,stream);
										if(strcmp(stream,"notmatch"))
										{
											sscanf(stream,"%d-%s",&nResult,szTempBuf);
											sprintf(szCmd,"touch have_%s",stream);
											system(szCmd);
										}
										else
										{
											nResult = 0;
										}
										fclose(fd);
									}
								}
								else
								{
									for(i = 0;i < 3;i++)
									{
										sprintf(szCmd,"./rcg_linux sr2 /mnt/sd/synway/trainingdata/%s2/ /usr/local/apache/htdocs/Config/%d.pcm16",szOperator[i],nTs);
										system(szCmd);
										fd = fopen(file, "r");
										if (fd == NULL)
										{
											LogWrite(LOG_ERROR,"fopen file failed!\n");
											nResult = 0;
										}
										else
										{
									        fread(stream, 127, 1, fd);
											strcpy(g_ShaihaoInfo[nTs].szSRResult,stream);
											if(strcmp(stream,"notmatch"))
											{
												sscanf(stream,"%d-%s",&nResult,szTempBuf);
												sprintf(szCmd,"touch have_%s",stream);
												system(szCmd);
												fclose(fd);
												break;
											}
											else
											{
												nResult = 0;
											}
											fclose(fd);
										}
									}
								}
							}
						}
						//三次筛号,使用短样本,作为长样本的补充
						if(nResult == 0)
						{
							//重新生成szFileT
							sprintf(szFileT,"%d.pcm16",nTs);
							fPcm_AorULawConvertPcm16(szFileS,szFileT,g_ShaihaoInfo[nTs].nVoiceFormat,nTs);

							g_ShaihaoInfo[nTs].nStartCutPos = 0;

							do
							{
								sprintf(file,"%d.pcm16.result",nTs);
								remove(file);
								memset(stream,0,sizeof(stream));

								LogWrite(LOG_INFO,"ShaiHao nTs=%d,operator=%d,recordlen=%d(%fs),thridsr",nTs,g_ShaihaoInfo[nTs].nOperator,g_ShaihaoInfo[nTs].nRecordLen,((float)g_ShaihaoInfo[nTs].nRecordLen)/8000);

								if(g_ShaihaoInfo[nTs].nOperator != CHINA_OTHER)
								{
									switch(g_ShaihaoInfo[nTs].nOperator)
									{
									case CHINA_MOBILE:
										sprintf(szCmd,"./rcg_linux_bx sr2 /mnt/sd/synway/trainingdata/0-yd3/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
										break;
									case CHINA_UNICOM:
										sprintf(szCmd,"./rcg_linux_bx sr2 /mnt/sd/synway/trainingdata/1-lt3/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
										break;
									case CHINA_TELECOM:
										sprintf(szCmd,"./rcg_linux_bx sr2 /mnt/sd/synway/trainingdata/2-dx3/ /usr/local/apache/htdocs/Config/%d.pcm16",nTs);
										break;
									}
									system(szCmd);
									fd = fopen(file, "r");
									if (fd == NULL)
									{
										LogWrite(LOG_ERROR,"fopen file failed!\n");
										nResult = 0;
									}
									else
									{
										fread(stream, 127, 1, fd);
										strcpy(g_ShaihaoInfo[nTs].szSRResult,stream);
										if(strcmp(stream,"notmatch"))
										{
											sscanf(stream,"%d-%s",&nResult,szTempBuf);
											sprintf(szCmd,"touch have_%s",stream);
											system(szCmd);
										}
										else
										{
											nResult = 0;
										}
										fclose(fd);
									}
								}
								else
								{
									for(i = 0;i < 3;i++)
									{
										sprintf(szCmd,"./rcg_linux_bx sr2 /mnt/sd/synway/trainingdata/%s3/ /usr/local/apache/htdocs/Config/%d.pcm16",szOperator[i],nTs);
										system(szCmd);
										fd = fopen(file, "r");
										if (fd == NULL)
										{
											LogWrite(LOG_ERROR,"fopen file failed!\n");
											nResult = 0;
										}
										else
										{
											fread(stream, 127, 1, fd);
											strcpy(g_ShaihaoInfo[nTs].szSRResult, stream);
											if (strcmp(stream, "notmatch"))
											{
												sscanf(stream, "%d-%s", &nResult, szTempBuf);
												sprintf(szCmd, "touch have_%s", stream);
												system(szCmd);
												fclose(fd);
												break;
											}
											else
											{
												nResult = 0;
											}
											fclose(fd);
										}
									}
								}
								}while
									( 
								nResult == 0  
								&& CutVoiceHeadForMem(szFileT,nTs) 
								); //还有头部可以切并且还没筛出结果，那么继续！
						}

						////////////////////////////////////////////////////////////////////

					if(nResult != 0)
					{
						remove(szFileS);
						remove(szFileT);
						remove(szFileW);
					}
					else
					{
						remove(szFileS);
						remove(szFileT);

						/*
						 * 如果是回铃音, 则不命名保存  add by fangbo for DS-61253, 2018-04-24
						 */
						if (ProcResult != 2)
						{
							//备份szFileW到g_ShaihaoInfo[nTs].szSRFileName，用于调试
							if(strlen(g_ShaihaoInfo[nTs].szSRFileName) ==0 )
							{
								sprintf(g_ShaihaoInfo[nTs].szSRFileName,"pcm16-%04d.pcm",(g_currentdebugfile++)%1000); //保留最近500个剩余文件，不会使内存撑爆！
							}
							rename(szFileW,g_ShaihaoInfo[nTs].szSRFileName);
						}
						else
						{//回铃音
							remove(szFileW);
						}
						
					}	
					if(!g_ShaihaoConfig.nResult || nResult == g_ShaihaoConfig.nResult)
						remove(szFileT);
					remove(file);
				}
				
				g_ShaihaoInfo[nTs].nResult = nResult;

				RecordShModuleInfo(nTs);

				if(g_ShaihaoInfo[nTs].dwDataLen == 0 && g_ShaihaoInfo[nTs].nCh == -1)
				{
					printf("ts %d already end!\n",nTs);
					usleep(16000);
					continue;
				}

				sprintf(szResponse,"SREP%d:%d:%d:%d",g_ShaihaoInfo[nTs].nCh,nTs,nResult,g_ShaihaoInfo[nTs].nBindCh);
				if(sendto(g_Cmdfd,szResponse,strlen(szResponse)+1,
						0,(struct sockaddr*)&addr,sizeof(struct sockaddr_in))  < 0)
				{
					LogWrite(LOG_WARNING,"send data to %s:%d failed,ErrCode = %d!", inet_ntoa(addr.sin_addr), ntohs(addr.sin_port), WSAGetLastError());
				}
				g_ShaihaoInfo[nTs].nState = 4;
				g_ShaihaoInfo[nTs].dwStatetime = 0;

			}
#endif
		}
		usleep(16000);
	}
}

void *ProcessOtherThing(void *arg)
{
	if (g_globalrule.nEnablePolicy != 0)
	{
		g_vSipVosRegOperate.reserve(g_globalrule.nSipAccountNum);
	}
	while(1)
	{
#if (defined(SBC_500)||defined(SBC_1000)||defined(SBC60) )  && !defined(SMG3064_FR) 	 
		if (g_bEnableCvr)
		{
			//接收svr数据
			RcvCvrDate();
		}
#endif

#if !defined(SMG3064_SH) && !defined(SMG3064_MO) && !defined(SBO2000_MO)
		/* +++start+++ add by ykf SBO注册ims部分失败  DS-57232  */
		struct timeval tv;
    	gettimeofday(&tv, NULL);
    	
		DWORD nRegSipTime_ms = tv.tv_sec*1000 + tv.tv_usec/1000;
		if (nRegSipTime_ms - g_dwRegSipTimeMs >= g_globalrule.nSipRegTimeMs)
		{
			if (0 == g_globalrule.nEnablePolicy)
			{
				if (g_vSipRegOperate.size() > 0)
				{
					sipRegOperate(nRegSipTime_ms);
				}
			}
			else
			{
				if (g_vSipVosRegOperate.size() > 0)
				{
					sipVosRegOperate(nRegSipTime_ms);
				}
			}
		}
		/* +++end+++ add by ykf SBO注册ims部分失败  DS-57232  */
		usleep(10*1000);
#endif
	}
}


//更新呼叫统计信息
void UpdateCallInfo()
{
	char* pszMainKey = "GLOBALCALLCOUNT";
	char szMainKey[256] = "SIPCALLCOUNT3064";
	char szMainImsKey[256] = "IMSCNT";
	char szSubKey[256];
	char szCps[256];
	char szValue[256];
	char infoFile[256];
	memset(infoFile,0,sizeof(infoFile));
	struct timeval stime;
	unsigned long long ullTime = 0;
	u64 au64RTPData[4];
	static unsigned long long ullLastRecordTime = 0;

#ifdef PPC_LINUX
	strcpy(infoFile,"/usr/local/apache/htdocs/Config/info");
#else 
	SetAbsPath("info",infoFile);
#endif
	//IP2TEL
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unTotalCall);//总数
	WritePrivateProfileString(pszMainKey,"IPToTel_Total",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unSuccess);//总成功数
	WritePrivateProfileString(pszMainKey,"IPToTel_Success",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unBusy);//遇忙总数
	WritePrivateProfileString(pszMainKey,"IPToTel_Busy",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unNoAnswer);//无应答总数
	WritePrivateProfileString(pszMainKey,"IPToTel_NoAnswer",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unCallFwd);//呼转总数
	WritePrivateProfileString(pszMainKey,"IPToTel_CallFwd",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unRouteFailed);//路由失败数
	WritePrivateProfileString(pszMainKey,"IPToTel_RouteFailed",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unNoResource);//无资源数
	WritePrivateProfileString(pszMainKey,"IPToTel_NoResource",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unDialFailed);//拨号失败数
	WritePrivateProfileString(pszMainKey,"IPToTel_DialFailed",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unRelCall);//取消呼叫数
	WritePrivateProfileString(pszMainKey,"IPToTel_RelCall",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unEmpNum);//未分配的号码
	WritePrivateProfileString(pszMainKey,"IPToTel_EmpNum",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unNorStit);//正常拆线
	WritePrivateProfileString(pszMainKey,"IPToTel_NorStit",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unReject);//用户拒绝
	WritePrivateProfileString(pszMainKey,"IPToTel_Reject",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unNormal);//正常未指定
	WritePrivateProfileString(pszMainKey,"IPToTel_Normal",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unUnknown);//不知掉
	WritePrivateProfileString(pszMainKey,"IPToTel_Unknown",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2tel_cnt.unShaiHao);//筛号挂起
	WritePrivateProfileString(pszMainKey,"IPToTel_ShaiHao",szValue,infoFile);
	wsprintf(szValue, "%llu", g_glbcallcnt.ip2tel_cnt.unllTalkingTime);//通话时长
	WritePrivateProfileString(pszMainKey, "IPToTel_TalkingTime", szValue, infoFile);
	//TEL2IP 同上
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unTotalCall);
	WritePrivateProfileString(pszMainKey,"TelToIP_Total",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unSuccess);
	WritePrivateProfileString(pszMainKey,"TelToIP_Success",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unNorStit);
	WritePrivateProfileString(pszMainKey,"TelToIP_NorStit",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unBusy);
	WritePrivateProfileString(pszMainKey,"TelToIP_Busy",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unNoAnswer);
	WritePrivateProfileString(pszMainKey,"TelToIP_NoAnswer",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unCallFwd);
	WritePrivateProfileString(pszMainKey,"TelToIP_CallFwd",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unRouteFailed);
	WritePrivateProfileString(pszMainKey,"TelToIP_RouteFailed",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unNoResource);
	WritePrivateProfileString(pszMainKey,"TelToIP_NoResource",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unDialFailed);
	WritePrivateProfileString(pszMainKey,"TelToIP_DialFailed",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unRelCall);
	WritePrivateProfileString(pszMainKey,"TelToIP_RelCall",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.tel2ip_cnt.unUnknown);
	WritePrivateProfileString(pszMainKey,"TelToIP_Unknown",szValue,infoFile);
	wsprintf(szValue, "%llu", g_glbcallcnt.tel2ip_cnt.unllTalkingTime);
	WritePrivateProfileString(pszMainKey, "TelToIP_TalkingTime", szValue, infoFile);
	//IP2IP 数字网关增加SBC功能增加
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unTotalCall);
	WritePrivateProfileString(pszMainKey,"IPToIP_Total",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unSuccess);
	WritePrivateProfileString(pszMainKey,"IPToIP_Success",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unNorStit);
	WritePrivateProfileString(pszMainKey,"IPToIP_NorStit",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unBusy);
	WritePrivateProfileString(pszMainKey,"IPToIP_Busy",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unNoAnswer);
	WritePrivateProfileString(pszMainKey,"IPToIP_NoAnswer",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unCallFwd);
	WritePrivateProfileString(pszMainKey,"IPToIP_CallFwd",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unRouteFailed);
	WritePrivateProfileString(pszMainKey,"IPToIP_RouteFailed",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unNoResource);
	WritePrivateProfileString(pszMainKey,"IPToIP_NoResource",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unDialFailed);
	WritePrivateProfileString(pszMainKey,"IPToIP_DialFailed",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unRelCall);
	WritePrivateProfileString(pszMainKey,"IPToIP_RelCall",szValue,infoFile);
	wsprintf(szValue,"%u",g_glbcallcnt.ip2ip_cnt.unUnknown);
	WritePrivateProfileString(pszMainKey,"IPToIP_Unknown",szValue,infoFile);
	wsprintf(szValue, "%llu", g_glbcallcnt.ip2ip_cnt.unllTalkingTime);
	WritePrivateProfileString(pszMainKey, "IPToIP_TalkingTime", szValue, infoFile);
		
	//只有光口(MO) 和 电口才会去执行
#if !defined(SBO2000_MO) && !defined(SBO2000_FR) && !defined(SR500)
	//筛号信息统计
	if (g_ShaihaoConfig.nEnable==1)
	{
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unTelNornmal);
		WritePrivateProfileString(pszMainKey, "ShTelNornmal", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unVacantNum);
		WritePrivateProfileString(pszMainKey, "ShVacantNum", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unShutDown);
		WritePrivateProfileString(pszMainKey, "ShShutDown", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unMachineHalt);
		WritePrivateProfileString(pszMainKey, "ShMachineHalt", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unCallng);
		WritePrivateProfileString(pszMainKey, "ShCallng", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unAnswerNo);
		WritePrivateProfileString(pszMainKey, "ShAnswerNo", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unWrongNum);
		WritePrivateProfileString(pszMainKey, "ShWrongNum", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unOverDueNum);
		WritePrivateProfileString(pszMainKey, "ShOverDueNum", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unConnectNo);
		WritePrivateProfileString(pszMainKey, "ShConnectNo", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unUserBusy);
		WritePrivateProfileString(pszMainKey, "ShUserBusy", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unStopSvr);
		WritePrivateProfileString(pszMainKey, "ShStopSvr", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unCallWaite);
		WritePrivateProfileString(pszMainKey, "ShCallWaite", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unCallrReminde);
		WritePrivateProfileString(pszMainKey, "ShCallrReminde", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unAnsNo);
		WritePrivateProfileString(pszMainKey, "ShAnsNo", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unDisturbNo);
		WritePrivateProfileString(pszMainKey, "ShDisturbNo", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unLocalNum);
		WritePrivateProfileString(pszMainKey, "ShLocalNum", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unForeignNum);
		WritePrivateProfileString(pszMainKey, "ShForeignNum", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unSuccBeforeNo);
		WritePrivateProfileString(pszMainKey, "ShSuccBeforeNo", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unLineBusy);
		WritePrivateProfileString(pszMainKey, "ShLineBusy", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unOther);
		WritePrivateProfileString(pszMainKey, "ShOther", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unTotalNum);
		WritePrivateProfileString(pszMainKey, "ShTotalNum", szValue, infoFile);	
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unStopNum);
		WritePrivateProfileString(pszMainKey, "ShStopNum", szValue, infoFile);
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unFinshNum);
		WritePrivateProfileString(pszMainKey, "ShFinshNum", szValue, infoFile);
		wsprintf(szValue, "%u", g_glbcallcnt.shInfo_cnt.unCurShNum);
		WritePrivateProfileString(pszMainKey, "ShCurShNum", szValue, infoFile);
	}
#endif

	/* +++start+++ add by cwj 修正定时器导致的运行时间误差 ---1.5.2 bug-19*/
	//获取当前的系统时间
	my_gettimeofday(&stime, NULL);
	ullTime = (stime.tv_sec - g_glbcallcnt.lSvrStartTime);
	/*+++end+++ add by cwj*/
	/* +++start+++ add by gb DS-43651 */
	GetCpuUsage(infoFile);
	/*+++end+++ add by gb DS-43651 */
	memset(au64RTPData,0,sizeof(au64RTPData));
	GetRTPLostPacket(au64RTPData);
	wsprintf(szValue, "%llu", au64RTPData[3]);
	WritePrivateProfileString(pszMainKey,"RtpAverageFractionLost",szValue,infoFile);
	wsprintf(szValue, "%llu", au64RTPData[1]);
	WritePrivateProfileString(pszMainKey,"RtpPacketNum",szValue,infoFile);
	wsprintf(szValue, "%llu", au64RTPData[2]);
	WritePrivateProfileString(pszMainKey,"RtpCumulativeLostCnt",szValue,infoFile);
	wsprintf(szValue, "%llu", au64RTPData[0]);
	WritePrivateProfileString(pszMainKey,"RtpSendpktcnt",szValue,infoFile);
	
	

#if defined(SMG3064_FR)|| defined(SBO2000_FR) || defined(SBC200) ||defined(SBC60)

	//SIP呼叫统计
	int nTimeLast = GetPrivateProfileInt("GWGLOBAL","timeLast", 5 ,"SMGConfig.ini");
	BOOL bTimeOut = FALSE;
	if (ullTime - ullLastRecordTime >= nTimeLast*60)
	{	
		bTimeOut = TRUE;
		ullLastRecordTime = ullTime;
	}

	static int nTimeCnt = 0;
	nTimeCnt += 1;
	
	sprintf(szValue,"%d",g_nSipCallCntNum);
	WritePrivateProfileString(szMainKey,"SipTrunkNum",szValue,infoFile);

	wsprintf(szValue, "%u", (GetTickCount()-g_dwCpsTime)/1000);
	WritePrivateProfileString(szMainKey, "CpsTime", szValue, infoFile);

	for(int sip=0; sip<g_nSipCallCntNum; sip++)
	{
		wsprintf(szSubKey,"RemoteAddr%d",sip);
		WritePrivateProfileString(szMainKey,szSubKey,g_sipCallCnt3064[sip].szRemoteAddr,infoFile);
		
		wsprintf(szSubKey,"IPToTel_SipCur%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unCurCallInNum);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);
			
		wsprintf(szSubKey,"TelToIP_SipCur%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unCurCallOutNum);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"IPToTel_SipSuccess%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unSuccessCallIn);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_SipSuccess%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unSuccessCallOut);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"IPToTel_SipSuccessA%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unSuccessCallIn2);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_SipSuccessA%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unSuccessCallOut2);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"IPToTel_SipTotal%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unTotalCallIn);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_SipTotal%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unTotalCallOut);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TotalCallSuccess%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unTotalCallSuccess);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TotalCallTalking%d",sip);
		wsprintf(szValue,"%llu",g_sipCallCnt3064[sip].ullTotalCallTalking);
		WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

		if (g_sipCallCnt3064[sip].dwSipReceiveInviteNum >= g_nPreInviteNum[sip])
			g_sipCallCnt3064[sip].dwSipReceiveInviteNumRate = g_sipCallCnt3064[sip].dwSipReceiveInviteNum - g_nPreInviteNum[sip];
		else
			g_sipCallCnt3064[sip].dwSipReceiveInviteNumRate = 0;

		g_nPreInviteNum[sip] = g_sipCallCnt3064[sip].dwSipReceiveInviteNum;
		g_sipCallCnt3064[sip].dwSipReceiveInviteNumRate = (int)g_sipCallCnt3064[sip].dwSipReceiveInviteNumRate;
		wsprintf(szSubKey, "SipReceiveInviteNumRate%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt3064[sip].dwSipReceiveInviteNumRate);
		WritePrivateProfileString(szMainKey, szSubKey, szValue, infoFile);
		g_ChStateCount_total.nUsedCh = g_sipCallCnt3064[sip].unCurCallInNum + g_sipCallCnt3064[sip].unCurCallOutNum;
		g_sipCallCnt3064[sip].dwSipReceiveInviteNum = CtiGetSipInviteNum(g_sipCallCnt3064[sip].szRemoteAddr);
		wsprintf(szSubKey, "SipReceiveInviteNum%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt3064[sip].dwSipReceiveInviteNum);
		WritePrivateProfileString(szMainKey, szSubKey, szValue, infoFile);
		

		if (bTimeOut)
		{//超过 X 分钟，则保存下变量
			g_sipCallCnt3064[sip].unSuccessCallInXMin = g_sipCallCnt3064[sip].unSuccessCallIn - g_sipCallCnt3064[sip].unSuccessCallInSave;
			g_sipCallCnt3064[sip].unSuccessCallOutXMin = g_sipCallCnt3064[sip].unSuccessCallOut - g_sipCallCnt3064[sip].unSuccessCallOutSave;
			g_sipCallCnt3064[sip].unSuccessCallInXMin2 = g_sipCallCnt3064[sip].unSuccessCallIn2 - g_sipCallCnt3064[sip].unSuccessCallInSave2;
			g_sipCallCnt3064[sip].unSuccessCallOutXMin2 = g_sipCallCnt3064[sip].unSuccessCallOut2 - g_sipCallCnt3064[sip].unSuccessCallOutSave2;
			g_sipCallCnt3064[sip].unTotalCallInXMin = g_sipCallCnt3064[sip].unTotalCallIn - g_sipCallCnt3064[sip].unTotalCallInSave;
			g_sipCallCnt3064[sip].unTotalCallOutXMin = g_sipCallCnt3064[sip].unTotalCallOut - g_sipCallCnt3064[sip].unTotalCallOutSave;
							
			g_sipCallCnt3064[sip].unSuccessCallInSave = g_sipCallCnt3064[sip].unSuccessCallIn;
			g_sipCallCnt3064[sip].unSuccessCallOutSave = g_sipCallCnt3064[sip].unSuccessCallOut;
			g_sipCallCnt3064[sip].unSuccessCallInSave2 = g_sipCallCnt3064[sip].unSuccessCallIn2;
			g_sipCallCnt3064[sip].unSuccessCallOutSave2 = g_sipCallCnt3064[sip].unSuccessCallOut2;
			g_sipCallCnt3064[sip].unTotalCallInSave = g_sipCallCnt3064[sip].unTotalCallIn;
			g_sipCallCnt3064[sip].unTotalCallOutSave = g_sipCallCnt3064[sip].unTotalCallOut;

			wsprintf(szSubKey,"IPToTel_SipSuccessXMin%d",sip);
			wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unSuccessCallInXMin);
			WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);
			
			wsprintf(szSubKey,"TelToIP_SipSuccessXMin%d",sip);
			wsprintf(szValue,"%u",g_sipCallCnt3064[sip].unSuccessCallOutXMin);
			WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);
							
			wsprintf(szSubKey, "IPToTel_SipSuccessXMinA%d", sip);
			wsprintf(szValue, "%u", g_sipCallCnt3064[sip].unSuccessCallInXMin2);
			WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);
			
			wsprintf(szSubKey, "TelToIP_SipSuccessXMinA%d", sip);
			wsprintf(szValue, "%u", g_sipCallCnt3064[sip].unSuccessCallOutXMin2);
			WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

			wsprintf(szSubKey, "IPToTel_SipTotalXMin%d", sip);
			wsprintf(szValue, "%u", g_sipCallCnt3064[sip].unTotalCallInXMin);
			WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);

			wsprintf(szSubKey, "TelToIP_SipTotalXMin%d", sip);
			wsprintf(szValue, "%u", g_sipCallCnt3064[sip].unTotalCallOutXMin);
			WritePrivateProfileString(szMainKey,szSubKey,szValue,infoFile);
		}
	}
	if (nTimeCnt == 10)
		nTimeCnt = 0;

#endif
	int nCnt = 0;
	if (g_globalrule.bCallTimeFlag)
	{
		for(int sip=0; sip<g_nSipCallCntNum; sip++)
		{//中继账号使用时间记录
			if ('\0' != g_sip4Call[sip].szUserName[0])
			{
				wsprintf(szValue, "%d", g_sip4Call[sip].nCallTime);
				if (g_sip4Call[sip].bByUsed)
				{
					++nCnt;
				}
				WritePrivateProfileString(szMainImsKey, g_sip4Call[sip].szUserName, szValue, SMG_RECORD_CALL_TIME_FILE);
			}
		}

		SmartLock smtLock(&g_csConfigLock);
		smtLock.SLock();
		for (vector<SIPACCOUNT>::iterator iter2=g_vSipAccount.begin(); iter2!=g_vSipAccount.end(); iter2++)
		{//注册账号使用时间记录
			wsprintf(szValue, "%d", iter2->nCallTime);
			if (iter2->bByUsed)
			{
				++nCnt;
			}
			WritePrivateProfileString(szMainImsKey, iter2->szUserName, szValue, SMG_RECORD_CALL_TIME_FILE);
		}
		smtLock.SUnLock();
		fWriteCfgA(SMG_RECORD_CALL_TIME_FILE);
		fCloseCfgA(SMG_RECORD_CALL_TIME_FILE);
		LogWrite(LOG_INFO, "%d be used now", nCnt);
	}

	
	//网关服务持续运行的时间
#ifdef PPC_LINUX
	sprintf(szValue, "%llu", ullTime);
#else
	_ui64toa(ullTime, szValue, 10);
#endif
	WritePrivateProfileString(pszMainKey,"SvrRunTime",szValue,infoFile);
	wsprintf(szValue, "%d", g_HAState);
	WritePrivateProfileString("HAState", "Status", szValue, infoFile);

#if (!defined(SBC_500) && !defined(SBC_1000)  && !defined(SBC60) && !defined(SMG3064_SH) && !defined(SMG3064_MO)) || defined(SMG3064_FR)				
	//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
	if (g_globalrule.bPstnOutLimit)
	{
		map<string, int>::iterator it;
		pthread_mutex_lock(&g_pstnOutLimitMutex);
		map<string, int> tmpMap = g_pstnOutLimitMap; 
		pthread_mutex_unlock(&g_pstnOutLimitMutex);
		
		pthread_mutex_lock(&g_pstnOutLimitFileMutex);
		for (it=tmpMap.begin(); it!=tmpMap.end(); it++)
		{
			if (it->second >= g_globalrule.nPstnOutLimitMaxValue)
			{
				WritePrivateProfileString("CALLEDID",it->first.c_str(),"1","CalledIdLimit.ini");	
			}
		}
		fWriteCfgA("CalledIdLimit.ini");
		fCloseCfgA("CalledIdLimit.ini");
		pthread_mutex_unlock(&g_pstnOutLimitFileMutex);
	}
	//+++end+++ added by ykf for DS-49347
#endif

	
	for (int i=0; i<MAX_SIP_TRUNKS; i++)
	{
		if (g_sip4Call[i].bRegister)
		{
			wsprintf(szSubKey, "IPToTel_SipRegistTotal%s", g_sip4Call[i].szUserName);
			wsprintf(szValue, "%u", g_sip4Call[i].unSipRegistTotalCallOut);
			WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

			wsprintf(szSubKey, "IPToTel_SipRegistSuccess%s", g_sip4Call[i].szUserName);
			wsprintf(szValue, "%u",g_sip4Call[i].unSipRegistSuccessCallOut);
			WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

			wsprintf(szSubKey, "IPToTel_SipRegistSuccessA%s", g_sip4Call[i].szUserName);
			wsprintf(szValue, "%u", g_sip4Call[i].unSipRegistSuccessCallOut2);
			WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);
		}
	}
	
	SmartLock smtLock(&g_csConfigLock);
	smtLock.SLock();
	for (vector<SIPACCOUNT>::iterator iterAcc = g_vSipAccount.begin();iterAcc != g_vSipAccount.end();++iterAcc)
	{
		wsprintf(szSubKey, "IPToTel_SipRegistTotal%s", iterAcc->szUserName);
		wsprintf(szValue, "%u", iterAcc->unSipRegistTotalCallOut);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "IPToTel_SipRegistSuccess%s", iterAcc->szUserName);
		wsprintf(szValue, "%u", iterAcc->unSipRegistSuccessCallOut);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "IPToTel_SipRegistSuccessA%s", iterAcc->szUserName);
		wsprintf(szValue, "%u", iterAcc->unSipRegistSuccessCallOut2);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);
	}
	smtLock.SUnLock();

	//info文件写入
	fWriteCfgA(infoFile);
	fCloseCfgA(infoFile);
}

//更新IP通道信息
void UpdateSIPChStatus()
{
	char* pszMainKey = "CHSTATUS";
	char szValue[256];
	char szSubKey[256];
	char infoFile[256];
	char szChStatus[128]={0};
	int nWorkingSIPCh = 0;
	int nTotalSIPCh = 0;
	int nWorkingDGTCh = 0;
	int nTotalDGTCh = 0;
	int nFreeDGTCh = 0;
	int nFreeSIPCh = 0;
	int i = 0;

	int nUseableChSize[MAX_PCM_NUM];
	memset(nUseableChSize,0,sizeof(int)*MAX_PCM_NUM);

	memset(infoFile,0,sizeof(infoFile));
#ifdef PPC_LINUX
	strcpy(infoFile,"/usr/local/apache/htdocs/Config/info2");
#else
	SetAbsPath("info",infoFile);
#endif
	for(i = 0; i < g_nMaxCh; i++)
	{
		//if(g_pchmng[i].nChType == CTI_SIP_CH)
		{
			int nChState = CtiGetChState(i);
			wsprintf(szSubKey,"ch%d",i);			
			wsprintf(szValue,"TP %d,DS %d,GS %s,PRE GS %s,at line %d,BindCh %d",
					g_pchmng[i].nChType,nChState,
					g_szEnumState[g_pchmng[i].nState],
					g_szEnumState[g_pchmng[i].nPreState],
					g_pchmng[i].nLine,
					g_pchmng[i].nBindCh);
			WritePrivateProfileString(pszMainKey,szSubKey,szValue,infoFile);
			if(g_pchmng[i].nChType == CTI_SIP_CH)
			{
				nTotalSIPCh++;
				if(nChState != CTI_CALL_STANDBY)
					nWorkingSIPCh++;
				else
					nFreeSIPCh++;
			}
			else if(g_pchmng[i].nChType == CTI_ISDN_USER_CH || g_pchmng[i].nChType == CTI_ISDN_NET_CH)
			{
				nTotalDGTCh++;
				int nChLocalBlockStatus = CtiGetLocalChBlockStatus(i);
				
				if(nChState != CTI_CALL_STANDBY || nChLocalBlockStatus == 1)
					nWorkingDGTCh++;
				
				if (nChState != CTI_CALL_UNAVAILABLE && nChState != CTI_TUP_WaitPcmReset 
						&& nChState != CTI_ISUP_WaitReset && nChState != CTI_CALL_RemoteBlock 
						&& nChState != CTI_ISUP_RemotelyBlocked && nChLocalBlockStatus != 1)
				{
					nFreeDGTCh++; //只统计可用通道数！
					if (g_pchmng[i].nPCMIndex != -1)
					{
						nUseableChSize[g_pchmng[i].nPCMIndex]++;
					}
				}
			}
			else
			{
				nTotalDGTCh++;
				if(nChState != CTI_CALL_STANDBY)
					nWorkingDGTCh++;
				if (nChState != CTI_CALL_UNAVAILABLE && nChState != CTI_TUP_WaitPcmReset 
						&& nChState != CTI_ISUP_WaitReset && nChState != CTI_CALL_RemoteBlock 
						&& nChState != CTI_ISUP_RemotelyBlocked)
				{
					nFreeDGTCh++; //只统计可用通道数！
					if (g_pchmng[i].nPCMIndex != -1)
					{
						nUseableChSize[g_pchmng[i].nPCMIndex]++;
					}
				}
			}


			if(g_pchmng[i].nOldDriverState != nChState)
			{
				g_pchmng[i].nOldDriverState=nChState;
				g_pchmng[i].nDriverStateKeepTime=0;
			}

			g_pchmng[i].nDriverStateKeepTime+=2000;

			//检查有无长时间保持挂起或外呼锁定状态的通道，有则hangup之,并清理之。
			if (g_pchmng[i].nDriverStateKeepTime > 60000 && (nChState == CTI_CALL_PENDING || nChState == CTI_CALL_PICKUPED || (!g_pchmng[i].bCallTest && nChState == CTI_CALL_LOCKED)))
			{
				CtiHangup(i);
				LogWrite(LOG_INFO,"chid=%04d nDriverStateKeepTime=%d",i,g_pchmng[i].nDriverStateKeepTime);
				g_pchmng[i].nDriverStateKeepTime = 0;
			}
		}
	}

	g_nFreeDGTChSize = nFreeDGTCh;
	g_nFreeIPChSize = nFreeSIPCh;
	memcpy(g_nUseableChSize,nUseableChSize,sizeof(int)*MAX_PCM_NUM);

	wsprintf(szValue,"%d",nTotalDGTCh);
	WritePrivateProfileString(pszMainKey,"TotalDGTCh",szValue,infoFile);
	wsprintf(szValue,"%d",nWorkingDGTCh);
	WritePrivateProfileString(pszMainKey,"WorkingDGTCh",szValue,infoFile);
	wsprintf(szValue,"%d",nTotalSIPCh);
	WritePrivateProfileString(pszMainKey,"TotalSIPCh",szValue,infoFile);
	wsprintf(szValue,"%d",nWorkingSIPCh);
	WritePrivateProfileString(pszMainKey,"WorkingSIPCh",szValue,infoFile);
	fWriteCfgA(infoFile);
}
//更新PCM同步信息
void UpdatePcmLinkStatus()
{
	
	WORD wPcmLinkStatus;
	char* pszMainKey = "PCMSTATUS";
	char* pszMainErrorKey = "PCMSTATUSERROR";
	int nStatus = -1;
	int nTotalLink = 0;
	char szValue[256];
	char szSubKey[256];
	char infoFile[256];
	char szChStatus[128]={0};
	char szSipTrunk[128]={0};
	char szCallinfo[4900]={0};
	char szDTMFinfoTDM[6300]={0};
	char szDTMFinfoIP[6300]={0};
	char szChLocalBlockStatus[128]={0};
	char szChRemoteBlockStatus[128]={0};
	char szPcmRemoteBlockStatus[64]={0};

	static vector<int> nPcmLinkStatus(MAX_PCM_NUM,-1);
	static vector<int> nISDNStatus(MAX_PCM_NUM,-1);

	//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
	char szCallTalktime[4900]={0};
	DWORD dwCurTalking = 0;
	int nTalkTime = 0;
	int nPreInviteNum = 0;
	//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
	//+++START+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16
	static int nTotalTalkingChNum = 0;
	//+++END+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16

	//+++START+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
	int nPcm = -1;
	int nTs = -1;
	//+++END+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24

	int i = 0;
	int nCurCallInNum = 0;
	int nCurCallOutNum = 0;
	char szTmpCalldir[8];
	//+++ start+++ added by gb for DS-42218
	int nLoop = 0;
	PGWCH pgwCh;
	//+++ end+++ added by gb for DS-42218
	memset(infoFile,0,sizeof(infoFile));
#ifdef PPC_LINUX
	strcpy(infoFile,"/usr/local/apache/htdocs/Config/info");
#else
	SetAbsPath("info",infoFile);
#endif

#ifdef SMG3064_MO
	struct sockaddr_in addr;
	char szInfoStatus[128];
	memset(&addr, 0, sizeof(addr));
	addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
	addr.sin_port = htons(g_nLocalPort); //服务端口
	addr.sin_family = AF_INET;
#endif


	nTotalTalkingChNum = 0;

	//+++ start+++ added by ym for 集中管理 2015/11/11
	if (g_SNMPInfo.nEnable == SNMP_FOR_DCMS)
	{
		memset(&g_ChStateCount_total, 0, sizeof(CHSTATECOUNT));
		g_ChStateCount_total.nTotalCh = g_nMaxDGTCh;
		memset(g_ChStateCount_pcm, 0, sizeof(CHSTATECOUNT)*MAX_PCM_NUM);
		memset(g_ChStateCount_siptrunk, 0, sizeof(SIPCOUNT)*MAX_SIP_TRUNKS);
	}
	//+++ end+++ added by ym for 集中管理 2015/11/11

	wsprintf(szValue,"%d",g_nMaxPcmNum);
	WritePrivateProfileString(pszMainKey,"totalPcm",szValue,infoFile);
	for(int sip = 0; sip <MAX_SIP_GROUPS; sip++)
	{
		g_sipCallCnt[sip].unCurCallInNum = 0;
		g_sipCallCnt[sip].unCurCallOutNum = 0;
	}

#if defined(SMG3064_MO)||defined(SH_SUPPORT)
		PGLOBALCALLCOUNTSH_ITEM pCallCnt = NULL;
		pCallCnt = &g_glbcallcnt.shInfo_cnt;
		pCallCnt->unCurShNum = 0;
#endif

	for (int pcm = 0;pcm < g_nMaxPcmNum;pcm++)
	{
		if (g_pcmTrunk[pcm].bAuthorizationState == FALSE)
		{
			//状态显示不可用
			wsprintf(szSubKey,"pcmStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"0x483",infoFile);
			wsprintf(szSubKey,"linkStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"-2",infoFile);
			wsprintf(szSubKey,"isdnlinkStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"5",infoFile);
			wsprintf(szSubKey,"chSipTrunkIndex%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1",infoFile);
			wsprintf(szSubKey,"chRemoteBlockStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2",infoFile);
			wsprintf(szSubKey,"chLocalBlockStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2,-2",infoFile);
			wsprintf(szSubKey,"chTalkTime%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0",infoFile);
			wsprintf(szSubKey,"chCallinfo%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1,||-1",infoFile);
			wsprintf(szSubKey,"chStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,"11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11,11",infoFile);

			continue;
		}
		nCurCallInNum = 0;
		nCurCallOutNum = 0;
		CtiGetPcmLinkStatus(pcm, &wPcmLinkStatus);

		wsprintf(szValue,"0x%x",wPcmLinkStatus);
		wsprintf(szSubKey,"pcmStatus%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szValue,infoFile);

		/* +++ start +++Add by gb problem:OS-6970 统计PCM 端口的状态错误原因*/
		if(wPcmLinkStatus != 0 &&  wPcmLinkStatus != g_nOldStatus[pcm])
		{	
			if(wPcmLinkStatus &  0x1) //bit0
			{
				g_stPcmErrorCounter[pcm].wPcmLinkLoss++;
				wsprintf(szSubKey,"pcmLinkLoss%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmLinkLoss);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x2) //bit1
			{
				g_stPcmErrorCounter[pcm].wPcmLinkLossOutTime++;
				wsprintf(szSubKey,"pcmLinkLossOutTime%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmLinkLossOutTime);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x4) //bit2
			{
				g_stPcmErrorCounter[pcm].wPcmCASResync++;
				wsprintf(szSubKey,"pcmCASResync%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmCASResync);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x8) //bit3
			{
				g_stPcmErrorCounter[pcm].wPcmCRCReSync++;
				wsprintf(szSubKey,"pcmCRCReSync%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmCRCReSync);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x10) //bit4
			{
				g_stPcmErrorCounter[pcm].wPcmRemoteAlarm++;
				wsprintf(szSubKey,"pcmRemoteAlarm%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmRemoteAlarm);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x20)//bit5
			{
				g_stPcmErrorCounter[pcm].wPcmSignalAlarm++;
				wsprintf(szSubKey,"pcmSignalAlarm%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmSignalAlarm);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x40)//bit6
			{
				g_stPcmErrorCounter[pcm].wPcmTSAlarm++;
				wsprintf(szSubKey,"pcmTSAlarm%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmTSAlarm);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x80)//bit7
			{
				g_stPcmErrorCounter[pcm].wPcmSignalAlarm++;
				wsprintf(szSubKey,"pcmSignalLoss%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmSignalAlarm);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x200)//bit9
			{
				g_stPcmErrorCounter[pcm].wPcmMFAlarm++;
				wsprintf(szSubKey,"pcmMFAlarm%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmMFAlarm);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
			if(wPcmLinkStatus & 0x400)//bit10
			{
				g_stPcmErrorCounter[pcm].wPcmOpenCircuit++;
				wsprintf(szSubKey,"pcmOpenCircuit%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmOpenCircuit);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
				if (nPcmLinkStatus[pcm] != ALARM_RED)
				{
					nPcmLinkStatus[pcm] = ALARM_RED;
#ifdef SMG3064_MO
					memset(szInfoStatus, 0, sizeof(szInfoStatus));
					snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPCM:%d:%d", pcm, nPcmLinkStatus[pcm]);
					sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
					SendSNMPTrap(TRAP_PCM_ALARM, pcm, ALARM_RED);
#endif
				}
			}
			else 
			{
				if (nPcmLinkStatus[pcm] != ALARM_YELLOW)
				{
					nPcmLinkStatus[pcm] = ALARM_YELLOW;
#ifdef SMG3064_MO
					memset(szInfoStatus, 0, sizeof(szInfoStatus));
					snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPCM:%d:%d", pcm, nPcmLinkStatus[pcm]);
					sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
					SendSNMPTrap(TRAP_PCM_ALARM, pcm, ALARM_YELLOW);
#endif
				}
			}
			if(wPcmLinkStatus & 0x800)//bit11
			{
				g_stPcmErrorCounter[pcm].wPcmShortCircuit++;
				wsprintf(szSubKey,"pcmShortCircuit%d",pcm);
				wsprintf(szValue,"%d",g_stPcmErrorCounter[pcm].wPcmShortCircuit);
				WritePrivateProfileString(pszMainErrorKey,szSubKey,szValue,infoFile);
			}
		}
		//记录PCM 端口 的上一次的link状态
		g_nOldStatus[pcm] = wPcmLinkStatus;
		/* +++end +++Add by gb problem:OS-6970 统计PCM 端口的状态错误原因*/
		memset(szChStatus,0,sizeof(szChStatus));
		memset(szCallinfo,0,sizeof(szCallinfo));
		//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		memset(szCallTalktime, 0, sizeof(szCallTalktime));
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
		memset(szDTMFinfoTDM,0,sizeof(szDTMFinfoTDM));
		memset(szDTMFinfoIP,0,sizeof(szDTMFinfoIP));
		memset(szChLocalBlockStatus,0,sizeof(szChLocalBlockStatus));
		memset(szChRemoteBlockStatus,0,sizeof(szChRemoteBlockStatus));
		memset(szSipTrunk,0,sizeof(szSipTrunk));
		int nStartCh = g_pcmInfo[pcm].nStartCh;
		int nPcmRemoteBlockStatus = -2;
		//+++ start+++ added by ym for 集中管理 2015/11/11
		if (g_SNMPInfo.nEnable == SNMP_FOR_DCMS)
		{
			g_ChStateCount_pcm[pcm].nTotalCh = g_pcmInfo[pcm].nEndCh - g_pcmInfo[pcm].nStartCh + 1;
		}
		//+++ end+++ added by ym for 集中管理 2015/11/11
		if(g_pchmng[nStartCh].nChType == CTI_TUP_CH)
		{
			nPcmRemoteBlockStatus = CtiGetRemotePcmBlockStatus(pcm,1);
		}
		else if (g_pchmng[nStartCh].nChType == CTI_ISUP_CH)
		{
			nPcmRemoteBlockStatus = CtiGetRemotePcmBlockStatus(pcm,0);
		}
		if (nPcmRemoteBlockStatus < 0)
		{
			nPcmRemoteBlockStatus = -2;
		}
		char szTmpPcmRemoteBlockStatus[8]={0};
		sprintf(szTmpPcmRemoteBlockStatus,"%d",nPcmRemoteBlockStatus);
		strcat(szPcmRemoteBlockStatus,szTmpPcmRemoteBlockStatus);
		if (pcm < g_nMaxPcmNum-1)
		{
			strcat(szPcmRemoteBlockStatus,",");
		}
		for (i=g_pcmInfo[pcm].nStartCh;i<=g_pcmInfo[pcm].nEndCh;i++)
		{
			int nChStatus = CtiGetChState(i);
			int nChRemoteBlockStatus = -2;
			int	nChLocalBlockStatus = -2;
			int nSipTrunkIndex = -1;
			if(g_pchmng[i].nChType != CTI_TUP_CH)
			{//ISUP、ISDN
				nChLocalBlockStatus = CtiGetLocalChBlockStatus(i);
				if(nChLocalBlockStatus < 0)
					nChLocalBlockStatus = -2;
			}
			if(g_pchmng[i].nChType == CTI_TUP_CH || g_pchmng[i].nChType == CTI_ISUP_CH)
			{//ISUP、TUP
				nChRemoteBlockStatus = CtiGetRemoteChBlockStatus(i);
				if(nChRemoteBlockStatus < 0)
					nChRemoteBlockStatus = -2;
			}
			if(g_pchmng[i].nState == GWS_IN_CONNECTED || g_pchmng[i].nState == GWS_OUT_CONNECTED)
				nChStatus = CTI_CALL_TALKING;

			if(nChStatus == CTI_CALL_PENDING && CtiGetPendingReason(i) == CTI_PEND_WaitBckStpMsg)
			{

				nChStatus = 13;//新增加挂起状态码，标记来话挂起
			}

			//+++ start+++ added by ym for 集中管理 2015/11/11
			if (g_SNMPInfo.nEnable == SNMP_FOR_DCMS)
			{
				CountChState(nChStatus, pcm);
				CountSIPTrunk(i, nChStatus);
			}
			//+++ end+++ added by ym for 集中管理 2015/11/11
#if  defined(SMG3064_MO)||defined(SH_SUPPORT)
			pgwCh = GetGwCh(i);
			if (pgwCh->nState == GWS_OUT_WAIT_SHAIHAO  && GetGwCh(pgwCh->nBindCh) != NULL)
			{
				pCallCnt->unCurShNum ++;
			}
#endif

			if (nChStatus == CTI_CALL_RINGING || nChStatus == CTI_CALL_TALKING || nChStatus == CTI_CALL_PENDING 
				|| nChStatus == CTI_CALL_WAIT_REMOTE_PICKUP || nChStatus == 13 
				|| nChStatus == CTI_ISUP_WaitRLC
				|| nChStatus == CTI_ISUP_WaitDialAnswer 
				|| nChStatus == CTI_ISDN_OUT_WAIT_NET_RESPONSE
				|| nChStatus == CTI_ISDN_OUT_PLCTI_APPEND_NO
				|| nChStatus == CTI_TUP_WaitDialAnswer
				)//这些状态认为处于呼叫中
			{
				pgwCh = GetGwCh(i);
				PGWCH pgwBindCh = GetGwCh(pgwCh->nBindCh);
					//+++ start+++ added by gb for DS-42218
				if (pgwCh->nCallDir == CALL_IN)
				{
					++nCurCallInNum;
					for(nLoop = 0;nLoop<g_nSipCallCntNum;nLoop++)
					{
						if(pgwBindCh != NULL && pgwBindCh->nRemoteId  >= 0 && pgwBindCh->nRemoteId < MAX_SIP_GROUPS)
						{
							if(!strcmp(g_sipCallCnt[nLoop].szRemoteAddr,g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr))
							{
								g_sipCallCnt[nLoop].unCurCallInNum++;
								nSipTrunkIndex = pgwBindCh->nRemoteId;
								break;
							}
						}
					}
				}
				else if (pgwCh->nCallDir == CALL_OUT)
				{
					++nCurCallOutNum;
					for(nLoop = 0;nLoop<g_nSipCallCntNum;nLoop++)
					{
						if(pgwBindCh != NULL && pgwBindCh->nRemoteId  >= 0 && pgwBindCh->nRemoteId < MAX_SIP_GROUPS)
						{
							if(!strcmp(g_sipCallCnt[nLoop].szRemoteAddr,g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr))
							{
								g_sipCallCnt[nLoop].unCurCallOutNum++;
								nSipTrunkIndex = pgwBindCh->nRemoteId;
								break;
							}
						}
					}
				}
				//+++ end+++ added by gb for DS-42218
			}
			char szTmpChstatus[8];
			char szTmpChLocalBlockStatus[8];
			char szTmpChRemoteBlockStatus[8];
			char szTmpSipTrunk[8];
			wsprintf(szTmpChstatus,"%d",nChStatus);
			wsprintf(szTmpCalldir,"%d",g_pchmng[i].nCallDir);
			wsprintf(szTmpChLocalBlockStatus,"%d",nChLocalBlockStatus);
			wsprintf(szTmpChRemoteBlockStatus,"%d",nChRemoteBlockStatus);
			wsprintf(szTmpSipTrunk,"%d",nSipTrunkIndex);
			strcat(szChStatus,szTmpChstatus);
			strcat(szCallinfo,g_pchmng[i].szCallerId);
			strcat(szCallinfo,"|");
			strcat(szCallinfo,g_pchmng[i].szCalledId);
			strcat(szCallinfo,"|");
			strcat(szCallinfo,szTmpCalldir);
			strcat(szSipTrunk,szTmpSipTrunk);
			strcat(szChLocalBlockStatus,szTmpChLocalBlockStatus);
			strcat(szChRemoteBlockStatus,szTmpChRemoteBlockStatus);
			//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
			if( nChStatus == CTI_CALL_TALKING)
			{
				pgwCh = GetGwCh(i);
				if(pgwCh  != NULL)
				{
					nTalkTime = pgwCh->dwTalkingTime/1000;
					if(pgwCh->dwTalkingTime%1000 > 0)
						nTalkTime++;
				}
				char szTmpTalkTime[20];
				wsprintf(szTmpTalkTime, "%d", nTalkTime);
				strcat(szCallTalktime, szTmpTalkTime);
			}
			else
			{
				strcat(szCallTalktime, "0");
			}
			//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
			if (i<g_pcmInfo[pcm].nEndCh)
			{
				strcat(szChStatus,",");
				strcat(szCallinfo,",");
				//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
				strcat(szCallTalktime, ",");
				//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率

				strcat(szChLocalBlockStatus,",");
				strcat(szChRemoteBlockStatus,",");
				strcat(szSipTrunk,",");
			}

			//+++START+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16
			if (nChStatus == CTI_CALL_RINGING || nChStatus == CTI_CALL_TALKING || nChStatus == CTI_CALL_WAIT_REMOTE_PICKUP)
			{
				if (UpdateCallMonitor(nTotalTalkingChNum, i, nChStatus))
					nTotalTalkingChNum++;
			}
			//+++END+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16
		}
		wsprintf(szSubKey,"IPToTel_Cur%d",pcm);
		wsprintf(szValue,"%u",nCurCallOutNum);
		WritePrivateProfileString("GLOBALCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_Cur%d",pcm);
		wsprintf(szValue,"%u",nCurCallInNum);
		WritePrivateProfileString("GLOBALCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"IPToTel_PcmTotal%d",pcm);
		wsprintf(szValue,"%u",g_pcmCallCnt[pcm].unTotalCallOut);
		WritePrivateProfileString("GLOBALCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_PcmTotal%d",pcm);
		wsprintf(szValue,"%u",g_pcmCallCnt[pcm].unTotalCallIn);
		WritePrivateProfileString("GLOBALCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"IPToTel_PcmSuccess%d",pcm);
		wsprintf(szValue,"%u",g_pcmCallCnt[pcm].unSuccessCallOut);
		WritePrivateProfileString("GLOBALCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_PcmSuccess%d",pcm);
		wsprintf(szValue,"%u",g_pcmCallCnt[pcm].unSuccessCallIn);
		WritePrivateProfileString("GLOBALCALLCOUNT",szSubKey,szValue,infoFile);

		//+++START+++added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16
		wsprintf(szSubKey, "IPToTel_PcmSuccess_Snmp%d", pcm);
		wsprintf(szValue, "%u", g_pcmCallCnt[pcm].unSuccessCallOut2);
		WritePrivateProfileString("GLOBALCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_PcmSuccess_Snmp%d", pcm);
		wsprintf(szValue, "%u", g_pcmCallCnt[pcm].unSuccessCallIn2);
		WritePrivateProfileString("GLOBALCALLCOUNT", szSubKey, szValue, infoFile);
		//+++ END+++ added by ym for DS-40508 客户需要数字网关提供E1使用量的数据(呼叫成功数只统计进入通话的) 2015/09/16

		wsprintf(szSubKey,"chStatus%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szChStatus,infoFile);
		wsprintf(szSubKey,"chCallinfo%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szCallinfo,infoFile);
		//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		wsprintf(szSubKey, "chTalkTime%d", pcm);
		WritePrivateProfileString(pszMainKey, szSubKey, szCallTalktime, infoFile);
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
		
		wsprintf(szSubKey,"chLocalBlockStatus%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szChLocalBlockStatus,infoFile);
		wsprintf(szSubKey,"chRemoteBlockStatus%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szChRemoteBlockStatus,infoFile);
		wsprintf(szSubKey,"chSipTrunkIndex%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szSipTrunk,infoFile);

		if(g_pcmInfo[pcm].nSSxMode == CTI_SSXMODE_SS7)
		{
			
		}
		else if (g_pcmInfo[pcm].nSSxMode == CTI_SSXMODE_SS1)
		{//1号信令的16时隙链路状态根据0时隙的同步值判断

			char szTmpLinkStatus[8] = {0};
			wsprintf(szTmpLinkStatus,"0x%x",wPcmLinkStatus);
			wsprintf(szSubKey,"Ss1linkStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,szTmpLinkStatus,infoFile);
		}
		else
		{//isdn
			int nlinkStatus;
			int pL3Start = -1;
			int nL2D_L3Atom = -1;
			int nL3_L2DAtom = -1;
			int nRef_ind = -1;
			char szTmpLinkStatus[8] = {0};
			CtiISDNGetStatus(pcm,&pL3Start,&nlinkStatus,&nL2D_L3Atom,&nL3_L2DAtom,&nRef_ind);
			wsprintf(szTmpLinkStatus,"%d",nlinkStatus);
			
			wsprintf(szSubKey,"isdnlinkStatus%d",pcm);
			WritePrivateProfileString(pszMainKey,szSubKey,szTmpLinkStatus,infoFile);
			if(nlinkStatus == 7)
			{//pri up
				if(nISDNStatus[pcm] != 1)
				{
					nISDNStatus[pcm] = 1;
					SendSNMPTrap(TRAP_PRI_ALARM, pcm, 1);
				}
			}
			else
			{//pri down
				if(nISDNStatus[pcm] != 0)
				{
					nISDNStatus[pcm] = 0;
					SendSNMPTrap(TRAP_PRI_ALARM, pcm, 0);
				}
			}
			if(nlinkStatus == 7 || nlinkStatus == 8)
			{//pri up
				if(nISDNStatus[pcm] != 1)
				{
					nISDNStatus[pcm] = 1;
#ifdef SMG3064_MO
					memset(szInfoStatus, 0, sizeof(szInfoStatus));
					snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPRI:%d:%d", pcm, nISDNStatus[pcm]);
					sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
					SendSNMPTrap(TRAP_PRI_ALARM, pcm, 1);
#endif
				}
			}
			else
			{//pri down
				if(nISDNStatus[pcm] != 0)
				{
					nISDNStatus[pcm] = 0;
#ifdef SMG3064_MO
					memset(szInfoStatus, 0, sizeof(szInfoStatus));
					snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPRI:%d:%d", pcm, nISDNStatus[pcm]);
					sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
					SendSNMPTrap(TRAP_PRI_ALARM, pcm, 0);
#endif
				}
			}
			if(wPcmLinkStatus == 0)
			{
				//同步值正常，ISDN链路状态也正常时才发green
				if(nPcmLinkStatus[pcm] != ALARM_GREEN && nISDNStatus[pcm] == 1)
				{
					if (nPcmLinkStatus[pcm] != -1)
					{
#ifdef SMG3064_MO
						memset(szInfoStatus, 0, sizeof(szInfoStatus));
						snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPCM:%d:%d", pcm, ALARM_GREEN);
						sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
								0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
						SendSNMPTrap(TRAP_PCM_ALARM, pcm, ALARM_GREEN);
#endif
					}
					nPcmLinkStatus[pcm] = ALARM_GREEN;
				}
				if(nPcmLinkStatus[pcm] != ALARM_YELLOW && nISDNStatus[pcm] == 0)
				{
					nPcmLinkStatus[pcm] = ALARM_YELLOW;
#ifdef SMG3064_MO
					memset(szInfoStatus, 0, sizeof(szInfoStatus));
					snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPCM:%d:%d", pcm, nPcmLinkStatus[pcm]);
					sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
					SendSNMPTrap(TRAP_PCM_ALARM, pcm, ALARM_YELLOW);
#endif
				}
			}
		}



		if(wPcmLinkStatus == 0 && (g_pcmInfo[pcm].nSSxMode == CTI_SSXMODE_SS1 || g_pcmInfo[pcm].nSSxMode == CTI_SSXMODE_SS7))
		{//不是断路   
			if ((g_ChStateCount_pcm[pcm].nUsedCh + g_ChStateCount_pcm[pcm].nIdleCh) > 0)
			{//有可用通道，信令正常
				if (nPcmLinkStatus[pcm] != ALARM_GREEN)
				{
					if (nPcmLinkStatus[pcm] != -1)
					{
#ifdef SMG3064_MO
						memset(szInfoStatus, 0, sizeof(szInfoStatus));
						snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPCM:%d:%d", pcm, ALARM_GREEN);
						sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
								0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
						SendSNMPTrap(TRAP_PCM_ALARM, pcm, ALARM_GREEN);
#endif
					}
					nPcmLinkStatus[pcm] = ALARM_GREEN;
				}
			}
			else
			{//无可用通道，信令异常
				if (nPcmLinkStatus[pcm] != ALARM_YELLOW)
				{
					nPcmLinkStatus[pcm] = ALARM_YELLOW;
#ifdef SMG3064_MO
					memset(szInfoStatus, 0, sizeof(szInfoStatus));
					snprintf(szInfoStatus, sizeof(szInfoStatus), "TRAPPCM:%d:%d", pcm, nPcmLinkStatus[pcm]);
					sendto(g_skCtrl, szInfoStatus, strlen(szInfoStatus)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
					SendSNMPTrap(TRAP_PCM_ALARM, pcm, ALARM_YELLOW); 
#endif
				}
			}
		}

		
		int nlinkStatus = -2;
#ifdef SMG3064_MO
		nlinkStatus = CtiGetMtp2Status(pcm);
#else
		if(g_pcmInfo[pcm].nLinkIndex < 0)
		{
			nlinkStatus = -2;
		}
		else
		{
			nlinkStatus = CtiGetMtp2Status(g_pcmInfo[pcm].nLinkIndex);
		}
#endif
		if(nlinkStatus < 0)
		{
			nlinkStatus = -2;
		}
		char szLinkStatus[8];
		wsprintf(szLinkStatus,"%d",nlinkStatus);
		
		wsprintf(szSubKey,"linkStatus%d",pcm);
		WritePrivateProfileString(pszMainKey,szSubKey,szLinkStatus,infoFile);
	}
	wsprintf(szSubKey,"pcmRemoteBlockStatus");
	WritePrivateProfileString(pszMainKey,szSubKey,szPcmRemoteBlockStatus,infoFile);

	//+++START+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
	if (g_nListenCh != -1)
	{
		CtiChToPcmTs(g_nListenCh, &nPcm, &nTs);
	}
	wsprintf(szCallinfo, "%d", nPcm);
	WritePrivateProfileString("CALLGLOBAL", "ListenPcm", szCallinfo, SMG_INFO3_FILE);
	wsprintf(szCallinfo, "%d", nTs);
	WritePrivateProfileString("CALLGLOBAL", "ListenTs", szCallinfo, SMG_INFO3_FILE);
	//+++END+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24

	//+++START+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16
	wsprintf(szCallinfo, "%d", nTotalTalkingChNum);
	WritePrivateProfileString("CALLGLOBAL", "ChCallNum", szCallinfo, SMG_INFO3_FILE);
	fWriteCfgA(SMG_INFO3_FILE);
	//+++END+++added by ym for DS-38309 关于深圳云之讯的需求 监控呼叫信息 2015/7/16

	//add by gb for sip call count

	sprintf(szValue,"%d",g_nSipCallCntNum);
	WritePrivateProfileString("SIPCALLCOUNT","SipTrunkNum",szValue,infoFile);
	for(int sip=0;sip<g_nSipCallCntNum; sip++)
	{  
		wsprintf(szSubKey,"RemoteAddr%d",sip);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,g_sipCallCnt[sip].szRemoteAddr,infoFile);

		wsprintf(szSubKey,"IPToTel_SipCur%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].unCurCallOutNum);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);
			
		wsprintf(szSubKey,"TelToIP_SipCur%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].unCurCallInNum);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"IPToTel_SipSuccess%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].unSuccessCallOut);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_SipSuccess%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].unSuccessCallIn);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey, "IPToTel_SipSuccessA%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unSuccessCallOut2);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_SipSuccessA%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unSuccessCallIn2);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey,"IPToTel_SipTotal%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].unTotalCallOut);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_SipTotal%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].unTotalCallIn);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);
		
		//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		wsprintf(szSubKey,"IPToTel_SipTotalTalking%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].dwTotalCallOutTalking);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);

		wsprintf(szSubKey,"TelToIP_SipTotalTalking%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].dwTotalCallInTalking);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);
	
		if( g_sipCallCnt[sip].dwSipReceiveInviteNum >= g_nPreInviteNum[sip])
			g_sipCallCnt[sip].dwSipReceiveInviteNumRate = g_sipCallCnt[sip].dwSipReceiveInviteNum - g_nPreInviteNum[sip];
		else
			g_sipCallCnt[sip].dwSipReceiveInviteNumRate = 0;
		
		g_nPreInviteNum[sip] = g_sipCallCnt[sip].dwSipReceiveInviteNum;
		g_sipCallCnt[sip].dwSipReceiveInviteNumRate = (int)g_sipCallCnt[sip].dwSipReceiveInviteNumRate;
		wsprintf(szSubKey,"SipReceiveInviteNumRate%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].dwSipReceiveInviteNumRate);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);
		
		g_sipCallCnt[sip].dwSipReceiveInviteNum = CtiGetSipInviteNum(g_sipCallCnt[sip].szRemoteAddr);
		wsprintf(szSubKey,"SipReceiveInviteNum%d",sip);
		wsprintf(szValue,"%u",g_sipCallCnt[sip].dwSipReceiveInviteNum);
		WritePrivateProfileString("SIPCALLCOUNT",szSubKey,szValue,infoFile);
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
	}
	
	if(g_CallerInfo_IP2Tel.dwAllowCallOutcnt>0 && g_ndeleSelected == 0)
	{
		wsprintf(szValue,"%d", g_CallerInfo_IP2Tel.dwCount);
		WritePrivateProfileString("CallOutCnt_IP2Tel","CallerNum",szValue,SMG_CALLOUTCNT_FILE);
		for(i=0;i<g_CallerInfo_IP2Tel.dwCount && i<MAX_CALLERPOOL_NUM; i++)
		{
			memset(szSubKey,0,64);
			wsprintf(szSubKey,"CurCallOutcnt%d",i);
			wsprintf(szValue,"%d", g_CallerInfo_IP2Tel.dwCurCallOutcnt[i]);
			WritePrivateProfileString("CallOutCnt_IP2Tel",szSubKey,szValue,SMG_CALLOUTCNT_FILE);
		}
		fWriteCfgA(SMG_CALLOUTCNT_FILE);
		fCloseCfgA(SMG_CALLOUTCNT_FILE);
		g_ndeleSelected = 1;
	}	
}

void UpdateModuleType()
{
	char szValue[256];
#if defined(SR120)
	strcpy(szValue,"sr120");
#elif defined(UMG4EM)
	strcpy(szValue,"umg4em");
#else
	strcpy(szValue,"2120Mo");
#endif
	WritePrivateProfileString("Version","DeviceModel",szValue,SMG_INFO_FILE);
	system("rm /usr/local/apache/htdocs/.htaccess");
}


#ifdef UNIWAY_FR
int UpdateModuleTypeAuto()
{
	int i = 0;
	char szSubKey[256];
	char szValue[256];

	for (i = 0; i < MAX_MODULE_NUM; i++)
	{
		sprintf(szSubKey,"Status%d",i+1);
		sprintf(szValue,"%d",g_nModuleState[i]);
		WritePrivateProfileString("ModelStatus",szSubKey,szValue,SMG_INFO_FILE);

		sprintf(szValue,"%s","NULL");
		if (g_nModuleType[i] == UNIWAY_SMG1)
		{
			sprintf(szValue,"%s",UNIWAY_SMG1_STR);
		}
		else if (g_nModuleType[i] == UNIWAY_SMG2)
		{
			sprintf(szValue,"%s",UNIWAY_SMG2_STR);
		}
		else if (g_nModuleType[i] == UNIWAY_SMG4)
		{
			sprintf(szValue,"%s",UNIWAY_SMG4_STR);
		}
		else if (g_nModuleType[i] == UNIWAY_SMG5)
		{
			sprintf(szValue,"%s",UNIWAY_SMG5_STR);
		}
		sprintf(szSubKey,"DeviceModel%d",i+1);
		WritePrivateProfileString("Version",szSubKey,szValue,SMG_INFO_FILE);
	}
}
#endif

inline void CountChState(int nState, int nPcm)
{
	if (nState == CTI_CALL_TALKING)
	{
		g_ChStateCount_total.nTalkingCh++;
#if !defined(SBC_500) && !defined(SBC_1000)  && !defined(SBC60)
		g_ChStateCount_pcm[nPcm].nTalkingCh++;
#endif
	}
	if (nState == CTI_CALL_STANDBY)
	{
		g_ChStateCount_total.nIdleCh++;
#if !defined(SBC_500) && !defined(SBC_1000) &&  !defined(SBC60)
		g_ChStateCount_pcm[nPcm].nIdleCh++;
#endif
	}
	if (nState != CTI_CALL_STANDBY && nState != CTI_CALL_UNAVAILABLE && nState != CTI_CALL_RemoteBlock
		&& nState != CTI_CALL_LocalBlock && nState != CTI_TUP_WaitPcmReset && nState != CTI_ISUP_WaitReset
		&& nState != CTI_ISUP_LocallyBlocked && nState != CTI_ISUP_RemotelyBlocked)
	{
		g_ChStateCount_total.nUsedCh++;
#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SBC60)
		g_ChStateCount_pcm[nPcm].nUsedCh++;
#endif
	}

	return;
}

inline void CountSIPTrunk(int nCh, int nState)
{
	if (nState == CTI_CALL_TALKING)
	{
		PGWCH pgwCh = GetGwCh(nCh);
		PGWCH pgwBindCh = GetGwCh(pgwCh->nBindCh);
		if (pgwBindCh != NULL)
		{
			if (pgwBindCh->nCallDir == 0)
				g_ChStateCount_siptrunk[pgwBindCh->nRemoteId].nIP2PSTNTalkingCh++;
			else
				g_ChStateCount_siptrunk[pgwBindCh->nRemoteId].nPSTN2IPTalkingCh++;
		}
	}
}
static inline char *strip_space(char *str)
{
	while (*str == ' ')
		str++;
	return str;
}

char* getField(char *a_line, char *delim, int count)
{
	int i = 0;
	char *tok;
	char* pSafe=NULL;
	tok = strtok_r(a_line, delim, &pSafe);
	while (tok)
	{
		if (i == count)
			break;
		i++;
		tok = strtok_r(NULL, delim, &pSafe);
	}
	if (tok && isdigit(*tok))
		return tok;
	
	return NULL;
}

static long long getIfStatistic(char *interface, int type)
{
	int found_flag = 0;
	int skip_line = 2;
	char buf[1024], *field, *semiColon = NULL;
	FILE *fp = fopen("/proc/net/dev", "r");
	if (!fp)
	{
		printf("no proc?\n");
		return -1;
	}
	
	while (fgets(buf, 1024, fp))
	{
		char *ifname;
		if (skip_line != 0)
		{
			skip_line--;
			continue;
		}
		if (!(semiColon = strchr(buf, ':')))
			continue;
		*semiColon = '\0';
		ifname = buf;
		ifname = strip_space(ifname);
		if (!strcmp(ifname, interface))
		{
			found_flag = 1;
			break;
		}
	}
	fclose(fp);
	
	semiColon++;
	
	switch (type)
	{
	case RXBYTE:
		if ((field = getField(semiColon, " ", 0)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case RXPACKET:
		if ((field = getField(semiColon, " ", 1)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case RXERRORPACKET:
		if ((field = getField(semiColon, " ", 2)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case RXDROPPACKET:
		if ((field = getField(semiColon, " ", 3)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case TXBYTE:
		if ((field = getField(semiColon, " ", 8)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case TXPACKET:
		if ((field = getField(semiColon, " ", 9)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case TXERRORPACKET:
		if ((field = getField(semiColon, " ", 10)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	case TXDROPPACKET:
		if ((field = getField(semiColon, " ", 11)))
		{
			return strtoll(field, NULL, 10);
		}
		break;
	}
	return -1;
}

void GetNetStatus(int port)
{
	unsigned short buffer[5];
	FILE* fp = NULL;
	char szFilePath[64] = "";
	char pStatusValue[16] = "";
	
	buffer[0] = 13;
	buffer[1] = port;
	if(CtiDeviceIOCmd2(0, buffer) == 0)
	{
		sprintf(szFilePath,"/tmp/eth%d",port);
		fp = fopen(szFilePath,"w");
		if(fp)
		{
			sprintf(pStatusValue,"%d,%d,%d",buffer[2],buffer[3],buffer[4]);
			if(fputs(pStatusValue,fp)<0)
			{
				LogWrite(LOG_ERROR,"read vlanport:%d,port:%d error:%s\n",port,buffer[0],strerror(errno));
			}
			fclose(fp);
		}
	}
	return;
}

bool UpdateCallMonitor(int nIndex, int i, int nChStatus)
{
	char szSubKey[256] = { 0 };
	char szCallinfo[1024] = { 0 };
	struct tm* ptm;
	char szStartTime[128] = { 0 };
	char szRemoteAddr[128] = { 0 };
	char szLastTime[64] = { 0 };
	char szCaller[256] = { 0 };
	char szCalled[256] = { 0 };
	char szTempCaller[256] = { 0 };
	char szTempCalled[256] = { 0 };
	int nPcm, nTs,nDay,nHour,nMin,nSec;
	long seconds = 0,tv_sec = 0;
	char * p;
	char *q;
	char *temp;
	int len = 0,nBindCh = -1;
	int nCallDir = g_pchmng[i].nCallDir;

	nBindCh = g_pchmng[i].nBindCh;
	tv_sec = g_pchmng[i].StartTime.tv_sec;
	if (tv_sec == 0 && nCallDir == 1 && nBindCh!=-1)
	{
		tv_sec = g_pchmng[nBindCh].StartTime.tv_sec;
	}
	seconds = g_pchmng[i].dwStateLastTime / 1000;
	if (nBindCh != -1)
	{
		strcpy(szTempCaller,g_pchmng[nBindCh].szCallerId);
		strcpy(szTempCalled,g_pchmng[nBindCh].szCalledId);
		wsprintf(szRemoteAddr, "%s", g_pchmng[nBindCh].szRemoteAddr);
	}
	else
	{
		wsprintf(szRemoteAddr, "--");
	}
	//主叫 //被叫
	if (nCallDir == 0)
	{//PSTN -->IP
		if (nBindCh != -1)
		{
			if(szTempCaller != NULL)
			{
				p = strrchr(szTempCaller, '@');
				q = strstr(szTempCaller, "<sip:");
				if(p != NULL)
				{
					if(q != NULL)
					{
						len = strlen(q)-strlen(p);
						strncpy(szCaller, q+5, (len-5)>255?255:(len-5));
						szCaller[len-5] = '\0';
					}
					else
					{
						q = szTempCaller;
						if( q != NULL)
						{
							len = strlen(q)-strlen(p);
							strncpy(szCaller, q, len>255?255:len);
							szCaller[len] = '\0';
						}
					}
				}
			}
			
			if (szTempCalled != NULL)
			{
				p = strrchr(szTempCalled, '@');
				q = strstr(szTempCalled, "<sip:");
				if(p != NULL)
				{
					if(q != NULL)
					{
						len = strlen(q)-strlen(p);
						strncpy(szCalled, q+5, (len-5)>255?255:(len-5));
						szCalled[len-5] = '\0';
					}
					else
					{
						q = szTempCalled;
						if( q != NULL)
						{
							len = strlen(q)-strlen(p);
							strncpy(szCalled, q, len>255?255:len);
							szCalled[len] = '\0';
						}
					}
				}		
				
			}
		}
		
	}
	else if (nCallDir == 1)
	{//IP-->PSTN
		strcpy(szCaller, g_pchmng[i].szCallerId);
		strcpy(szCalled, g_pchmng[i].szCalledId);
	}
	//指定主叫号码
	if (g_callMonitorConditons.bEnalbeMonitorCaller)
	{
		if (NULL == strstr(szCaller, g_callMonitorConditons.szMonitorCaller))
			return false;
	}

	//指定被叫号码
	if (g_callMonitorConditons.bEnableMonitorCalled)
	{
		if (NULL == strstr(szCalled, g_callMonitorConditons.szMonitorCalled))
			return false;
	}
	
	//指定远端地址
	if (g_callMonitorConditons.bEnableMonitorRemoteAddr)
	{
		if (NULL == strstr(szRemoteAddr, g_callMonitorConditons.szMonitorRemoteAddr))
			return false;
	}


	//转换通话开始时间
	if (g_pchmng[i].StartTime.tv_sec != 0)
	{
		ptm = localtime(&tv_sec);
		snprintf(szStartTime, sizeof(szStartTime)-1, "%04d-%02d-%02d %02d:%02d:%02d",
			ptm->tm_year + 1900,
			ptm->tm_mon + 1,
			ptm->tm_mday,
			ptm->tm_hour,
			ptm->tm_min,
			ptm->tm_sec
			);
	}
	else
	{
		if (nCallDir == 1 && nBindCh != -1)
		{
			ptm = localtime(&tv_sec);
			snprintf(szStartTime, sizeof(szStartTime)-1, "%04d-%02d-%02d %02d:%02d:%02d",
				ptm->tm_year + 1900,
				ptm->tm_mon + 1,
				ptm->tm_mday,
				ptm->tm_hour,
				ptm->tm_min,
				ptm->tm_sec
				);
		}
		else
			wsprintf(szStartTime, "");
	}

	
	//pcm ts calldir siptrunk  status caller called starttime 持续时长
	CtiChToPcmTs(i, &nPcm, &nTs);
	if (seconds < 86400)
	{
		nHour = floor((seconds / 3600) % 24);
		nMin = (int)floor(seconds / 60) % 60;
		nSec = seconds % 60;
		wsprintf(szLastTime, "%02d:%02d:%02d", nHour, nMin, nSec);
	}
	else
	{
		nDay = floor(seconds / 86400);
		nHour = floor((seconds / 3600) % 24);
		nMin = (int)floor(seconds / 60) % 60;
		nSec = seconds % 60;
		wsprintf(szLastTime, "%dd %02d:%02d:%02d", nDay, nHour, nMin, nSec);
	}
	wsprintf(szCallinfo, "%d,%d,%d,%s,%d,%s,%s,%s,%s", nPcm, nTs, nCallDir, szRemoteAddr, nChStatus, szCaller, szCalled, szStartTime, szLastTime);
	wsprintf(szSubKey, "ChCallInfo%d", nIndex);
	WritePrivateProfileString("CALLINFO", szSubKey, szCallinfo, SMG_INFO3_FILE);
	return true;
}

bool UpdateRmtCallMonitor(int i, int nChStatus)
{
	char szSubKey[256] = { 0 };
	char szCallinfo[1024] = { 0 };
	char szRemoteAddr[128] = { 0 };
	char szCaller[256] = { 0 };
	char szCalled[256] = { 0 };
	char szTempCaller[256] = { 0 };
	char szTempCalled[256] = { 0 };
	int nPcm;
	char *p;
	char *q;
	char *temp;
	int len = 0,nBindCh = -1;
	int nCallDir = g_pchmng[i].nCallDir;

	nBindCh = g_pchmng[i].nBindCh;
	
	if (nBindCh != -1)
	{
		strcpy(szTempCaller,g_pchmng[nBindCh].szCallerId);
		strcpy(szTempCalled,g_pchmng[nBindCh].szCalledId);
		wsprintf(szRemoteAddr, "%s", g_pchmng[nBindCh].szRemoteAddr);
	}
	else
	{
		wsprintf(szRemoteAddr, "--");
	}
	
	//主叫 //被叫
	if (nCallDir == 0)
	{//PSTN -->IP
		if (nBindCh != -1)
		{
			if(szTempCaller != NULL)
			{
				p = strchr(szTempCaller, '@');
				q = strstr(szTempCaller, "<sip:");
				if(p != NULL)
				{
					if(q != NULL)
					{
						len = strlen(q)-strlen(p);
						strncpy(szCaller, q+5, (len-5)>255?255:(len-5));
						szCaller[len-5] = '\0';
					}
					else
					{
						q = szTempCaller;
						if( q != NULL)
						{
							len = strlen(q)-strlen(p);
							strncpy(szCaller, q, len>255?255:len);
							szCaller[len] = '\0';
						}
					}
				}
			}
			
			if (szTempCalled != NULL)
			{
				p = strchr(szTempCalled, '@');
				q = strstr(szTempCalled, "<sip:");
				if(p != NULL)
				{
					if(q != NULL)
					{
						len = strlen(q)-strlen(p);
						strncpy(szCalled, q+5, (len-5)>255?255:(len-5));
						szCalled[len-5] = '\0';
					}
					else
					{
						q = szTempCalled;
						if( q != NULL)
						{
							len = strlen(q)-strlen(p);
							strncpy(szCalled, q, len>255?255:len);
							szCalled[len] = '\0';
						}
					}
				}		
				
			}
		}
		
	}
	else if (nCallDir == 1)
	{//IP-->PSTN
		strcpy(szCaller, g_pchmng[i].szCallerId);
		strcpy(szCalled, g_pchmng[i].szCalledId);
	}

	//指定主叫号码
	if (g_RmtCallMonitorConditons.bEnalbeMonitorCaller)
	{
		if (NULL == strstr(szCaller, g_RmtCallMonitorConditons.szMonitorCaller))
			return false;
	}

	//指定被叫号码
	if (g_RmtCallMonitorConditons.bEnableMonitorCalled)
	{
		if (NULL == strstr(szCalled, g_RmtCallMonitorConditons.szMonitorCalled))
			return false;
	}

	//指定远端地址
	if (g_RmtCallMonitorConditons.bEnableMonitorRemoteAddr)
	{
		if (NULL == strstr(szRemoteAddr, g_RmtCallMonitorConditons.szMonitorRemoteAddr))
			return false;
	}

	return true;
}

bool UpdateRmtFrCallMonitor(int* nCPcm, int* nCTs, char* szCallInfo)
{
	int a1, a2, a3, a4, a5, a6, a7, a8, a9;
	char szTmp[256] = { 0 };
	char szCaller[256] = { 0 };
	char szCalled[256] = { 0 };
	char szRemoteAddr[256] = { 0 };
	char *p;
	char *q;

	if (szCallInfo == NULL)
	{
		return false;
	}
	//ChCallInfo0=0,1,0,169.254.1.100:5060,3,88861158,114,2017-03-10 17:07:48,10:46:55
	sscanf(szCallInfo, "%d,%d,%d,%d.%d.%d.%d:%d,%d,%s", &a1,&a2,&a3,&a4,&a5,&a6,&a7,&a8,&a9,szTmp);

	*nCPcm = a1;
	*nCTs  = a2;

	p = strstr(szTmp, ",");
	if (p == NULL)
	{
		return false;
	}
	strncpy(szCaller, szTmp, p-szTmp);

	q = strstr(p+1, ",");
	if (q == NULL)
	{
		return false;
	}
	strncpy(szCalled, p, q-p);

	LogWrite(LOG_INFO, "UpdateRmtFrCallMonitor %d %d %s %s", a1, a2, szCaller, szCalled);

	//指定主叫号码
	if (g_RmtCallMonitorConditons.bEnalbeMonitorCaller)
	{
		if (NULL == strstr(szCaller, g_RmtCallMonitorConditons.szMonitorCaller))
			return false;
	}

	//指定被叫号码
	if (g_RmtCallMonitorConditons.bEnableMonitorCalled)
	{
		if (NULL == strstr(szCalled, g_RmtCallMonitorConditons.szMonitorCalled))
			return false;
	}

	//指定远端地址
	if (g_RmtCallMonitorConditons.bEnableMonitorRemoteAddr)
	{
		if (NULL == strstr(szRemoteAddr, g_RmtCallMonitorConditons.szMonitorRemoteAddr))
			return false;
	}

	return true;
}

bool UpdateSboCallMonitor(int nIndex, PGWCH pgwCh)
{
	char infoFile[256] = { 0 };
	char szSubKey[256] = { 0 };
	char szCallinfo[1024] = { 0 };
	struct tm* ptm;
	char szStartTime[128] = { 0 };
	char szLastTime[64] = { 0 };
	char szCaller[256] = { 0 };
	char szCalled[256] = { 0 };
	char szRemoteAddr[256] = { 0 };
	int nDay, nHour, nMin, nSec;
	long seconds = 0, tv_sec = 0;
	int len = 0, nBindCh = -1;
	int nCallDir = pgwCh->nCallDir;
	int nAppCh = pgwCh->nCh;

	if (g_nMaxPcmNum > 0)
	{
		strcpy(infoFile, "/usr/local/apache/htdocs/Config/info3_1");
	}
	else
	{
		strcpy(infoFile, "/usr/local/apache/htdocs/Config/info3");
	}

	if (pgwCh->nBindCh == -1 || nCallDir != 0)
		return false;

	tv_sec = pgwCh->StartTime.tv_sec;
	seconds = pgwCh->dwStateLastTime / 1000;
	strcpy(szCaller, pgwCh->szCallerId);
	strcpy(szCalled, pgwCh->szCalledId);
	strcpy(szRemoteAddr, pgwCh->szRemoteAddr);

	//指定主叫号码
	if (g_callMonitorConditons.bEnalbeMonitorCaller)
	{
		if (NULL == strstr(szCaller, g_callMonitorConditons.szMonitorCaller))
			return false;
	}

	//指定被叫号码
	if (g_callMonitorConditons.bEnableMonitorCalled)
	{
		if (NULL == strstr(szCalled, g_callMonitorConditons.szMonitorCalled))
			return false;
	}

	//指定远端地址
	if (g_callMonitorConditons.bEnableMonitorRemoteAddr)
	{
		if (NULL == strstr(szRemoteAddr, g_callMonitorConditons.szMonitorRemoteAddr))
			return false;
	}


	//转换通话开始时间
	ptm = localtime(&tv_sec);
	snprintf(szStartTime, sizeof(szStartTime)-1, "%04d-%02d-%02d %02d:%02d:%02d",
		ptm->tm_year + 1900,
		ptm->tm_mon + 1,
		ptm->tm_mday,
		ptm->tm_hour,
		ptm->tm_min,
		ptm->tm_sec
		);

	//持续时间
	if (seconds < 86400)
	{
		nHour = floor((seconds / 3600) % 24);
		nMin = (int)floor(seconds / 60) % 60;
		nSec = seconds % 60;
		wsprintf(szLastTime, "%02d:%02d:%02d", nHour, nMin, nSec);
	}
	else
	{
		nDay = floor(seconds / 86400);
		nHour = floor((seconds / 3600) % 24);
		nMin = (int)floor(seconds / 60) % 60;
		nSec = seconds % 60;
		wsprintf(szLastTime, "%dd %02d:%02d:%02d", nDay, nHour, nMin, nSec);
	}

	//通道 呼叫方向 状态 主叫 被叫  通话开始时间 通话持续时间
	wsprintf(szCallinfo, "%d,%d,%s,%d,%s,%s,%s,%s", nAppCh, nCallDir, szRemoteAddr, CTI_CALL_TALKING, szCaller, szCalled, szStartTime, szLastTime);
	wsprintf(szSubKey, "ChCallInfo%d", nIndex);
	WritePrivateProfileString("CALLINFO", szSubKey, szCallinfo, infoFile);
	return true;
}
//更新IP通道状态信息
void UpdateIPChStatus()
{
	char* pszMainKey = "IPSTATUS";
	int nStatus = -1;
	char szValue[256];
	char szCallTalktime[4900]={0};
	char szSubKey[256];
	char infoFile[256];
	char info3File[256];
	char szChStatus[128] = { 0 };
	char szSipTrunk[128] = {0};
	char szCallinfo[8192] = { 0 };
	int i = 0;
	int nCurCallInNum = 0;
	int nCurCallOutNum = 0;
	char szTmpCalldir[8];
	int nLine = 0;
	int nSipTrunkIndex;
	int nTalkTime;
	PGWCH pgwCh;
	PGWCH pgwBindCh;
	int nLoop;
	int nListenChg = -1;

	if (g_nMaxPcmNum > 0)
	{
		strcpy(info3File, "/usr/local/apache/htdocs/Config/info3_1");
	}
	else
	{
		strcpy(info3File, "/usr/local/apache/htdocs/Config/info3");
	}

	static int nTotalTalkingChNum = 0;

	memset(infoFile, 0, sizeof(infoFile));
#ifdef PPC_LINUX
	strcpy(infoFile, "/usr/local/apache/htdocs/Config/info");
#else
	SetAbsPath("info", infoFile);
#endif

	nTotalTalkingChNum = 0;
	//+++START+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
#if defined(SBO2000_FR)
		if (g_nListenCh != -1)
			nListenChg = g_nListenCh%32;
#elif defined(SBO2000_MO)
		nListenChg = g_nListenChg;
#else
		nListenChg = 0;
#endif
	wsprintf(szCallinfo, "%d", nListenChg);
	WritePrivateProfileString("CALLGLOBAL", "ListenChg", szCallinfo, info3File);
	wsprintf(szCallinfo, "%d", g_nListenCh);
	WritePrivateProfileString("CALLGLOBAL", "ListenTs", szCallinfo, info3File);
	//+++END+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24

	for (int sip = 0; sip <MAX_SIP_GROUPS; sip++)
	{
		g_sipCallCnt[sip].unCurCallInNum = 0;
		g_sipCallCnt[sip].unCurCallOutNum = 0;
	}

	//++start++ add by fangbo for DS-58264, 2017-12-13 sbc 集中管理
	if (g_SNMPInfo.nEnable == SNMP_FOR_DCMS)
	{
		g_ChStateCount_total.nTalkingCh = 0;
		g_ChStateCount_total.nIdleCh = 0;
		g_ChStateCount_total.nUsedCh = 0;
	}
	//++end++ add by fangbo for DS-58264, 2017-12-13 sbc 集中管理

	for (i = 0; i < g_nMaxCh; i++)
	{
		//每32个IP通道作为一行
		if (i % 32 == 0)
		{
			memset(szChStatus, 0, sizeof(szChStatus));
			memset(szCallinfo, 0, sizeof(szCallinfo));
			memset(szSipTrunk,0,sizeof(szSipTrunk));
			memset(szCallTalktime, 0, sizeof(szCallTalktime));
		}
		nLine = i / 32;
		
		int nChStatus = CtiGetChState(i);
		nSipTrunkIndex = -1;

		if (nChStatus == CTI_CALL_PENDING && CtiGetPendingReason(i) == CTI_PEND_WaitBckStpMsg)
		{
			nChStatus = 13;//新增加挂起状态码，标记来话挂起
		}

		//++start++ add by fangbo for DS-58264, 2017-12-13 sbc 集中管理
		if (g_SNMPInfo.nEnable == SNMP_FOR_DCMS)
		{
			CountChState(nChStatus, 0);
		}
		//++end++ add by fangbo for DS-58264, 2017-12-13 sbc 集中管理
		
		if (nChStatus == CTI_CALL_RINGING
			|| nChStatus == CTI_CALL_TALKING
			|| nChStatus == CTI_CALL_PENDING
			|| nChStatus == CTI_CALL_WAIT_REMOTE_PICKUP
			|| nChStatus == 13
			|| nChStatus == CTI_ISUP_WaitRLC
			|| nChStatus == CTI_ISUP_WaitDialAnswer
			|| nChStatus == CTI_ISDN_OUT_PLCTI_APPEND_NO
			|| nChStatus == CTI_TUP_WaitDialAnswer
			|| nChStatus == CTI_CALL_VOIP_SESSION_PROCEEDING
			)//这些状态认为处于呼叫中
		{
			PGWCH pgwCh = GetGwCh(i);
			if (pgwCh->nCallDir == CALL_IN)
			{
				++nCurCallInNum;
				nSipTrunkIndex = pgwCh->nInSIPTrunkIndex;
				for (nLoop = 0; nLoop<g_nSipCallCntNum; nLoop++)
				{
					if (nSipTrunkIndex >= 0 && nSipTrunkIndex < MAX_SIP_GROUPS)
					{
						if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[nSipTrunkIndex].szRemoteAddr))
						{
							g_sipCallCnt[nLoop].unCurCallOutNum++;
							break;
						}
					}
				}
			}
			else if (pgwCh->nCallDir == CALL_OUT)
			{
				++nCurCallOutNum;
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
				for (nLoop = 0; nLoop<g_nSipCallCntNum; nLoop++)
				{
					if (pgwBindCh != NULL && pgwCh->nRemoteId >= 0 && pgwCh->nRemoteId < MAX_SIP_GROUPS)
					{
						if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
						{
							g_sipCallCnt[nLoop].unCurCallInNum++;
							break;
						}
					}
				}
			}
		}
		if( nChStatus == CTI_CALL_TALKING)
		{
			pgwCh = GetGwCh(i);
			if(pgwCh  != NULL)
			{
				nTalkTime = pgwCh->dwTalkingTime/1000;
				if(pgwCh->dwTalkingTime%1000 > 0)
					nTalkTime++;
			}
			char szTmpTalkTime[20];
			wsprintf(szTmpTalkTime, "%d", nTalkTime);
			strcat(szCallTalktime, szTmpTalkTime);

			//+++START+++added by ym for DS-38309 SBO支持监听功能 2016/01/13
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if (pgwCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh != NULL && pgwBindCh->nChType == CTI_SIP_CH)
			{
				if (UpdateSboCallMonitor(nTotalTalkingChNum, pgwCh))
					nTotalTalkingChNum++;
			}
			//+++END+++added by ym for DS-38309 SBO支持监听功能 2016/01/13

		}
		else
		{
			strcat(szCallTalktime, "0");
		}
		char szTmpChstatus[8];
		char szTmpSipTrunk[8];
		wsprintf(szTmpChstatus, "%d", nChStatus);
		wsprintf(szTmpCalldir, "%d", g_pchmng[i].nCallDir);
		wsprintf(szTmpSipTrunk,"%d",nSipTrunkIndex);
		strcat(szChStatus, szTmpChstatus);
		strcat(szCallinfo, g_pchmng[i].szCallerId);
		strcat(szCallinfo, "|");
		strcat(szCallinfo, g_pchmng[i].szCalledId);
		strcat(szCallinfo, "|");
		strcat(szCallinfo, szTmpCalldir);
		strcat(szSipTrunk,szTmpSipTrunk);

		if(i %32 != 31)
		{
			strcat(szChStatus, ",");
			strcat(szCallinfo, ",");
			strcat(szSipTrunk,",");
			strcat(szCallTalktime, ",");
		}

		wsprintf(szSubKey, "chStatus%d", nLine);
		WritePrivateProfileString(pszMainKey, szSubKey, szChStatus, infoFile);
		wsprintf(szSubKey, "chCallinfo%d", nLine);
		WritePrivateProfileString(pszMainKey, szSubKey, szCallinfo, infoFile);
		wsprintf(szSubKey,"chSipTrunkIndex%d",nLine);
		WritePrivateProfileString(pszMainKey,szSubKey,szSipTrunk,infoFile);
		wsprintf(szSubKey, "chTalkTime%d", nLine);
		WritePrivateProfileString(pszMainKey, szSubKey, szCallTalktime, infoFile);
	}


	//add by gb for sip call count
	//+++ start+++ added by gb for DS-42218
	sprintf(szValue, "%d", g_nSipCallCntNum);
	WritePrivateProfileString("SIPCALLCOUNT", "SipTrunkNum", szValue, infoFile);
	for (int sip = 0; sip<g_nSipCallCntNum; sip++)
	{
		wsprintf(szSubKey, "RemoteAddr%d", sip);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, g_sipCallCnt[sip].szRemoteAddr, infoFile);
		//+++ end+++ added by gb for DS-42218
		wsprintf(szSubKey, "IPToTel_SipCur%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unCurCallOutNum);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_SipCur%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unCurCallInNum);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "IPToTel_SipSuccess%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unSuccessCallOut);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_SipSuccess%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unSuccessCallIn);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "IPToTel_SipSuccessA%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unSuccessCallOut2);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_SipSuccessA%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unSuccessCallIn2);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "IPToTel_SipTotal%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unTotalCallOut);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_SipTotal%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].unTotalCallIn);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		//+++START+++added by gb for DS-41134 增加平均通话时长
		wsprintf(szSubKey, "IPToTel_SipTotalTalking%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].dwTotalCallOutTalking);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		wsprintf(szSubKey, "TelToIP_SipTotalTalking%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].dwTotalCallInTalking);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		if (g_sipCallCnt[sip].dwSipReceiveInviteNum >= g_nPreInviteNum[sip])
			g_sipCallCnt[sip].dwSipReceiveInviteNumRate = g_sipCallCnt[sip].dwSipReceiveInviteNum - g_nPreInviteNum[sip];
		else
			g_sipCallCnt[sip].dwSipReceiveInviteNumRate = 0;

		g_nPreInviteNum[sip] = g_sipCallCnt[sip].dwSipReceiveInviteNum;
		g_sipCallCnt[sip].dwSipReceiveInviteNumRate = (int)g_sipCallCnt[sip].dwSipReceiveInviteNumRate;
		wsprintf(szSubKey, "SipReceiveInviteNumRate%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].dwSipReceiveInviteNumRate);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);

		g_sipCallCnt[sip].dwSipReceiveInviteNum = CtiGetSipInviteNum(g_sipCallCnt[sip].szRemoteAddr);
		wsprintf(szSubKey, "SipReceiveInviteNum%d", sip);
		wsprintf(szValue, "%u", g_sipCallCnt[sip].dwSipReceiveInviteNum);
		WritePrivateProfileString("SIPCALLCOUNT", szSubKey, szValue, infoFile);
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
	}

	//+++START+++added by ym for DS-38309 SBO支持监听功能 2016/01/13
	wsprintf(szCallinfo, "%d", nTotalTalkingChNum);
	WritePrivateProfileString("CALLGLOBAL", "ChCallNum", szCallinfo, info3File);
	fWriteCfgA(info3File);
	//+++END+++added by ym for DS-38309 SBO支持监听功能 2016/01/13

}

void UpdateNetInfo()
{
	char szEthInfo[256] = {0};
	char szValue[128] = {0};
	char szEth[16] = {0};
#ifdef UNIWAY_FR
	long long Eth0TxByteNow = getIfStatistic("eth1",TXBYTE);
	long long Eth0RxByteNow = getIfStatistic("eth1",RXBYTE);
	long long Eth1TxByteNow = getIfStatistic("eth2",TXBYTE);
	long long Eth1RxByteNow = getIfStatistic("eth2",RXBYTE);
#else
	#ifdef B60L
		long long Eth0TxByteNow = getIfStatistic("eth0.100",TXBYTE);
		long long Eth0RxByteNow = getIfStatistic("eth0.100",RXBYTE);
		long long Eth1TxByteNow = getIfStatistic("eth0.200",TXBYTE);
		long long Eth1RxByteNow = getIfStatistic("eth0.200",RXBYTE);
	#else
		long long Eth0TxByteNow = getIfStatistic("eth0",TXBYTE);
		long long Eth0RxByteNow = getIfStatistic("eth0",RXBYTE);
		long long Eth1TxByteNow = getIfStatistic("eth1",TXBYTE);
		long long Eth1RxByteNow = getIfStatistic("eth1",RXBYTE);
	#endif
#endif	
	DWORD dwTimeNow = GetTickCount();
	static long long Eth0TxByte = Eth0TxByteNow;
	static long long Eth0RxByte = Eth0RxByteNow;
	static long long Eth1TxByte = Eth1TxByteNow;
	static long long Eth1RxByte = Eth1RxByteNow;
	static DWORD dwTime = dwTimeNow;
	long long speed = 0;
	
	for(int i=0; i<2; i++)
	{
#ifdef UNIWAY_FR	
		wsprintf(szEth,"eth%d",i+1);
#else
		#ifdef B60L
		wsprintf(szEth,"eth0.%d",(i+1)*100);
		#else
		wsprintf(szEth,"eth%d",i);
		#endif
#endif		
		//接收总数据包
		wsprintf(szValue,"%lld",getIfStatistic(szEth,RXPACKET));
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//接收错误包数
		wsprintf(szValue,"%lld",getIfStatistic(szEth,RXERRORPACKET));
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//接收丢包数
		wsprintf(szValue,"%lld",getIfStatistic(szEth,RXDROPPACKET));
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//下行速率
		if(i == 0)
		{
			if(Eth0RxByteNow == Eth0RxByte)
				speed = 0;
			else
				speed = (Eth0RxByteNow - Eth0RxByte)*1000/(dwTimeNow-dwTime);
			Eth0RxByte = Eth0RxByteNow;
		}
		else
		{
			if(Eth1RxByteNow == Eth1RxByte)
				speed = 0;
			else
				speed = (Eth1RxByteNow - Eth1RxByte)*1000/(dwTimeNow-dwTime);
			Eth1RxByte = Eth1RxByteNow;
		}
		wsprintf(szValue,"%lld",speed);
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//发送总数据包
		wsprintf(szValue,"%lld",getIfStatistic(szEth,TXPACKET));
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//发送错误包数
		wsprintf(szValue,"%lld",getIfStatistic(szEth,TXERRORPACKET));
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//发送丢包数
		wsprintf(szValue,"%lld",getIfStatistic(szEth,TXDROPPACKET));
		strcat(szEthInfo,szValue);
		strcat(szEthInfo,",");
		//上行速率
		if(i == 0)
		{
			if(Eth0TxByteNow == Eth0TxByte)
				speed = 0;
			else
				speed = (Eth0TxByteNow - Eth0TxByte)*1000/(dwTimeNow-dwTime);
			Eth0TxByte = Eth0TxByteNow;
		}
		else
		{
			if(Eth1TxByteNow == Eth1TxByte)
				speed = 0;
			else
				speed = (Eth1TxByteNow - Eth1TxByte)*1000/(dwTimeNow-dwTime);
			Eth1TxByte = Eth1TxByteNow;
		}		
		wsprintf(szValue,"%lld",speed);
		strcat(szEthInfo,szValue);

	#ifdef B60L
		wsprintf(szEth,"eth%d",i);
	#endif
		WritePrivateProfileString("EthInfo",szEth,szEthInfo,SMG_INFO_FILE);	
		
		memset(szEthInfo,0,sizeof(szEthInfo));
	}
	dwTime = dwTimeNow;
#ifdef UNIWAY_FR
	system("ethtool eth1 > eth0info");
	system("ethtool eth2 > eth1info");
#elif B60L 
	//system("ethtool eth0.100 > eth0info");
	//system("ethtool eth0.200 > eth1info");
	GetNetStatus(0);
	GetNetStatus(1);
#else
	system("ethtool eth0 > eth0info");
	system("ethtool eth1 > eth1info");
#endif	
}


extern int ReadMacFromArpFile(char* szIPRemote, PUCHAR pucMac);

//每10秒更新一次SR500的mac地址
void UpdateSR500MacAddr()
{
	//读取arp文件
	char szSystemCmd[1024] = "";
	sprintf(szSystemCmd,"ping %s -c 1 -s 56 -W 1 > temp12345",g_globalrule.szShaihaoAddr);
	system(szSystemCmd);

	//读取该地址，如果读不到，那只能ping网关地址了，再读
	int nRes = ReadMacFromArpFile(g_globalrule.szShaihaoAddr,g_ucRemoteMac);
	if (nRes == -1)	//没有读到，那么继续读网关地址
	{
		if (g_globalrule.nRelayEth == 0) //如果是网口0发送筛号，那么获取网口0对应默认网关的mac，取决于配置项
		{
			sprintf(szSystemCmd, "ping %s -c 1 -s 56 -W 1 > temp12345", g_globalrule.szGateWayArray[g_globalrule.nRelayEth==0?0:1]);
			system(szSystemCmd);
			ReadMacFromArpFile(g_globalrule.szGateWayArray[g_globalrule.nRelayEth==0?0:1], g_ucRemoteMac);
		}
		else
		{
			sprintf(szSystemCmd, "ping %s -c 1 -s 56 -W 1 > temp12345", g_globalrule.szGateWayArray[g_globalrule.nRelayEth==0?0:1]);
			system(szSystemCmd);
			ReadMacFromArpFile(g_globalrule.szGateWayArray[g_globalrule.nRelayEth==0?0:1], g_ucRemoteMac);
		}
	}
}


//+++ start+++ added by ym for 集中管理 2015/11/11
char* Explode(char *a_line, char *delim, int count)
{
	int i = 0;
	char *tok;
	char* pSafe=NULL;
	tok = strtok_r(a_line, delim, &pSafe);
	while (tok)
	{
		if (i == count)
			break;
		i++;
		tok = strtok_r(NULL, delim, &pSafe);
	}
	if (tok)
		return tok;

	return NULL;
}


int GetInfoFromFile(char *path, char *key, char *delim, int count, char *res)
{
	char buf[1024];
	char *p = NULL;
	char *pt = NULL;
	int nResult = 0;
	FILE *fp = fopen(path, "r");
	if (!fp)
		return -1;
	while (fgets(buf, 1024, fp))
	{
		p = strstr(buf, key);
		if (p != NULL)
		{
			if (pt = Explode(p, delim, count))
			{
				strcpy(res, pt);
				nResult = 1;
			}
			break;
		}
	}
	fclose(fp);

	return nResult;
}

int GetCpuUsage(char *path)
{
	char szUsage[128];
	char sztemp[128];
	u64 nUsage = 0;

	FILE *fp;
	char buf[128];
	char cpu[5];
	u64 user, nice, sys, idle, iowait, irq, softirq;

	static u64 all1=0, all2=0, idle1=0, idle2=0;
	u64 usage = 0;

#if 0
	memset(szUsage, 0, sizeof(szUsage));
	memset(sztemp, 0, sizeof(sztemp));
	system("top -n 1 |grep CPU: > cpuusage");
	if (GetInfoFromFile("cpuusage", "nic", " ", 1, sztemp) == 1)
	{
		if (strstr(sztemp, "%") != NULL)
			strncpy(szUsage, sztemp, strlen(sztemp) - 1);
		else
			strcpy(szUsage, sztemp);
		nUsage = 100 - atoi(szUsage);
		sprintf(szUsage, "%d", nUsage);
		WritePrivateProfileString("CPUInfo", "Usage", szUsage, path);
	}
#else
	fp = fopen("/proc/stat", "r");
	if (fp == NULL)
	{
		perror("fopen:");
		return 0;
	}

	fgets(buf, sizeof(buf), fp);

	sscanf(buf, "%s%lld%lld%lld%lld%lld%lld%lld", cpu, &user, &nice, &sys, &idle, &iowait, &irq, &softirq);

	if (all1 == 0 && idle1 == 0)
	{
		all1 = user + nice + sys + idle + iowait + irq + softirq;
		idle1 = idle;
	}
	else
	{
		all2 = user + nice + sys + idle + iowait + irq + softirq;
		idle2 = idle;

		if (all2 - all1 > 0)
		{
			//计算出整数部分
			usage = ((all2 - all1 - (idle2 - idle1)) * 100) / (all2 - all1);
			//printf("cpu use = %d\n", usage);
			g_usage = usage;
			sprintf(szUsage, "%lld", usage);
			WritePrivateProfileString("CPUInfo", "Usage", szUsage, path);
		}

		//copy all2 idle2 to all1 all2
		all1 = all2;
		idle1 = idle2;
	}
	fclose(fp);
#endif

	return usage;
}


int GetSysRuntime()
{
	char buf[64];
	int n = 90;

	FILE *fp = fopen("/proc/uptime","r");
	if(fp)
	{
		memset(buf,0,sizeof(buf));
		fgets(buf,64,fp);
		if(buf)
			n = atoi(buf);
		fclose(fp);
		
	}
	
	return n;
}

//CPU Temperature
int GetCpuTemperature(const char *fileName)
{
	char buf[64];
	int n = -1;

	FILE *fp = fopen(fileName,"r");
	if(fp)
	{
		memset(buf,0,sizeof(buf));
		fgets(buf,64,fp);
		if(buf)
			n = atoi(buf);
		fclose(fp);
		
	}
	
	return n;
}

int GetMemoryUsage(const char *fileName)
{
	char szUsed[128];
	char szTotal[128];

	memset(szTotal, 0, sizeof(szTotal));
	memset(szUsed, 0, sizeof(szUsed));
	system("free -k > meminfo");
	if (GetInfoFromFile("meminfo", "Mem", " ", 1, szTotal) == 1 
			&& (GetInfoFromFile("meminfo", "Mem", " ", 2, szUsed) == 1))

	{
		return (atoi(szUsed)*100)/atoi(szTotal);
	}
		
	return 0;
}


int GetMemoryInfo(char *path)
{
	char szUsed[128];
	char szTotal[128];

	memset(szTotal, 0, sizeof(szTotal));
	memset(szUsed, 0, sizeof(szUsed));
	system("free -k > meminfo");
	if (GetInfoFromFile("meminfo", "Mem", " ", 1, szTotal) == 1)
		WritePrivateProfileString("MemInfo", "Total", szTotal, path);
	if (GetInfoFromFile("meminfo", "Mem", " ", 2, szUsed) == 1)
		WritePrivateProfileString("MemInfo", "Used", szUsed, path);

	return 0;
}

int GetFlashInfo(char *path)
{
	system("df > flashinfo");
	char szTotal[128];
	char szUsed[128];
	memset(szTotal, 0, sizeof(szTotal));
	memset(szUsed, 0, sizeof(szUsed));

	if (GetInfoFromFile("flashinfo", "mtdblock", " ", 1, szTotal) == 1)
		WritePrivateProfileString("FlashInfo", "Total", szTotal, path);
	if (GetInfoFromFile("flashinfo", "mtdblock", " ", 2, szUsed) == 1)
		WritePrivateProfileString("FlashInfo", "Used", szUsed, path);

	return 0;
}

int GetEthInfo(char *path, int eth)
{
	char buf[1024];
	char sztemp[128];
	char szStatus[128];

	memset(szStatus, 0, sizeof(szStatus));
	sprintf(sztemp, "eth%dinfo", eth);
	if (GetInfoFromFile(sztemp, "detected", " ", 1, szStatus) == 1)
	{
		sprintf(sztemp, "Connect%d", eth);
		if (strstr(szStatus, "yes"))
			WritePrivateProfileString("EthInfo", sztemp, "1", path);
		else
			WritePrivateProfileString("EthInfo", sztemp, "0", path);
	}

	return 0;
}


int EthLinkDetect(char *path, int eth)
{
	char buf[1024];
	char sztemp[128];
	char szStatus[128];
	static int nEthStatus[2] = {-1,-1};
	char szWarning[256];

	memset(szStatus, 0, sizeof(szStatus));
	sprintf(sztemp, "eth%dinfo", eth);
	if (GetInfoFromFile(sztemp, "detected", " ", 1, szStatus) == 1)
	{
		sprintf(sztemp, "Connect%d", eth);
		if (strstr(szStatus, "yes"))
		{
			if(nEthStatus[eth] != 1)
			{
				nEthStatus[eth] = 1;
				SendSNMPTrap(TRAP_ETH_LINK_DETECT, eth, nEthStatus[eth]);
			}
		}
		else
		{
			if(nEthStatus[eth] != 0)
			{
				if (-1 != nEthStatus[eth])
				{//只有 可用 变 不可用 时候才写告警信息 
					sprintf(szWarning,"eth%d is down!", eth);
					WriteRunInfo("warning.log",szWarning,1);
				}
				nEthStatus[eth] = 0;
				SendSNMPTrap(TRAP_ETH_LINK_DETECT, eth, nEthStatus[eth]);
			}
		}
	}

	return 0;
}

void SendSNMPTrap(int type, int index, int status)
{
	char szTrap[512];
	char sztemp[256];
	if(g_SNMPInfo.nNotifycationEnable)
	{
		sprintf(szTrap,"/usr/local/snmp/bin/snmptrap -v 2c -c %s %s:%s '' SYNWAY-GW-MIB::",
				g_SNMPInfo.szCommunity,g_SNMPInfo.szIP,g_SNMPInfo.szPort);
		switch(type)
		{
		case TRAP_ETH_LINK_DETECT:
			if(status == 0)
			{
				sprintf(sztemp,"networkAlarm SYNWAY-GW-MIB::networkAlarm.%d s 'down' &", index);
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"networkAlarm SYNWAY-GW-MIB::networkAlarm.%d s 'up' &", index);
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_SIP_TRUNK_STATUS:
			if(status == 0)
			{
				sprintf(sztemp,"siptrunkAlarm SYNWAY-GW-MIB::siptrunkAlarm.%d s 'down' &", index);
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"siptrunkAlarm SYNWAY-GW-MIB::siptrunkAlarm.%d s 'up' &", index);
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_PRI_ALARM:
			if(status == 0)
			{
				sprintf(sztemp,"priAlarm SYNWAY-GW-MIB::priAlarm.%d s 'down' &", index);
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"priAlarm SYNWAY-GW-MIB::priAlarm.%d s 'up' &", index);
				strcat(szTrap,sztemp);
			}
			printf("cmd=%s\n",szTrap);
			system(szTrap);
			break;
		case TRAP_PCM_ALARM:
			if(status == ALARM_RED)
			{
				sprintf(sztemp,"pcmAlarm SYNWAY-GW-MIB::pcmAlarm.%d s 'red alarm' &", index);
				strcat(szTrap,sztemp);
			}
			else if(status == ALARM_YELLOW)
			{
				sprintf(sztemp,"pcmAlarm SYNWAY-GW-MIB::pcmAlarm.%d s 'yellow alarm' &", index);
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"pcmAlarm SYNWAY-GW-MIB::pcmAlarm.%d s 'green alarm' &", index);
				strcat(szTrap,sztemp);
			}
			printf("cmd=%s\n",szTrap);
			system(szTrap);
			break;
		case TRAP_SIP_TRUNK_REG:
			if(status == -1)
			{
				sprintf(sztemp,"sipTrunkRegAlarm SYNWAY-GW-MIB::sipTrunkRegAlarm.%d s 'alarm' &",index);
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"sipTrunkRegAlarm SYNWAY-GW-MIB::sipTrunkRegAlarm.%d s 'normal' &",index);
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_CPU_TEMPRATURE:
			if(status == -1)
			{
				sprintf(sztemp,"cpuTempratureAlarm SYNWAY-GW-MIB::cpuTempratureAlarm s 'alarm' &");
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"cpuTempratureAlarm SYNWAY-GW-MIB::cpuTempratureAlarm s 'normal' &");
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_MEM_USAGE:
			if(status == -1)
			{
				sprintf(sztemp,"memUsedAlarm SYNWAY-GW-MIB::memUsedAlarm s 'alarm' &");
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"memUsedAlarm SYNWAY-GW-MIB::memUsedAlarm s 'normal' &");
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_CPU_USAGE:
			if(status == -1)
			{
				sprintf(sztemp,"cpuUsedAlarm SYNWAY-GW-MIB::cpuUsedAlarm s 'alarm' &");
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"cpuUsedAlarm SYNWAY-GW-MIB::cpuUsedAlarm s 'normal' &");
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_CALL_RATE:
			if(status == -1)
			{
				sprintf(sztemp,"highRateCallAlarm SYNWAY-GW-MIB::highRateCallAlarm s 'alarm' &");
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"highRateCallAlarm SYNWAY-GW-MIB::highRateCallAlarm s 'normal' &");
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_CALL_CONNECT_RATE:
			if(status == -1)
			{
				sprintf(sztemp,"lowConnectionRateAlarm SYNWAY-GW-MIB::lowConnectionRateAlarm s 'alarm' &");
				strcat(szTrap,sztemp);
			}
			else
			{
				sprintf(sztemp,"lowConnectionRateAlarm SYNWAY-GW-MIB::lowConnectionRateAlarm s 'normal' &");
				strcat(szTrap,sztemp);
			}
			system(szTrap);
			break;
		case TRAP_SVR_REBOOT:
			sprintf(sztemp,"svrRebootAlarm SYNWAY-GW-MIB::svrRebootAlarm s 'alarm' &");
			strcat(szTrap,sztemp);
			system(szTrap);
			break;
		case TRAP_SYS_REBOOT:
			sprintf(sztemp,"sysRebootAlarm SYNWAY-GW-MIB::sysRebootAlarm s 'alarm' &");
			strcat(szTrap,sztemp);
			system(szTrap);
			break;
		default:
			break;
		}
	}

	return;
}


void GetChStateCount(char *path)
{
	char szCount[128];
	char szMainKey[128];
	char szSubKey[128];
	int i, count;
	
	//total
	wsprintf(szCount, "%d", g_ChStateCount_total.nTotalCh);
	WritePrivateProfileString("ChStateCount", "Total", szCount, path);
	wsprintf(szCount, "%d", g_ChStateCount_total.nIdleCh);
	WritePrivateProfileString("ChStateCount", "Idle", szCount, path);
	wsprintf(szCount, "%d", g_ChStateCount_total.nTalkingCh);
	WritePrivateProfileString("ChStateCount", "Talking", szCount, path);
	wsprintf(szCount, "%d", g_ChStateCount_total.nUsedCh);
	WritePrivateProfileString("ChStateCount", "Used", szCount, path);

	//pcm
	for (i = 0; i<g_nMaxPcmNum; i++)
	{
		wsprintf(szMainKey, "Pcm%d", i);
		wsprintf(szCount, "%d", g_ChStateCount_pcm[i].nTotalCh);
		WritePrivateProfileString(szMainKey, "Total", szCount, path);
		wsprintf(szCount, "%d", g_ChStateCount_pcm[i].nIdleCh);
		WritePrivateProfileString(szMainKey, "Idle", szCount, path);
		wsprintf(szCount, "%d", g_ChStateCount_pcm[i].nTalkingCh);
		WritePrivateProfileString(szMainKey, "Talking", szCount, path);
		wsprintf(szCount, "%d", g_ChStateCount_pcm[i].nUsedCh);
		WritePrivateProfileString(szMainKey, "Used", szCount, path);
	}
	//sip trunk
	for (i = 0, count = 0; i<MAX_SIP_TRUNKS; i++)
	{
		if (g_sip4Call[i].bUsed == 1 && strlen(g_sip4Call[i].szRemoteAddr) > 0)
		{
			wsprintf(szSubKey, "IP%d", count);
			WritePrivateProfileString("SIPTrunk", szSubKey, g_sip4Call[i].szRemoteAddr, path);

			wsprintf(szSubKey, "Port%d", count);
			wsprintf(szCount, "%d", g_sip4Call[i].nRemotePort);
			WritePrivateProfileString("SIPTrunk", szSubKey, szCount, path);

			wsprintf(szSubKey, "IP2PSTNTalking%d", count);
			wsprintf(szCount, "%d", g_ChStateCount_siptrunk[i].nIP2PSTNTalkingCh);
			WritePrivateProfileString("SIPTrunk", szSubKey, szCount, path);

			wsprintf(szSubKey, "PSTN2IPTalking%d", count);
			wsprintf(szCount, "%d", g_ChStateCount_siptrunk[i].nPSTN2IPTalkingCh);
			WritePrivateProfileString("SIPTrunk", szSubKey, szCount, path);

			wsprintf(szSubKey, "MaxInResource%d", count);
			wsprintf(szCount, "%d", g_sip4Call[i].nMaxInResource);
			WritePrivateProfileString("SIPTrunk", szSubKey, szCount, path);

			wsprintf(szSubKey, "MaxOutResource%d", count);
			wsprintf(szCount, "%d", g_sip4Call[i].nMaxResource);
			WritePrivateProfileString("SIPTrunk", szSubKey, szCount, path);

			if (g_sip4Call[i].bRegister)
			{
				if (g_sip4Call[i].nRegStatus > 0)
					wsprintf(szCount, "%d", 1);//注册成功
				else if (g_sip4Call[i].nRegStatus == 0)
					wsprintf(szCount, "%d", 3);//正在注册
				else
					wsprintf(szCount, "%d", 2);//注册失败
			}
			else
			{//未注册
				wsprintf(szCount, "%d", 4);
			}
			wsprintf(szSubKey, "Regstatus%d", count);
			WritePrivateProfileString("SIPTrunk", szSubKey, szCount, path);

			if (++count >= g_nMaxCallOut)
				break;
		}
	}
	wsprintf(szCount, "%d", g_nMaxCallOut);
	WritePrivateProfileString("SIPTrunk", "Number", szCount, path);
}
//+++ end+++ added by ym for 集中管理 2015/11/11

void UpdateSdhStatus()
{
	char sztemp[128];
	char szKey[128];
	char szWarning[256];
	WORD cmdBuffer[128];
	cmdBuffer[0] = 11;
	CtiDeviceIOCmd2(0,cmdBuffer);
	//line status
	sprintf(sztemp,"%x",cmdBuffer[1]);
	WritePrivateProfileString("SdhStatus","LineStatus",sztemp,SMG_INFO_FILE);
	if(!g_bFirstTime)
	{
		if(g_wLine != cmdBuffer[1])
		{
			sprintf(szWarning,"line state change: 0x%x=>0x%x",g_wLine,cmdBuffer[1]);
			WriteRunInfo("warning.log",szWarning,1);
		}
	}
	g_wLine = cmdBuffer[1];
	//high-order alarms
	for(int i=0; i<1; i++)
	{
		sprintf(szKey,"HighOrderStatus%d",i);
		sprintf(sztemp,"%x",cmdBuffer[i+2]);
		WritePrivateProfileString("SdhStatus",szKey,sztemp,SMG_INFO_FILE);
		if(!g_bFirstTime)
		{
			if(g_wHighOrder != cmdBuffer[i+2])
			{
				sprintf(szWarning,"high order state change: 0x%x=>0x%x",g_wHighOrder,cmdBuffer[i+2]);
				WriteRunInfo("warning.log",szWarning,1);
	}
		}
		g_wHighOrder = cmdBuffer[i+2];
	}
	//Low-Order alarms
	for(int i=0; i<63; i++)
	{
		sprintf(szKey,"LowOrderStatus%d",i);
		sprintf(sztemp,"%x",cmdBuffer[i+5]);
		WritePrivateProfileString("SdhStatus",szKey,sztemp,SMG_INFO_FILE);
		if(!g_bFirstTime)
		{
			if(g_wLowOrder[i] != cmdBuffer[i+5])
			{
				sprintf(szWarning,"low order %d state change: 0x%x=>0x%x",i,g_wLowOrder[i],cmdBuffer[i+5]);
				WriteRunInfo("warning.log",szWarning,1);
	}
}
		g_wLowOrder[i] = cmdBuffer[i+5];
	}
	g_bFirstTime = FALSE;
}
/******************************************************************************
 *	IDSUpdate
 * ----------------------------------------------------------------------------
 *	General: IDSUpdate更新函数。
 *
 *	dwTickCount: 从程序启动，到现在经过的时间，单位ms
 *
 *	return:	 无
 *****************************************************************************/
void IDSUpdate(DWORD dwTickCount)
{
	char szWarning[512] = "";
	char szCmd[512] = "";
	struct in_addr inaddr;
	struct timeval  timeids;
	unsigned long  	nTLSAuthFailureNow = 0; //TLS认证失败
	unsigned long 	nMalformedSipNow = 0;   //sip畸形包
	unsigned long	nAuthFailureNow = 0;    //sip注册失败
	unsigned long 	nDialogFailueNow = 0;   //呼叫失败
	unsigned long   nAbnormalflowNow = 0;   //异常流
    	
	if (g_globalids.nEnableIDS == 0)
	{
		//关闭IDS时 清除之前加入黑名单的ip
		if (g_globalids.nDoIDSClean == 1)
		{
			for (int pos = 0; pos < MAX_SIP_REMOTE_SIZE; pos++)
			{		
				if (g_globalids.nValidperiodType == 0 && g_IntrusionDetect[pos].bInblack == TRUE && g_IntrusionDetect[pos].ul_addr != 0)
				{
					inaddr.s_addr = g_IntrusionDetect[pos].ul_addr;
					sprintf(szCmd, "iptables -D INPUT -s %s -j DROP -w", inet_ntoa(inaddr));
					system(szCmd);
					g_IntrusionDetect[pos].bInblack = FALSE;
					WriteRunInfo("idswarning.log",szCmd,1);
				}
			}

			//更新清除标记
			g_globalids.nDoIDSClean = 0;
		}

		return;
	}
	
	my_gettimeofday(&timeids, NULL);
	if (timeids.tv_sec - g_timeids.tv_sec < 10) //10s
	{
		return;
	}
	else
	{	
		my_gettimeofday(&g_timeids, NULL);
	}

	//更新侵入检测信息
	SipIDSInfo *pSipIDSInfo = NULL;
	pSipIDSInfo = (SipIDSInfo *)CtiGetSipStackIDSInfo();
	for (int pos = 0; (pSipIDSInfo != NULL)&&(pos < MAX_SIP_REMOTE_SIZE); pos++, pSipIDSInfo++)
	{
		if (pSipIDSInfo->ul_addr == 0)
		{
			continue;
		}
		if (g_globalids.nTLSAuthFailure && pSipIDSInfo->ulTLSAuthFailure>0)
			UpdateIntrusionDetectInfo(pSipIDSInfo->ul_addr, TLS_AUTH_FAILURE, pSipIDSInfo->ulTLSAuthFailure, 0);
		if (g_globalids.nMalformedSip && pSipIDSInfo->ulMalformedPkts>0)
			UpdateIntrusionDetectInfo(pSipIDSInfo->ul_addr, SIP_MALFORMED, pSipIDSInfo->ulMalformedPkts, 0);
		if (g_globalids.nAuthFailure && pSipIDSInfo->ulSIPAuthFailure>0)
			UpdateIntrusionDetectInfo(pSipIDSInfo->ul_addr, SIP_AUTH_FAILURE, pSipIDSInfo->ulSIPAuthFailure, 0);
		if (g_globalids.nAbnormalflow && pSipIDSInfo->ulSIPAbnormalFlow)
			UpdateIntrusionDetectInfo(pSipIDSInfo->ul_addr, SIP_ABNORMAL_FLOW, pSipIDSInfo->ulSIPAbnormalFlow, 0);
	}

	for (int pos = 0; pos < MAX_SIP_REMOTE_SIZE; pos++)
	{
		if (g_IntrusionDetect[pos].ul_addr == 0)
		{
			continue;
		}

		inaddr.s_addr = g_IntrusionDetect[pos].ul_addr;

		//TLS 失败
		if (g_globalids.nTLSAuthFailure)
		{
			nTLSAuthFailureNow = g_IntrusionDetect[pos].nTLSAuthFailure - g_IntrusionDetectOld[pos].nTLSAuthFailure;
			
			if (nTLSAuthFailureNow >= g_globalids.nTLSAuthFailure1)//告警
			{
				sprintf(szWarning,"ERROR:TLS Connect Failure, IP(%s)!", inet_ntoa(inaddr));
				WriteRunInfo("idswarning.log",szWarning,1);
			}
		}
		
		//畸形包
		if (g_globalids.nMalformedSip)
		{
			nMalformedSipNow = g_IntrusionDetect[pos].nMalformedSip - g_IntrusionDetectOld[pos].nMalformedSip;
			if (nMalformedSipNow >= g_globalids.nMalformedSip1)//告警
			{
				sprintf(szWarning,"ERROR:Sip Malformed, IP(%s)!", inet_ntoa(inaddr));
				WriteRunInfo("idswarning.log",szWarning,1);
			}
		}

		//注册失败
		if (g_globalids.nAuthFailure)
		{
			nAuthFailureNow = g_IntrusionDetect[pos].nAuthFailure - g_IntrusionDetectOld[pos].nAuthFailure;
			if (nAuthFailureNow >= g_globalids.nAuthFailure1)//告警
			{
				sprintf(szWarning,"ERROR:Sip Register Failure, IP(%s)!", inet_ntoa(inaddr));
				WriteRunInfo("idswarning.log",szWarning,1);
			}
		}
		
		//Sip会话失败
		if (g_globalids.nDialogFailue)
		{
			nDialogFailueNow = g_IntrusionDetect[pos].nDialogFailue - g_IntrusionDetectOld[pos].nDialogFailue;
			if (nDialogFailueNow >= g_globalids.nDialogFailue1)//告警
			{
				sprintf(szWarning,"ERROR:Sip Dialog Failure, IP(%s)!", inet_ntoa(inaddr));
				WriteRunInfo("idswarning.log",szWarning,1);
			}
		}
		
		//Sip异常流
		if (g_globalids.nAbnormalflow)
		{
			nAbnormalflowNow =	g_IntrusionDetect[pos].nAbnormalflow - g_IntrusionDetectOld[pos].nAbnormalflow;
			if (nAbnormalflowNow >= g_globalids.nAbnormalflow1)//告警
			{
				sprintf(szWarning,"ERROR:Sip Abnormal Flow, IP(%s)!", inet_ntoa(inaddr));
				WriteRunInfo("idswarning.log",szWarning,1);
			}
		}

		if (nTLSAuthFailureNow != 0 || nMalformedSipNow != 0 || nAuthFailureNow != 0 || nDialogFailueNow != 0 || nAbnormalflowNow != 0)
		{
 			sprintf(szWarning, "IDS: pos %d ip %s    %d-%d  %d-%d  %d-%d  %d-%d  %d-%d  %d",
 					pos, inet_ntoa(inaddr), nTLSAuthFailureNow, g_globalids.nTLSAuthFailure2, nMalformedSipNow, g_globalids.nMalformedSip2, 
 		    		nAuthFailureNow, g_globalids.nAuthFailure2, nDialogFailueNow, g_globalids.nDialogFailue2, nAbnormalflowNow, g_globalids.nAbnormalflow2, 
					g_IntrusionDetect[pos].bInblack);
			WriteRunInfo("idswarning.log",szWarning,1);
		}
		
		//黑名单
		if ( (g_globalids.nTLSAuthFailure && (nTLSAuthFailureNow >= g_globalids.nTLSAuthFailure2))
			|| (g_globalids.nMalformedSip && (nMalformedSipNow >= g_globalids.nMalformedSip2)) 
			|| (g_globalids.nAuthFailure && (nAuthFailureNow >= g_globalids.nAuthFailure2))
			|| (g_globalids.nDialogFailue && (nDialogFailueNow >= g_globalids.nDialogFailue2))
			|| (g_globalids.nAbnormalflow && (nAbnormalflowNow >= g_globalids.nAbnormalflow2)))//有一个满足 加入黑名单
		{
			if (g_IntrusionDetect[pos].bInblack != TRUE)
			{
				sprintf(szCmd, "iptables -I INPUT -s %s -j DROP -w", inet_ntoa(inaddr));
				system(szCmd);
				g_IntrusionDetect[pos].bInblack = TRUE;
				g_IntrusionDetect[pos].nTimeCount = 0;
				//printf("%s\n", szCmd);
				WriteRunInfo("idswarning.log",szCmd,1);
			}
		}
		else
		{
			if (g_globalids.nValidperiodType == 0 && g_IntrusionDetect[pos].bInblack == TRUE)
			{
				g_IntrusionDetect[pos].nTimeCount++;
				if (g_IntrusionDetect[pos].nTimeCount >= g_globalids.nValidperiod/10) // g_globalids.nValidperiod 秒左右
				{
					sprintf(szCmd, "iptables -D INPUT -s %s -j DROP -w", inet_ntoa(inaddr));
					system(szCmd);
					g_IntrusionDetect[pos].bInblack = FALSE;
					WriteRunInfo("idswarning.log",szCmd,1);
				}
			}
		}
	}

	memcpy(g_IntrusionDetectOld, g_IntrusionDetect, sizeof(IntrusionDetect)*MAX_SIP_REMOTE_SIZE);

	return;
}
/******************************************************************************
 *	ChInfoUpdate
 * ----------------------------------------------------------------------------
 *	General: 通道信息更新函数。
 *
 *	dwTickCount: 从程序启动，到现在经过的时间，单位ms
 *
 *	return:	 无
 *****************************************************************************/
void ChInfoUpdate(DWORD dwTickCount)
{
	int i;
	BOOL bAlarm = FALSE;
	BOOL bHasBadCh = FALSE;
	BOOL bNeedAlarm;
	char szBadCh[1024]="Abnormally working channels:";
	map<string,DWORD>::iterator iter;
	DWORD t1,t2,t3,t4;
	//每2分钟告警一次
	bNeedAlarm = FALSE;
	bAlarm = (dwTickCount % 120000 == 0) ? TRUE : FALSE;
	//+++ start+++ added by ym for 集中管理 2015/11/11
	char szPath[MAX_PATH] = "/usr/local/apache/htdocs/Config/snmpinfo";
	//+++ end+++ added by ym for 集中管理 2015/11/11

	//每1秒更新一次
	//这里dwTickCount*200会导致DWORD溢出，修改为只传递dwTickCount进去，所以这里也需要修改
	t1 = GetTickCount();
	if(g_bResetPcmLinkStatus)
	{
		ResetPcmLinkStatus();
		g_bResetPcmLinkStatus = FALSE;
	}

	if(dwTickCount % 4 == 0)//if(dwTickCount % 1000 == 0)
	{
		if(g_nClearCallcount)
		{
			memset(&g_glbcallcnt.ip2tel_cnt,0,sizeof(g_glbcallcnt.ip2tel_cnt));
			memset(&g_glbcallcnt.tel2ip_cnt,0,sizeof(g_glbcallcnt.tel2ip_cnt));
			memset(&g_glbcallcnt.ip2ip_cnt,0,sizeof(g_glbcallcnt.ip2ip_cnt));
#if !defined(SMG3064_FR) 
			CtiSipStackCleanErrCount(503);//清除sip协议栈里的统计
#endif
			g_dwCpsTime = GetTickCount();
		
			char szTempBuf[MAX_REMOTE_ADDRESS_LENGTH];
			
#if defined(SMG3064_FR) || defined(SBO2000_FR)
			for(int i=0;i<g_nSipCallCntNum; i++)
			{  
				memset(szTempBuf,0,sizeof(szTempBuf));
				strcpy(szTempBuf,g_sipCallCnt3064[i].szRemoteAddr);
				memset(&g_sipCallCnt3064[i],0,sizeof(g_sipCallCnt3064[i]));
				strcpy(g_sipCallCnt3064[i].szRemoteAddr,szTempBuf);
			}
#else
			memset(&g_pcmCallCnt,0,sizeof(g_pcmCallCnt));
			for(int i=0;i<g_nSipCallCntNum; i++)
			{  
				memset(szTempBuf,0,sizeof(szTempBuf));
				strcpy(szTempBuf,g_sipCallCnt[i].szRemoteAddr);
				memset(&g_sipCallCnt[i],0,sizeof(g_sipCallCnt[i]));
				strcpy(g_sipCallCnt[i].szRemoteAddr,szTempBuf);
			}
#if defined(SBC200) ||defined(SBC60)
				if (g_globalrule.nSipWorkMode == 1)
				{
					for(int i=0;i<g_nSipCallCntNum; i++)
					{  
						memset(szTempBuf,0,sizeof(szTempBuf));
						strcpy(szTempBuf,g_sipCallCnt3064[i].szRemoteAddr);
						memset(&g_sipCallCnt3064[i],0,sizeof(g_sipCallCnt3064[i]));
						strcpy(g_sipCallCnt3064[i].szRemoteAddr,szTempBuf);
					}
				}
#endif
#endif

			g_nClearCallcount = 0;
		}
		if (g_nClearShCallCount)
		{
			memset(&g_glbcallcnt.shInfo_cnt,0,sizeof(g_glbcallcnt.shInfo_cnt));
			g_nClearShCallCount = 0;
		}
		
		if (1 == g_nClearSipRegist)
		{
			for (int i=0; i<MAX_SIP_TRUNKS; i++)
			{
				if (g_sip4Call[i].bRegister)
				{
					g_sip4Call[i].unSipRegistTotalCallOut = 0;
					g_sip4Call[i].unSipRegistSuccessCallOut = 0;
					g_sip4Call[i].unSipRegistSuccessCallOut2 = 0;
				}
			}
			SmartLock smtLock(&g_csConfigLock);
			smtLock.SLock();
			for (vector<SIPACCOUNT>::iterator iterAcc = g_vSipAccount.begin();iterAcc != g_vSipAccount.end();++iterAcc)
			{
				iterAcc->unSipRegistTotalCallOut = 0;
				iterAcc->unSipRegistSuccessCallOut = 0;
				iterAcc->unSipRegistSuccessCallOut2 = 0;
			}
			smtLock.SUnLock();
			g_nClearSipRegist = 0;
		}

		UpdateCallInfo();
		//UpdateSipTrunkRegStatus();
		UpdateSipAccountRegStatus();

#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
		if(g_globalrule.nSipWorkMode == 0)
		{
			UpdateIPChStatus();
		}
		else    //呼叫状态代理模式    通道都记0   add by fangbo for DS-58264, 2017-12-13
		{
			g_ChStateCount_total.nTalkingCh = 0;
			g_ChStateCount_total.nIdleCh = 0;
			g_ChStateCount_total.nUsedCh = 0;
		}
#else
		UpdatePcmLinkStatus();
		UpdateIPChStatus();
#endif	
		//UpdateNetInfo();

#if defined(P1010) || defined(UNIWAY_MO) || defined(UMG4EM)
		int soltNum = CtiGetSlotNum();
		if (g_bUpdateModuleType && (soltNum >= 0 && soltNum < 8))
		{
			UpdateModuleType();
			g_bUpdateModuleType = FALSE;
		}
#endif

		EthLinkDetect(szPath,0);
		EthLinkDetect(szPath,1);
#ifdef SMG3064_FR
		//get sdh status
#ifndef UNIWAY_FR
		UpdateSdhStatus();
#else
		UpdateModuleTypeAuto();
#endif
#endif
		fWriteCfgA(SMG_INFO_FILE);
	}
	//+++ start+++ added by ym for 集中管理 2015/11/11
	if (dwTickCount % 50 == 0 && g_SNMPInfo.nEnable == SNMP_FOR_DCMS)
	{
		GetMemoryInfo(szPath);
		GetFlashInfo(szPath);
		GetEthInfo(szPath, 0);
		GetEthInfo(szPath, 1);
		GetChStateCount(szPath);
		fWriteCfgA(szPath);
	}
	//+++ end+++ added by ym for 集中管理 2015/11/11
#ifdef SH_SUPPORT
	if (dwTickCount % 10 == 0 && g_ShaihaoConfig.nEnable)
	{
		UpdateSR500MacAddr();
	}
#endif

	//这里dwTickCount*200会导致DWORD溢出，修改为只传递dwTickCount进去，所以这里也需要修改
	if(dwTickCount % 10 == 0)//if(dwTickCount % 5000 == 0)
	{
		UpdateSIPChStatus();
	}

#if 1//defined(SBC_500) ||defined(SBC60)
	if(dwTickCount % 5 == 0)
	{
		if (g_globalrule.nEnablePolicy == 0)
		{
			update_sip_register_time();
		}
		else
		{
			update_sip_register_status();
		}
	}
#endif


#if !defined(SMG3064_MO) && !defined(SMG3064_SH) && !defined(SBO2000_MO) && !defined(UNIWAY_FR)			 
	if(dwTickCount % 10 == 0)
	{
#if !defined(B60L)
		CheckAlarmCpuTemperature();// TRAP CPU TEMPRATURE
#endif
		CheckAlarmMemUsage();// TRAP MEM USED PERCENT
		CheckAlarmCpuUsage();
		
		CheckAlarmLowConnectionUsage();  //接通率
#if defined(SBC200)	|| defined(SBC60)
		if (g_globalrule.nSipWorkMode == 0)
#endif
		{//SBC 呼叫状态代理模式下不支持 并发率  Because:没有基础通道的概念
			CheckAlarmCallRate();  //并发率
		}
	}
#endif

#ifdef PPC_LINUX
	if(bNeedAlarm){
		LogAlarm(0,100,1,NULL);
	}
#endif

	if(bHasBadCh)
	{
		LogAlarm(1,0,0,szBadCh);
		LogAlarm(2,0,0,szBadCh);
	}
}

void SwitchRegisterServer()
{
	SmartLock smtLock(&g_csConfigLock);
	smtLock.SLock();
	g_vSipRegOperate.clear();
	for (vector<SIPACCOUNT>::iterator iter = g_vSipAccount.begin();iter != g_vSipAccount.end();iter++)
	{
		iter->nSipTrunkIndex = g_globalrule.nCurrentServerIndex;
		g_vSipRegOperate.push_back(*iter);
	}
	smtLock.SUnLock();
}

void SipTrunkSendOrCheckOption(int mode)
{
	int i,nIPId = 0;
	static DWORD dwPreTime;
	DWORD dwTime = GetTickCount();
	char szRemoteAddr[MAX_REMOTE_ADDRESS_LENGTH] = {0};
	int nRemoteStatus = 0;
	int nAvailableServerIndex = -1;
	BOOL bNeedSwitchServer = FALSE;
	for(i = 0; i < MAX_SIP_TRUNKS; i++)
	{
		if(g_sip4Call[i].bUsed)
		{
			memset(szRemoteAddr, 0, MAX_REMOTE_ADDRESS_LENGTH);
			if (g_globalrule.bEnableTrunkHeart && 0 != g_sip4Call[i].nTrunkHeartMode)
			{//如果开启了中继心跳，则需不停的检查中继状态
				char szSubKey[16];
				if (1 == g_sip4Call[i].nTrunkHeartMode)
				{
					if (IsIpv6(g_sip4Call[i].szHeartAddr))
					{
						if(g_sip4Call[i].nHeartPort != 5060)
							sprintf(szRemoteAddr,"[%s]:%d",g_sip4Call[i].szHeartAddr,g_sip4Call[i].nHeartPort);
						else
							sprintf(szRemoteAddr,"[%s]",g_sip4Call[i].szHeartAddr);
					}
					else
					{
						if(g_sip4Call[i].nHeartPort != 5060)
							sprintf(szRemoteAddr,"%s:%d",g_sip4Call[i].szHeartAddr,g_sip4Call[i].nHeartPort);
						else
							sprintf(szRemoteAddr,"%s",g_sip4Call[i].szHeartAddr);
					}
				} 
				else
				{
					if (g_sip4Call[i].szOutBoundAddr[0] != '\0')
					{
						if (IsIpv6(g_sip4Call[i].szOutBoundAddr))
						{
							if(g_sip4Call[i].nOutBoundPort != 5060)
								sprintf(szRemoteAddr,"[%s]:%d",g_sip4Call[i].szOutBoundAddr,g_sip4Call[i].nOutBoundPort);
							else
								sprintf(szRemoteAddr,"[%s]",g_sip4Call[i].szOutBoundAddr);
						}
						else
						{
							if(g_sip4Call[i].nOutBoundPort != 5060)
								sprintf(szRemoteAddr,"%s:%d",g_sip4Call[i].szOutBoundAddr,g_sip4Call[i].nOutBoundPort);
							else
								sprintf(szRemoteAddr,"%s",g_sip4Call[i].szOutBoundAddr);
						}
					}
					else
					{
						if (IsIpv6(g_sip4Call[i].szRemoteAddr))
						{
							if(g_sip4Call[i].nRemotePort != 5060)
								sprintf(szRemoteAddr,"[%s]:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
							else
								sprintf(szRemoteAddr,"[%s]",g_sip4Call[i].szRemoteAddr);
						}
						else
						{
							if(g_sip4Call[i].nRemotePort != 5060)
								sprintf(szRemoteAddr,"%s:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
							else
								sprintf(szRemoteAddr,"%s",g_sip4Call[i].szRemoteAddr);
						}
					}
				}
				
				if (1==mode && g_sip4Call[i].bCheak)
				{//需要检查中继心跳的回复值
					nRemoteStatus = CtiSipGetRemoteStatusByOptions(szRemoteAddr);
					if (nRemoteStatus == 1)
					{
						wsprintf(szSubKey, "WorkStatus%d", i);
						WritePrivateProfileString("SIPTrunk", szSubKey, "1", SMG_SNMPINFO_FILE); 	
						LogWrite(LOG_INFO, "SipTrunkEnable, trunk sip(%d) WorkStatus 1 at line %d\n", i, __LINE__);
						g_sip4Call[i].bAvailable = TRUE;
						if (!g_sip4Call[i].bEnable)
						{
							SetSIPTrunkEnable(g_sip4Call[i].nGroupIndex, i, TRUE);
							LogWrite(LOG_INFO, "SipTrunkEnable, trunk sip(%d) Enable at line %d\n", i, __LINE__);							
						}
						g_sip4Call[i].bCheak = false;
						g_sip4Call[i].nLostCount = 0;
					}
					else
					{
						if (g_sip4Call[i].nLostCount>=g_globalrule.nHeartNoRespondNum && 0!=g_globalrule.nHeartNoRespondNum)
						{
							wsprintf(szSubKey, "WorkStatus%d", i);
							WritePrivateProfileString("SIPTrunk", szSubKey, "2", SMG_SNMPINFO_FILE);
							LogWrite(LOG_INFO, "SipTrunkEnable, trunk sip(%d) WorkStatus 2 at line %d\n", i, __LINE__);
							g_sip4Call[i].bAvailable = FALSE;
							if (g_sip4Call[i].bEnable)
							{
								SetSIPTrunkEnable(g_sip4Call[i].nGroupIndex, i, FALSE);
								LogWrite(LOG_INFO, "SipTrunkEnable, trunk sip(%d) disable at line %d,current server(%d)\n",
									i, __LINE__, g_globalrule.nCurrentServerIndex);
								if(i == g_globalrule.nCurrentServerIndex)
									bNeedSwitchServer = TRUE;
							}
						}
					}
				}
				if (0 == mode)
				{
					nIPId = g_sip4Call[i].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[i].nIPId;
					CtiSipSendOptions(szRemoteAddr, nIPId, g_sip4Call[i].nPortId, NULL, NULL, g_sip4Call[i].nSipTransportProtocol);
					if (g_sip4Call[i].bCheak && 0!=g_sip4Call[i].nTrunkHeartMode)
					{//如果一个周期内还未回复 200OK，则认为对端未响应
						g_sip4Call[i].nLostCount++;
					}
					g_sip4Call[i].bCheak = true;
				}
				//记录可用的中继索引
				//printf("i=%d,available=%d\n",i,g_sip4Call[i].bAvailable);
				if(g_sip4Call[i].bAvailable == TRUE && nAvailableServerIndex == -1)
					nAvailableServerIndex = i;
			}
		}
	}
	if((bNeedSwitchServer || g_globalrule.nCurrentServerIndex == -1) 
		&& nAvailableServerIndex >= 0)
	{
		g_globalrule.nCurrentServerIndex = nAvailableServerIndex;
		LogWrite(LOG_INFO, "switch to register server %s", g_sip4Call[nAvailableServerIndex].szRegisterAddr);
		SwitchRegisterServer();
	}
}

void UpdateSipTrunkEnableStatus()
{
	int i,nIPId = 0;
	static DWORD dwPreTime;
	DWORD dwTime = GetTickCount();
	for(i = 0; i < MAX_SIP_TRUNKS; i++)
	{
		if(g_sip4Call[i].bUsed)
		{
			if (g_sip4Call[i].bEnable == FALSE || g_sip4Call[i].nIPId == 20)
			{//如果多次未响应Option消息则转换网口进行呼叫(ETH0 -- ETH1)
				char szRemoteAddr[MAX_REMOTE_ADDRESS_LENGTH] = {0};
				if (g_sip4Call[i].szOutBoundAddr[0] != '\0')
				{
					if (IsIpv6(g_sip4Call[i].szOutBoundAddr))
					{
						if(g_sip4Call[i].nOutBoundPort != 5060)
							sprintf(szRemoteAddr,"[%s]:%d",g_sip4Call[i].szOutBoundAddr,g_sip4Call[i].nOutBoundPort);
						else
							sprintf(szRemoteAddr,"[%s]",g_sip4Call[i].szOutBoundAddr);
					}
					else
					{
						if(g_sip4Call[i].nOutBoundPort != 5060)
							sprintf(szRemoteAddr,"%s:%d",g_sip4Call[i].szOutBoundAddr,g_sip4Call[i].nOutBoundPort);
						else
							sprintf(szRemoteAddr,"%s",g_sip4Call[i].szOutBoundAddr);
					}
				}
				else
				{
					if (IsIpv6(g_sip4Call[i].szRemoteAddr))
					{
						if(g_sip4Call[i].nRemotePort != 5060)
							sprintf(szRemoteAddr,"[%s]:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
						else
							sprintf(szRemoteAddr,"[%s]",g_sip4Call[i].szRemoteAddr);
					}
					else
					{
						if(g_sip4Call[i].nRemotePort != 5060)
							sprintf(szRemoteAddr,"%s:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
						else
							sprintf(szRemoteAddr,"%s",g_sip4Call[i].szRemoteAddr);
					}
				}
				int nRemoteStatus = CtiSipGetRemoteStatusByOptions(szRemoteAddr);
				if(nRemoteStatus == 1)
				{
					g_sip4Call[i].bEnable = TRUE;
					g_sip4Call[i].nLostCount = 0;
				}
				else
				{
					if(nRemoteStatus == 0)
						g_sip4Call[i].nLostCount ++;
					if(g_sip4Call[i].nIPId == 20 && g_sip4Call[i].nLostCount > 5)
					{
						if(g_globalrule.nDefaultGwNum == 0)
						{
							g_globalrule.nDefaultGwNum = 1;
						}
						else
						{
							g_globalrule.nDefaultGwNum = 0;
						}

						g_sip4Call[i].nLostCount = 0;
					}
					nIPId = g_sip4Call[i].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[i].nIPId;

					CtiSipSendOptions(szRemoteAddr, nIPId, g_sip4Call[i].nPortId, NULL, NULL,g_sip4Call[i].nSipTransportProtocol);
				}
			}
			
			//+++start+++ add by fangbo for DS-44505, 2016-06-01 需求2
			int RtpAverageFractionLost = GetPrivateProfileInt("GLOBALCALLCOUNT", "RtpAverageFractionLost", 0, SMG_INFO_FILE);
			int SipChangeGWEnable = GetPrivateProfileInt("SIP", "SipChangeGWEnable", 0, SMG_BOARD_CONFIG_FILE);
			int SipChangeGWValue = GetPrivateProfileInt("SIP", "SipChangeGWValue", 0, SMG_BOARD_CONFIG_FILE);

			if (SipChangeGWValue <= RtpAverageFractionLost)  //按RTP丢包率来算
				g_sip4Call[i].pkLostCount++;
			else
				g_sip4Call[i].pkLostCount = 0;

			if (SipChangeGWEnable && g_sip4Call[i].pkLostCount > 5)
			{
				printf("PK Lost: default gw %d,lost %d\n", g_globalrule.nDefaultGwNum,g_sip4Call[i].nLostCount);
				char szBuf[128] = {0};
				if (g_BoardID == 0xff41 || g_globalrule.nEnableVlanEth1 == 1)
				{
					if(g_globalrule.nDefaultGwNum == 0)
					{
						g_globalrule.nDefaultGwNum = 3;
					}
					else if(g_globalrule.nDefaultGwNum == 3)
					{	
						g_globalrule.nDefaultGwNum = 4;
					}
					else if(g_globalrule.nDefaultGwNum == 4)
					{
						g_globalrule.nDefaultGwNum = 5;
					}
					else if(g_globalrule.nDefaultGwNum == 5)
					{
						g_globalrule.nDefaultGwNum = 0;
					}
				}
				else
				{
					if(g_globalrule.nDefaultGwNum == 0)
					{
						g_globalrule.nDefaultGwNum = 1;
					}
					else
					{
						g_globalrule.nDefaultGwNum = 0;
					}
				}
				g_sip4Call[i].pkLostCount = 0;
			}
			//+++end+++ add by fangbo for DS-44505, 2016-06-01 需求2
		}
	}
}

/*************************************************************
 * GetCpgReason
 *------------------------------------------------------------
 * 输入:
 * pszContent:     CPG消息完成数值
 * nCpgLen:        CPG消息完成数值的长度
 * szContentLen:   pszContent数组的长度
 *------------------------
 * 输出:
 * nReasonLen:     原因指示码的字节长度
 * pszRea:         原因指示码
 *
 **************************************************************/
int GetCpgReason(char *pszContent, int nCpgLen, int szContentLen, int *nReasonLen, char *pszRea)
{
	char *pU = NULL, uOptionalPara; 

	pU = pszContent;
	pU += 12;

	if (*pU == 0)
	{
		return -1;
	}

	pU += *pU;

	int nL = 0;
	while (*pU && pU < pszContent + nCpgLen)
    {
        uOptionalPara = *pU++;
        nL = *pU++;

        if (uOptionalPara == 0x12 && nL <= szContentLen)
        {
            memcpy(pszRea, pU, nL);
            *nReasonLen = nL;
            return 0;
        }

        pU += nL;
	}

	return 0;
}

//++start++ add by fangbo for DS-57930, 2017-11-17 发送心跳包给远端的IP测
void UpdateSipRemoteStatus()
{
	int i;
	char szRemoteAddr[MAX_REMOTE_ADDRESS_LENGTH] = {0};
	static int cnt = 0;
	char szSipIP[256]= {0};

	GetPrivateProfileString("SIP","LocalSipIp","0.0.0.0",szSipIP,sizeof(szSipIP),SMG_BOARD_CONFIG_FILE);
	
	for(i = 0; i < MAX_SIP_TRUNKS; i++)
	{
		if(g_sip4Call[i].bUsed && (0 != strcmp(g_sip4Call[i].szRemoteAddr, szSipIP)))
		{

			if(g_sip4Call[i].nRemotePort != 5060)
				sprintf(szRemoteAddr,"%s:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
			else
				sprintf(szRemoteAddr,"%s",g_sip4Call[i].szRemoteAddr);

			int nRemoteStatus = CtiSipGetRemoteStatusByOptions(szRemoteAddr);
			if (1 == nRemoteStatus)
			{
				cnt = 0;
				g_sip4Call[i].bRemoteSipEnable = TRUE;
			}
			else
			{
				int nIPId = g_sip4Call[i].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[i].nIPId;
				CtiSipSendOptions(szRemoteAddr, nIPId, g_sip4Call[i].nPortId, NULL, NULL, g_sip4Call[i].nSipTransportProtocol);
				cnt += 1;
				if (cnt > 2)
				{
					g_sip4Call[i].bRemoteSipEnable = FALSE;
					if (cnt == 255)
						cnt = 0;
				}
			}
		}
	}
}
//++end++ add by fangbo for DS-57930, 2017-11-17 

inline void NextStat(int nLine,PGWCH pgwCh,int nNextStat)
{
	char szInfo[256] = {0};
	if(GWS_IDLE == nNextStat)
	{
		pgwCh->nCallinHold = 0;
	}
	if(nNextStat != GWS_CALL_FINISHED)
	{
		LogWrite(LOG_INFO,"ch(chid=%04d,chid=%04d,%s->%s CALL_ID=%s) %s->%s at line %d",
			pgwCh->nCh,
			pgwCh->nBindCh,
			pgwCh->szCallerId,
			pgwCh->szCalledId,
			pgwCh->szCall_ID,
			g_szEnumState[pgwCh->nState],
			g_szEnumState[nNextStat],
			nLine
			);
	}
	else
	{
		LogWrite(LOG_INFO,"ch(chid=%04d,chid=%04d,%s->%s CALL_ID=%s) %s->%s reason(%s) at line %d",
			pgwCh->nCh,
			pgwCh->nBindCh,
			pgwCh->szCallerId,
			pgwCh->szCalledId,
			pgwCh->szCall_ID,
			g_szEnumState[pgwCh->nState],
			g_szEnumState[nNextStat],
			g_szEnumFinRsn[pgwCh->nFinRsn],
			nLine
			);
		pgwCh->nFinRsnCnt[pgwCh->nFinRsn]++;
	}
	if (pgwCh->bCallTest)
	{
		if (nNextStat == GWS_IDLE)
		{
			pgwCh->bCallTest = FALSE;
		}
		sprintf(szInfo,"chid=%04d,chid=%04d,%s->%s CALL_ID=%s stat change: %s-->%s",
				pgwCh->nCh,
				pgwCh->nBindCh,
				pgwCh->szCallerId,
				pgwCh->szCalledId,
				pgwCh->szCall_ID,
				g_szEnumState[pgwCh->nState],
				g_szEnumState[nNextStat]
				);
		WriteCallTestInfo(szInfo);
	}
	ClearMatchStat(pgwCh->nCh);
	pgwCh->dwStateLastTime = 0;
	pgwCh->nPreState = pgwCh->nState;
	pgwCh->nState = nNextStat;
	pgwCh->nLine = nLine;
}

inline void NextCallDir(int nLine,PGWCH pgwCh,int nCallDir)
{
	LogWrite(LOG_INFO,"ch %d, current calldir %d,next calldir %d at line %d",
		pgwCh->nCh,pgwCh->nCallDir,nCallDir,nLine);
	pgwCh->nCallDir = nCallDir;
}

void SetPttByDTMF(PGWCH pgwCh, char DTMF)
{
	int nEmCh = pgwCh->nCh-MAX_IP_CH;
	if(g_emParam.nType[nEmCh] == 2)
	{
		if(g_emParam.szCorDTMFOn[nEmCh][0] == g_emParam.szCorDTMFOff[nEmCh][0]
			&& g_emParam.szCorDTMFOn[nEmCh][0] == DTMF)
		{
			//按下和释放PTT的DT相同
			if(pgwCh->bSetPTT == FALSE)
			{
				CtiSetPTT(pgwCh->nCh, 1);
				pgwCh->dwSetPttTime = pgwCh->dwStateLastTime;
				pgwCh->bSetPTT = TRUE;
			}
			else
			{
				CtiSetPTT(pgwCh->nCh, 0);
				pgwCh->bSetPTT = FALSE;
			}
		}
		else
		{
			//按下和释放PTT的DT不同
			if(g_emParam.szCorDTMFOn[nEmCh][0] == DTMF)
			{
				CtiSetPTT(pgwCh->nCh, 1);
				if(pgwCh->bSetPTT == FALSE)
				{
					pgwCh->dwSetPttTime = pgwCh->dwStateLastTime;
					pgwCh->bSetPTT = TRUE;
				}
			}
			else if(g_emParam.szCorDTMFOff[nEmCh][0] == DTMF)
			{
				CtiSetPTT(pgwCh->nCh, 0);
				pgwCh->bSetPTT = FALSE;
			}
		}
	}

	return;
}

/******************************************************************************
 *	ChStateChange
 * ----------------------------------------------------------------------------
 *	General: 通道状态更改函数。
 *
 *	nCh:	通道号
 *	
 *	nState:	新状态
 *
 *	nAppend: 附加信息
 *
 *	dwParam: 附加信息2，如DTMF等
 *
 *	return:	 无
 *****************************************************************************/

int g_nCheckCount = 1;
DWORD g_dwTotalDealyInCheckTime = 0;
DWORD g_dwDelayTime = 0;
int g_nCurrentCount = 0;

void ChStateChange(int nCh,int nState,int nAppend,DWORD dwParam)
{
	PGWCH pgwCh = NULL;
	SmartLock smtLock(&g_csConfigLock);
	if(nCh >= g_nMaxCh || nCh < 0)
	{
		LogWrite(LOG_WARNING,"ChStateChange Wrong ChId(%d)",nCh);
		return ;
	}
	if(nAppend != CTI_CHG_ISUPPCMBLOCK && g_pchmng[nCh].nChType == 20)
	{//没接模块的通道，不去理它
		return ;
	}
	smtLock.SLock();
	//不是通道状态事件
	if(nState == -1)
	{
		if (nAppend == CTI_SYS_TIMEOUT)
		{
#if 0 //限速代码在短暂冲击下会出现异常！
			g_nCurrentCount++;
			g_dwTotalDealyInCheckTime += (GetTickCount() - dwParam);
			if (g_nCurrentCount >= g_nCheckCount)
			{
				g_dwDelayTime = g_dwTotalDealyInCheckTime / g_nCheckCount;
				g_nCurrentCount = 0;
				g_dwTotalDealyInCheckTime = 0;

				

				if (g_dwDelayTime > 5000)
				{
					LogWrite(LOG_ERROR, "g_dwDelayTime=%dms,tick=%x,eventtick=%x\n", g_dwDelayTime, GetTickCount(), dwParam);
					CtiSetSipPara("DISABLEINVITE");
				}
				else
				{
					CtiSetSipPara("ENABLEINVITE");
				}
			}
#endif
			
			GWOnTimer();
		}
		else if(nAppend == CTI_CHG_CIDExBuf	)
		{
			pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
			if(pgwCh != NULL && pgwCh->nChType == CTI_ANALOG_CH)	//只有FXO才需要以这种方式获取被叫号码
				strcpy(pgwCh->szCallerId,CtiGetCallerIdA(nCh));
		}
		else if(nAppend == CTI_CHG_RcvDTMF)
		{
			//NOTE:需要配置DTMF切音功能，这样方便信令、带内、RFC2833的DTMF都能以转发的形式发送
			pgwCh = GetGwCh(nCh);
			if(pgwCh == NULL) return;

			//+++START+++added by ym for DS-38636 通道空闲的时候也将数字通道收到的DT也在呼叫测试中打印出来 2015/06/24
			char szDTMF[2] = { 0 };
			szDTMF[0] = (dwParam & 0x0000FFFF);
			if (g_bIsPstnCallOutTest)
			{
				struct timeval timenow;
				char szCallTestInfo[256] = { 0 };
				int nPcm = -1;
				int nTs = -1;
				CtiChToPcmTs(pgwCh->nCh, &nPcm, &nTs);
				if (nPcm != -1 && nTs != -1)
				{
					sprintf(szCallTestInfo, "pcm %d ts %d Rcv DTMF %s", nPcm, nTs, szDTMF);
					WriteCallTestInfo(szCallTestInfo);
				}
				gettimeofday(&timenow, NULL);
				if (timenow.tv_sec - g_timePstnCallOutTest.tv_sec > 600)
				{//超过10分钟关闭呼叫测试
					system("echo '' > ../calltest.log");
					g_bIsPstnCallOutTest = FALSE;
				}
			}
			//+++END+++added by ym for DS-38636 通道空闲的时候也将数字通道收到的DT也在呼叫测试中打印出来 2015/06/24

			if( pgwCh->nChType != CTI_SIP_CH	//只有FXS才需要以这种方式获取被叫号码
				&&pgwCh->nCallDir == CALL_IN 
				&& pgwCh->nState == GWS_IN_CALL_IN
				|| pgwCh->nState == GWS_OUT_CALLFLASH
				)
			{//如果为呼入端，且还处在收号状态
				if(pgwCh->nState != GWS_OUT_CALLFLASH)
				{
					pgwCh->szCalledId[strlen(pgwCh->szCalledId)] = (dwParam & 0x0000FFFF);
				}
				else
				{
					pgwCh->szFlashId[strlen(pgwCh->szFlashId)] = (dwParam & 0x0000FFFF);
				}
			}
			else if(pgwCh->nState == GWS_OUT_CONNECTED //如果已经在通话中，则DTMF需要转发
				|| pgwCh->nState == GWS_IN_CONNECTED)
			{
				PGWCH pgwBindCh = GetGwCh(pgwCh->nBindCh);
				
				if(pgwBindCh == NULL) return;	//有这种情况？？
				if(pgwBindCh->nState == GWS_OUT_CONNECTED //需要另一端也处在通话中
					|| pgwBindCh->nState == GWS_IN_CONNECTED)
				{
					//需要上层发送dt的两种情况：
					//1.数字侧收到DT，IP侧以SIP INFO方式发送DT。
					//2.IP侧收到SIP INFO，需要数字侧以带内发送DT。
#ifdef B60L
					if (((g_nSendDtmfType == 0 || g_nSendDtmfType == 1 || g_nSendDtmfBySipinfo == 3) && pgwBindCh->nChType == CTI_SIP_CH) 
						|| (pgwCh->nChType == CTI_SIP_CH))
#else
					if (((g_nSendDtmfType == 1 || g_nSendDtmfBySipinfo == 3) && pgwBindCh->nChType == CTI_SIP_CH) || (pgwCh->nChType == CTI_SIP_CH))
#endif	
					{
						CtiTxDtmf(pgwBindCh->nCh, szDTMF, -1);
					}

					if(pgwCh->nChType == CTI_SIP_CH)
						SetPttByDTMF(pgwBindCh, szDTMF[0]);
				}
				//record function code
				pgwCh->szFunctionCode[strlen(pgwCh->szFunctionCode)] = (dwParam & 0x0000FFFF);
			}
			else if(pgwCh->nChType != CTI_SIP_CH	//EM呼入通道在等待IP通道外呼过程中可以使用功能码随时挂机
				&& pgwCh->nCallDir == CALL_IN
				&& (pgwCh->nState == GWS_IN_WAIT_OUT_CALL
				|| pgwCh->nState == GWS_IN_SEND_RING
				|| pgwCh->nState == GWS_IN_WAIT_OUT_CONNECT
				|| pgwCh->nState == GWS_IN_SEND_PICKUP))
			{
				
				pgwCh->szFunctionCode[strlen(pgwCh->szFunctionCode)] = (dwParam & 0x0000FFFF);
			}
		}
		else if (nAppend == CTI_RCV_Ss7IsupCpg)
		{
			//+++ start add by ym for DS-42648 客户想要实现收到acm 触发183 收到第一个cpg触发180 收到第二个cpg 触发183 后面的cpg 不触发消息 2015/12/07
			pgwCh = GetGwCh(nCh);
			if (pgwCh == NULL) return;
			PGWCH pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if (pgwBindCh == NULL) return;
			if (g_nEnableCpg183180 != 0 && pgwCh->nChType == CTI_ISUP_CH && pgwCh->nCallDir == CALL_OUT)
			{
				if (g_nEnableCpg183180 == 1) 
				{
					//模式1 收到acm 触发183 收到第一个cpg触发180 收到第二个cpg 触发183 后面的cpg 不触发消息
					pgwCh->nRcvIsupCpgTimes++;
					if (pgwCh->nRcvIsupCpgTimes == 1)
					{
						CtiSetKB(pgwBindCh->nCh, 4);//发送180
						LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwBindCh->nCh, __LINE__);
					}
					else if (pgwCh->nRcvIsupCpgTimes == 2)
					{
						CtiSetKB(pgwBindCh->nCh, 1);//发送183
						LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwBindCh->nCh, __LINE__);
					}
				} 
				else if (g_nEnableCpg183180 == 2)
				{
					//模式2 收到acm 触发183 在ANM前每收到一个cpg就触发一个183
					if(pgwCh->nState != GWS_OUT_CONNECTED && pgwCh->nState != GWS_IN_CONNECTED)
					{
						if (dwParam == 0x1)
						{
							CtiSetKB(pgwBindCh->nCh, 4);//发送180
							LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwBindCh->nCh, __LINE__);
						}
						else if (0x2 == dwParam || 0x3 == dwParam)
						{
							CtiSetKB(pgwBindCh->nCh, 1);//发送183
							LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwBindCh->nCh, __LINE__);
						}

						LogWrite(LOG_INFO, "CPG: dwParam=0x%02x", dwParam);

					}
					else
					{
						CtiSipChHold(pgwBindCh->nCh, TRUE);//发送reinvite hold
					}
				}
				else if (g_nEnableCpg183180 == 3)
				{
					//模式3 收到CPG消息  判断是否带原因指示码 带了则183里也带上IsupReason字段, 不带则183里也不带IsupReason字段
					//通话后收到CPG消息就不用管了
					int nRet = CtiIsHaveCpg(pgwCh->nCh);
					if (1 == nRet && (pgwCh->nState != GWS_OUT_CONNECTED && pgwCh->nState != GWS_IN_CONNECTED))
					{
						int nCpgLen = 0;
						char szCpgContent[281] = {0};
						CtiGetCpg(pgwCh->nCh, szCpgContent, &nCpgLen);
						if (nCpgLen > 0)
						{
							int nReasonLen = 0;
							char szReason[281] = {0};
							GetCpgReason(szCpgContent, nCpgLen, sizeof(szCpgContent), &nReasonLen, szReason);

							char szIsupReason[256] = {0};
							if (nReasonLen > 0)
							{	
								UCHAR ucResaon = 0;
								ucResaon = szReason[1] & 0x7f;    // 01111111
								sprintf(szIsupReason, "IsupReason:%d,%x", nReasonLen, ucResaon);
								CtiSetSipPara(szIsupReason);
								
								CtiSetKB(pgwBindCh->nCh, 1);//发送183
							}
							else
							{
								sprintf(szIsupReason, "IsupReason:0,0");
								CtiSetSipPara(szIsupReason);
							}

							LogWrite(LOG_INFO, "CPG Reason (%s)", szIsupReason);
						}
					}
				}
			}
			//+++ end  add by ym for DS-42648 客户想要实现收到acm 触发183 收到第一个cpg触发180 收到第二个cpg 触发183 后面的cpg 不触发消息 2015/12/07
			
		}
		else if (nAppend == CTI_PROC_SendDTMF)
		{
			//呼叫测试发送DT完成事件
			pgwCh = GetGwCh(nCh);
			if(pgwCh == NULL) return;
			if (pgwCh->bCallTest)
			{
				char szCallTestInfo[256] = {0};
				if (dwParam == 0)
				{
					sprintf(szCallTestInfo,"ch %d Send DTMF Success!",pgwCh->nCh);
				}
				else
				{
					sprintf(szCallTestInfo,"ch %d Send DTMF Fail!",pgwCh->nCh);
				}
				WriteCallTestInfo(szCallTestInfo);
			}

		}
		else if(nAppend == CTI_CHG_FlashCount)
		{//拍叉簧
			pgwCh = GetGwCh(nCh);
			if(pgwCh->nChType != CTI_USER_CH//不是FXS？怎么可能
				|| pgwCh->nCallDir != DIR_CALLEE//不是被叫也不行的
				) return ;
			if(g_tdmports[pgwCh->nPortIndex].bFLashing == FALSE)
			{
				//进入拍叉簧状态，需要与之前StopTalkWith，然后产生拨号音
				CtiStopTalkWith(pgwCh->nCh,pgwCh->nBindCh);
				CtiSendTone(pgwCh->nCh,0);
				pgwCh->nDialTime = 0;
				pgwCh->nDialCheckIndex = 0;
				NextStat(__LINE__,pgwCh,GWS_OUT_CALLFLASH);
			}
			else
			{
				//拍叉回来后要将之前的信号音清除掉
				CtiStopSendTone(pgwCh->nCh);
				memset(pgwCh->szFlashId,0,sizeof(pgwCh->szFlashId));
				pgwCh->nDialTime = 0;
				pgwCh->nDialCheckIndex = 0;
				g_tdmports[pgwCh->nPortIndex].bFLashing = FALSE;
				//取消拍叉簧状态，需要与之前TalkWith，回到正常通话状态
				CtiTalkWith(pgwCh->nCh,pgwCh->nBindCh);
				NextStat(__LINE__,pgwCh,GWS_OUT_CONNECTED);
			}

		}
		else if(nAppend == CTI_CHG_REDIRECT)
		{//呼叫转移，增加TEL2IP的计数
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_CallFwd,pgwCh->nCh);
		}
		else if (nAppend == CTI_CHG_BUSY)
		{
			CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Busy,0);
		}
		else if (nAppend == CTI_RCV_PRACK)
		{
			pgwCh = GetGwCh(nCh);
			if (pgwCh != NULL)
			{
				pgwCh->bRecvPrack = TRUE;
			}	
		}
		else if(nAppend == CTI_CHG_ToneAnalyze)
		{
			LogWrite(LOG_INFO,"CTI_CHG_ToneAnalyze -> nCh:%d, Type:%d\n", nCh, dwParam);
			if (dwParam == CHKTONE_BUSYTONE)
			{
				pgwCh = GetGwCh(nCh);
				if(pgwCh != NULL && pgwCh->nCallDir == CALL_OUT && g_globalrule.nBusyTone
					&&(!g_globalrule.nIgnoreBusyTone || (g_globalrule.nIgnoreBusyTone && pgwCh->nState != GWS_OUT_CONNECTED)))
				{
					pgwCh->nFinRsn = FIN_RSN_STATE_BUSY;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}
		}
		else if(nAppend == CTI_CHG_ISUPCHBLOCK)
		{
			int nLocalPcmNo, nTs;
			CtiChToPcmTs(nCh, &nLocalPcmNo, &nTs);
			ISUPBlockSendOption(nLocalPcmNo, nTs, dwParam);
		}
		else if (nAppend == CTI_CHG_ISUPPCMBLOCK)
		{
			ISUPBlockSendOption(nCh, 0, dwParam);
		}
		else if (nAppend == CTI_PROC_PlayEnd)  // add by fangbo for OS-12416 语音播放任务终止后 驱动上报的E_PROC_PlayEnd事件
		{
			pgwCh = GetGwCh(nCh);
			if(pgwCh == NULL) 
			{
				LogWrite(LOG_ERROR, "GetGwCh failed, return! line %d", __LINE__);
				return;
			}
			pgwCh->bPlay_stop = TRUE;
			
			//满足以下的条件，表示还需要再次播放声音  E1测呼入
			if ((pgwCh->nChType == CTI_ISUP_CH || pgwCh->nChType == CTI_TUP_CH || 
				pgwCh->nChType == CTI_ISDN_NET_CH || pgwCh->nChType == CTI_ISDN_USER_CH ||
				pgwCh->nChType == CTI_SS1_CH || pgwCh->nChType == CTI_SIP_CH)
				&& pgwCh->nCallDir == CALL_IN && pgwCh->nState == GWS_IN_WAIT_OUT_CONNECT)
			{
#if defined(SBC_500)
				if (pgwCh->nChType == CTI_SIP_CH)
				{
					PGWCH pgwBindCh = GetGwCh(pgwCh->nBindCh);
					if(pgwBindCh == NULL) return;	//有这种情况？？
						
					if (g_globalrule.nRecv180sendTone == 1 && pgwBindCh->nRec18xCode == 180 && pgwCh->nTipFileType == TIPELEM_EchoRing)
					{
						pgwCh->bPlayRingBackStart = false;
						if (0 != CtiStopPlay(pgwCh->nCh))
						{
							LogWrite(LOG_ERROR, "nRecv180sendTone=%d, CtiStopPlay failed! line %d", g_globalrule.nRecv180sendTone, __LINE__);
						}

						pgwCh->nTone = IVR_Echo_Ring;
						if (play_voice(pgwCh, TIPELEM_EchoRing))
						{
							pgwCh->bPlayRingBackStart = true;
						}
						else
						{
							LogWrite(LOG_ERROR, "nRecv180sendTone=%d, play_voice failed! line %d", g_globalrule.nRecv180sendTone, __LINE__);
						}
						pgwCh->nTipFileType = TIPELEM_EchoRing;
					}
				}
				else
#endif
				{
					if (pgwCh->nTipFileType == TIPELEM_Refer)   //refer声音文件
					{
						//refer声音播放结束之后先不处理，后续有需求再加......
					}
					else if (pgwCh->nTipFileType == TIPELEM_EchoRing)  //回铃音文件
					{
						pgwCh->bPlayRingBackStart = false;
						CtiStopPlay(pgwCh->nCh);

						pgwCh->nTone = IVR_Echo_Ring;
						if (play_voice(pgwCh, TIPELEM_EchoRing))
						{
							pgwCh->bPlayRingBackStart = true;
						}
						else
						{
							LogWrite(LOG_ERROR, "play_voice failed! bPlayRingBackStart = %d, line %d", pgwCh->bPlay_start, __LINE__);
						}
						pgwCh->nTipFileType = TIPELEM_EchoRing;
					}
				}
			}
		}
		else if(nAppend == CTI_PROC_AutoDial)
		{
			if(dwParam == DIAL_ECHOTONE || dwParam == DIAL_SESSION_PROCEEDING)
			{//收到180或者183
				pgwCh = GetGwCh(nCh);
				if(pgwCh == NULL) return;
				map<int, PCDRINFO>::iterator iter2;
				PCDRINFO pCdrInfo = NULL;
				SYSTEMTIME st;
				iter2 = g_cdrInfo.find(pgwCh->nBindCh);
				if (iter2 != g_cdrInfo.end())
				{
					pCdrInfo = (PCDRINFO)iter2->second;
					GetLocalTime(&st);
					sprintf(pCdrInfo->szRingtime, "%04u-%02u-%02u %02u:%02u:%02u.%03u",
						st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
				}
			}
		}
		else if(nAppend == CTI_CHG_COR)
		{//COR信号变化
			EMChStateChange(nCh,dwParam);
		}
		return ;
	}

	//通道状态事件
	ChStateChange(nCh,nState);
}


//驱动通道状态改变处理函数
void ChStateChange(int nCh,int nState)
{
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道

	PGWCH pgwBindCh = NULL;
	if(pgwCh->nChType == CTI_USER_CH)
		FXSChStateChange(nCh,nState);
	else if(pgwCh->nChType == CTI_ANALOG_CH)
		FXOChStateChange(nCh,nState);
	else if(pgwCh->nChType == CTI_SIP_CH)
		IPChStateChange(nCh,nState);
	else
		DGTChStateChange(nCh,nState);

	//进入通道的专门处理逻辑
	if(pgwCh->nCallDir == CALL_IN)
	{//呼入端状态事件触发
		HandleCallInCh(pgwCh);
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			HandleCallOutCh(pgwBindCh);
	}
	else if(pgwCh->nCallDir == CALL_OUT)
	{//呼出端状态事件触发
		HandleCallOutCh(pgwCh);
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			HandleCallInCh(pgwBindCh);
	}
	else
	{//其他状态的就不需要处理了

	}

	//如果通道即将进入clear状态，那么马上再执行一次状态机，使通道快速进入idle状态，以防新的呼叫马上进来了。
	pgwBindCh = GetGwCh(pgwCh->nBindCh);
	if (pgwCh->nState == GWS_CALL_CLEAR || (pgwBindCh != NULL && pgwBindCh->nState == GWS_CALL_CLEAR))
	{
		//进入通道的专门处理逻辑
		if (pgwCh->nCallDir == CALL_IN)
		{//呼入端状态事件触发
			HandleCallInCh(pgwCh);
			if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
				HandleCallOutCh(pgwBindCh);
		}
		else if (pgwCh->nCallDir == CALL_OUT)
		{//呼出端状态事件触发
			HandleCallOutCh(pgwCh);
			if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
				HandleCallInCh(pgwBindCh);
		}
		else
		{//其他状态的就不需要处理了

		}
	}
}
//网关统一定时器
void GWOnTimer()
{
	g_glbcallcnt.unLastTime += CTI_TIME_PERIOD_S;

	g_glbcallcnt.dwTimerCount++;

	if (g_glbcallcnt.dwTimerCount % PROCESS_COUNT != 0)
	{
		//到处理周期再轮训通道状态，否则会越来越卡，导致时间慢慢推迟！
		return;
	}

	for(int i = 0; i < g_nMaxCh; i++)
	{
		PGWCH pgwCh = GetGwCh(i);
		if(pgwCh == NULL) continue;
		pgwCh->dwStateLastTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
		if (pgwCh->bTalked)
		{
			pgwCh->dwTalkingTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
		}
		if(pgwCh->nCallDir == CALL_IN)
			HandleCallInCh(pgwCh);
		else if(pgwCh->nCallDir == CALL_OUT)
			HandleCallOutCh(pgwCh);
		else if(pgwCh->nChType == CTI_USER_CH && 
			pgwCh->nState == GWS_FXS_WAIT_HANGUP)
		{//FXS需要检查座席话机是否挂机了
			if(CtiGetChState(pgwCh->nCh) == CTI_CALL_STANDBY)
			{
				if(g_tdmports[pgwCh->nPortIndex].nCallWaiter >= 0)
				{
					PGWCH pgwBindCh = GetGwCh(g_tdmports[pgwCh->nPortIndex].nCallWaiter);
					if(pgwBindCh->bCallWaiting && pgwBindCh->nBindCh == pgwCh->nCh)
					{//将等待的呼叫接入
						pgwCh->nBindCh = pgwBindCh->nCh;
						g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
						NextCallDir(__LINE__,pgwCh,CALL_OUT);
						NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
					}
					else
					{//可能等待的呼叫自己已经释放掉了
						g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
					}
				}
				else
				{
					NextStat(__LINE__,pgwCh,GWS_IDLE);
				}

			}
		}

		if(pgwCh->nChType != CTI_SIP_CH
			&& pgwCh->nState == GWS_WAIT_TO_IDLE 
			&& pgwCh->dwStateLastTime > 2500)
		{
			CtiStopSendTone(pgwCh->nCh);
			CtiSetPTT(pgwCh->nCh, 0);
			NextStat(__LINE__,pgwCh,GWS_IDLE);
		}
		if (pgwCh->nState == GWS_WAIT_TO_IDLE && pgwCh->dwStateLastTime > 60000)	//防止hangup失败，超过5s重新hangup一下
		{
			if (CtiGetChState(pgwCh->nCh) != CTI_CALL_STANDBY)
			{
				CtiHangup(pgwCh->nCh);
				//防止hangup失败后，通道状态不会进入空闲，疯狂hangup，导致OCT忙死，这里重置下时间。 
				pgwCh->dwStateLastTime = 0;
			}
			else
			{
				CtiSetBindFlag(pgwCh->nCh, FALSE);
				NextStat(__LINE__, pgwCh, GWS_IDLE);
			}
		}
		//+++START+++added by gb for DS-40254 网关上增加超时挂断功能
		if(g_bEnableTimeOut)
		{
			if(GWS_IN_CONNECTED == pgwCh->nState &&  pgwCh->dwStateLastTime >= g_wTalkingTimeOut*60000)
			{
				CtiHangup(pgwCh->nCh);
				if(pgwCh->nBindCh != -1)
				{
					CtiHangup(pgwCh->nBindCh);
				}
				pgwCh->dwStateLastTime = 0;
			}
		}
		//+++END+++added by gb for DS-40254 网关上增加超时挂断功能
		
	}
	//+++STRAT+++  added by gb for DS-41330 针对某一地区的呼叫（区分区号，运营商）进行时间限制
	char szSubKey[64];
	char szKey[64];
	char szStartTime[64];
	DWORD dwCurTick;
	int i,temp;
	struct tm* ptm;
	struct timeval valtime;
	
	if(g_stForbiddenFlag.nIntervalTime  > 0 &&  g_stForbiddenFlag.nCount > 0)
	{
		gettimeofday(&valtime, NULL);
		ptm = localtime(&valtime.tv_sec);
		memset(szStartTime,0,64);
		sprintf(szStartTime, "%02d-%02d-%02d", ptm->tm_year+1900,ptm->tm_mon + 1,ptm->tm_mday);
		dwCurTick = (DWORD)mktime(ptm);
		
		if(dwCurTick >= g_stForbiddenFlag.dwStratTime)
		{
			if(g_stForbiddenFlag.nClearCnt == 0)
			{
				g_stForbiddenFlag.nClearCnt =1;
			}
			if((dwCurTick - g_stForbiddenFlag.dwStratTime) >=( g_stForbiddenFlag.nIntervalTime*24*60* 60)*g_stForbiddenFlag.nClearCnt)
			{
				fCloseCfgA(SMG_FORBIDDENTIME_CONFIG_FILE);
				for(int nLoop = 0; nLoop < 1000; nLoop++)
				{
					for(i=1;i<4;i++)
					{
						memset(szSubKey,0,64);
						memset(szKey,0,64);
						wsprintf(szSubKey,"ForbiddenLeftTime[%d][%d]",nLoop,i);
						temp= GetPrivateProfileInt("AreaConfig",szSubKey,-1,SMG_FORBIDDENTIME_CONFIG_FILE);
						if(temp != -1)
						{
							memset(szSubKey,0,64);
							wsprintf(szSubKey,"ForbiddenLeftTime[%d][%d]",nLoop,i);
							wsprintf(szKey,"%d", g_ForbiddenTime[nLoop].dwTimeMax[i]);
							WritePrivateProfileString("AreaConfig",szSubKey,szKey,SMG_FORBIDDENTIME_CONFIG_FILE);
							g_ForbiddenTime[nLoop].dwLeftTime[i] = g_ForbiddenTime[nLoop].dwTimeMax[i];
						}
					}
				}
				g_stForbiddenFlag.nClearCnt++; 
				memset(szKey,0,64);
				wsprintf(szKey,"%d", g_stForbiddenFlag.nClearCnt);
				WritePrivateProfileString("ForbiddenTime","nClearCnt",szKey,SMG_FORBIDDENTIME_CONFIG_FILE);
				fWriteCfgA(SMG_FORBIDDENTIME_CONFIG_FILE);
			}
		}
	}
	
	//+++END+++  added by gb for DS-41330 针对某一地区的呼叫（区分区号，运营商）进行时间限制
	if(g_CallerInfo_IP2Tel.dwAllowCallOutcnt > 0 &&  g_CallerInfo_IP2Tel.nIndate > 0)
	{
		gettimeofday(&valtime, NULL);
		ptm = localtime(&valtime.tv_sec);
		memset(szStartTime,0,64);
		sprintf(szStartTime, "%02d-%02d-%02d",
			    ptm->tm_year+1900,
                        ptm->tm_mon + 1,
                        ptm->tm_mday);
		dwCurTick = (DWORD)mktime(ptm) + g_CallerInfo_IP2Tel.dwTimezoneSecond;
		if(dwCurTick >=  g_CallerInfo_IP2Tel.dwStartTime)
		{
			if(g_CallerInfo_IP2Tel.nClearCnt == 0)
			{
				g_CallerInfo_IP2Tel.nClearCnt =1;
			}
			if((dwCurTick - g_CallerInfo_IP2Tel.dwStartTime) >= ( g_CallerInfo_IP2Tel.nIndate*24*60* 60)*g_CallerInfo_IP2Tel.nClearCnt)
			{
				for(int nLoop = 0; nLoop < g_CallerInfo_IP2Tel.dwCount; nLoop++)
				{
					memset(szSubKey,0,64);
					memset(szKey,0,64);
					wsprintf(szSubKey,"CurCallOutcnt%d",nLoop);
					temp= GetPrivateProfileInt("CallOutCnt_IP2Tel",szSubKey,-1,SMG_CALLOUTCNT_FILE);
					if(temp != -1)
					{
						g_CallerInfo_IP2Tel.dwCurCallOutcnt[nLoop] = 0;
					}		
				}
				g_CallerInfo_IP2Tel.nClearCnt++;
				g_ndeleSelected = 0;
				fCloseCfgA(SMG_CALLOUTCNT_FILE);
				wsprintf(szKey,"%d", g_CallerInfo_IP2Tel.nClearCnt);
				WritePrivateProfileString("CallOutClear","ClearCnt",szKey,SMG_CALLOUTCNT_FILE);
				fWriteCfgA(SMG_CALLOUTCNT_FILE);
			}
		}
	}
}

int SetTxOriginalCallerID(int nCh, int nChType, char *szCallerId,char *szCalledId)
{
	char sztemp[32];
	int nPcm = -1;
	BOOL bIsEnablePcm = FALSE;
	int index;
	
	for(int i=g_OriginalCallerInfo.dwCurrentPos+1; i<g_OriginalCallerInfo.dwCount; i++)
	{
		//modify by fangbo for DS-48974, 2016-10-12
		if((MatchListRule(szCallerId,g_OriginalCallerInfo.szCalleridPre[i]) || !strncmp(szCallerId, g_OriginalCallerInfo.szCalleridPre[i], strlen(g_OriginalCallerInfo.szCalleridPre[i])-1)) 
		&& (MatchListRule(szCalledId,g_OriginalCallerInfo.szCalledidPre[i]) || !strncmp(szCalledId, g_OriginalCallerInfo.szCalledidPre[i], strlen(g_OriginalCallerInfo.szCalledidPre[i])-1)))
		{
			//+++START+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(g_bExistOriginalConfig)
			{
				bIsEnablePcm = TRUE;	
			}
			else
			{
				nPcm = GetPcmNo(nCh);
				for(index=0; index< g_OriginalCallerInfo.aPcmIndexCount[i]; index++)
				{
					if(nPcm == g_OriginalCallerInfo.aPcmIndexGruop[i][index])
					{
						bIsEnablePcm = TRUE;	
						break;
					}
				}
			}
			//+++END+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(bIsEnablePcm)
			{
				if((CTI_TUP_CH == nChType) ||
				   (CTI_ISUP_CH == nChType && g_isupParam.bSendOriginalCallerID) || 
				   ((CTI_ISDN_NET_CH == nChType || CTI_ISDN_USER_CH == nChType) && g_isdnParam.bSendOriginalCallerIDISDN))
				{
					CtiSetTxOriginalCallerID(nCh,g_OriginalCallerInfo.szCurrentNumber[i]);
				}

				strcpy(sztemp,StrMinus(g_OriginalCallerInfo.szNum[i],"1"));
				StrDel0(sztemp);
				if(strcmp(g_OriginalCallerInfo.szCurrentNumber[i],strAdd(g_OriginalCallerInfo.szStartOriginalCallerid[i],sztemp)) != 0)
				{//原被叫号码递增
					strcpy(g_OriginalCallerInfo.szCurrentNumber[i],strAdd(g_OriginalCallerInfo.szCurrentNumber[i],"1"));
				}
				else
				{
					strcpy(g_OriginalCallerInfo.szCurrentNumber[i],g_OriginalCallerInfo.szStartOriginalCallerid[i]);
					g_OriginalCallerInfo.dwCurrentPos = i;
				}
				return 0;
			}
		}
	}
	for(int i=0; i<g_OriginalCallerInfo.dwCurrentPos+1; i++)
	{
		//modify by fangbo for DS-48974, 2016-10-12
		if((MatchListRule(szCallerId,g_OriginalCallerInfo.szCalleridPre[i]) || !strncmp(szCallerId, g_OriginalCallerInfo.szCalleridPre[i], strlen(g_OriginalCallerInfo.szCalleridPre[i])-1)) 
		 && (MatchListRule(szCalledId,g_OriginalCallerInfo.szCalledidPre[i]) || !strncmp(szCalledId, g_OriginalCallerInfo.szCalledidPre[i], strlen(g_OriginalCallerInfo.szCalledidPre[i])-1)))
		{
			//+++START+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(g_bExistOriginalConfig)
			{
				bIsEnablePcm = TRUE;	
			}
			else
			{
				nPcm = GetPcmNo(nCh);
				for(index=0; index< g_OriginalCallerInfo.aPcmIndexCount[i]; index++)
				{
					if(nPcm == g_OriginalCallerInfo.aPcmIndexGruop[i][index])
					{
						bIsEnablePcm = TRUE;	
						break;
					}
				}
			}
			//+++END+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(bIsEnablePcm)
			{
				if((CTI_TUP_CH == nChType) ||
				   (CTI_ISUP_CH == nChType && g_isupParam.bSendOriginalCallerID) ||
				   ((CTI_ISDN_NET_CH == nChType || CTI_ISDN_USER_CH == nChType) && g_isdnParam.bSendOriginalCallerIDISDN))
				{
					CtiSetTxOriginalCallerID(nCh,g_OriginalCallerInfo.szCurrentNumber[i]);
				}
				strcpy(sztemp,StrMinus(g_OriginalCallerInfo.szNum[i],"1"));
				StrDel0(sztemp);
				if(strcmp(g_OriginalCallerInfo.szCurrentNumber[i],strAdd(g_OriginalCallerInfo.szStartOriginalCallerid[i],sztemp)) != 0)
				{//原被叫号码递增
					strcpy(g_OriginalCallerInfo.szCurrentNumber[i],strAdd(g_OriginalCallerInfo.szCurrentNumber[i],"1"));
				}
				else
				{
					strcpy(g_OriginalCallerInfo.szCurrentNumber[i],g_OriginalCallerInfo.szStartOriginalCallerid[i]);
					g_OriginalCallerInfo.dwCurrentPos = i;
				}
				return 0;
			}
		}
	}
	return 1;
}

//通过Chcaller.ini设置主叫号码   add by fangbo for OS-9364, 2016-12-27
void SetCallerIDFromChcaller(char *szCallerId,PCallerPool CallerInfo, PGWCH pgwBindCh)
{
	int count = 0;
	int nStartCh = 0;
	
	count = pgwBindCh->nCh - SGW_IP_CH_NUM;    //与PCM0的起始通道的差值   3016 SGW_IP_CH_NUM=512
	if (strcmp(CallerInfo->nPcmChCaller[count], "null") != 0)    //not null
		sprintf(szCallerId, "%s", CallerInfo->nPcmChCaller[count]);

	LogWrite(LOG_INFO, "Chcaller.ini Ch(%d), CallerId(%s), count(%d) startCh(%d) at line %d", pgwBindCh->nCh, szCallerId, count, SGW_IP_CH_NUM, __LINE__);

}

//设置PSTN呼转原被叫号码
int SetFWDingOriginalCallerID(int nCh, int nChType, char *szCalledId)
{
	int i=0;
	int bRet = FALSE;
	int nFlen = 0;
	int nSlen = 0;
	
	for(i=0; i<g_PSTNCallFWDingInfo.dwCount; i++)
	{
		nFlen = strlen(szCalledId);
		nSlen = strlen(g_PSTNCallFWDingInfo.szOriginalCalledid[i]);
		bRet = MatchOriginalCalled(szCalledId, nFlen, g_PSTNCallFWDingInfo.szOriginalCalledid[i], nSlen);
		if (!bRet)   //没有匹配成功 直接返回1
		{
			return 1;
		}
		else
		{
			if((CTI_ISUP_CH == nChType && g_isupParam.bSendOriginalCallerID) 
			|| ((CTI_ISDN_NET_CH == nChType || CTI_ISDN_USER_CH == nChType) && g_isdnParam.bSendOriginalCallerIDISDN))
			{
				CtiSetTxOriginalCallerID(nCh, szCalledId);
			}
			return 0;
		}
	}

	return 1;
}

//设置PSTN呼转改发信息
int SetFWDingRedirectingParam(int nCh, char *szCalledId)
{
	int nPara;
	WORD wRedirectingParam = 0x0331; 

	for(int i=0; i<g_PSTNCallFWDingInfo.dwCount; i++)
	{
		int nFlen = strlen(szCalledId);
		int nSlen = strlen(g_PSTNCallFWDingInfo.szOriginalCalledid[i]);
		int bRet = MatchOriginalCalled(szCalledId, nFlen, g_PSTNCallFWDingInfo.szOriginalCalledid[i], nSlen);
		if (!bRet)   //没有匹配成功 直接返回1
		{
			return 1;
		}
		else
		{
			sscanf(g_PSTNCallFWDingInfo.szRedirectingParam[i], "%x", &nPara);
			wRedirectingParam = (WORD)nPara;
			CtiSetIsupParameter(nCh,0x01,0x13,2,(PUCHAR)&wRedirectingParam);
			return 0;
		}
	}

	return 1;
}

//设置PSTN呼转 CtiAutoDial
int CtiAutoDialForFWDing(PGWCH pgwCh)
{
	int i=0;
	int nFlen = 0, nSlen = 0;
	int bRet = FALSE;

	//++start++  mod by fangbo for DS-57930, 2017-11-17
	//PSTN呼转功能 原被叫号码对应多个不同的被叫号码时可以循环递增的方式呼转
	int nCalledCnt = 0;
	for(i=0; i<g_PSTNCallFWDingInfo.dwCount; i++)
	{
		nFlen = strlen(pgwCh->szCalledId);
		nSlen = strlen(g_PSTNCallFWDingInfo.szOriginalCalledid[i]);
		bRet = MatchOriginalCalled(pgwCh->szCalledId, nFlen, g_PSTNCallFWDingInfo.szOriginalCalledid[i], nSlen);
		if (!bRet)   //没有匹配成功 直接返回1
		{
			continue;
		}
		else
		{
			nCalledCnt++;
		}
	}

	int cnt = 0;
	for(i=0; i<g_PSTNCallFWDingInfo.dwCount; i++)
	{
		nFlen = strlen(pgwCh->szCalledId);
		nSlen = strlen(g_PSTNCallFWDingInfo.szOriginalCalledid[i]);
		bRet = MatchOriginalCalled(pgwCh->szCalledId, nFlen, g_PSTNCallFWDingInfo.szOriginalCalledid[i], nSlen);
		if (!bRet)   //没有匹配成功 直接返回1
		{
			continue;
		}
		else
		{
			if (g_PSTNCallFWDingInfo.bIsCIR[i] == FALSE)
			{
				memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
				strcpy(pgwCh->szCalledId,g_PSTNCallFWDingInfo.szCalledid[i]);

				g_PSTNCallFWDingInfo.bIsCIR[i] = TRUE;
			}
			else
			{
				cnt++;
				continue;
			}
		
			CtiAutoDial(pgwCh->nCh, pgwCh->szCalledId);
			return 0;
		}
	}

	if (nCalledCnt == cnt)   //计数相同  说明都已经是循环过了 都是true 所以就要从第一个开始  然后重新false
	{
		for(i=0; i<g_PSTNCallFWDingInfo.dwCount; i++)
		{
			nFlen = strlen(pgwCh->szCalledId);
			nSlen = strlen(g_PSTNCallFWDingInfo.szOriginalCalledid[i]);
			bRet = MatchOriginalCalled(pgwCh->szCalledId, nFlen, g_PSTNCallFWDingInfo.szOriginalCalledid[i], nSlen);
			if (!bRet)   //没有匹配成功 直接返回1
			{
				continue;
			}
			else
			{
				g_PSTNCallFWDingInfo.bIsCIR[i] = FALSE;
			}
		}
		
		for(i=0; i<g_PSTNCallFWDingInfo.dwCount; i++)
		{
			nFlen = strlen(pgwCh->szCalledId);
			nSlen = strlen(g_PSTNCallFWDingInfo.szOriginalCalledid[i]);
			bRet = MatchOriginalCalled(pgwCh->szCalledId, nFlen, g_PSTNCallFWDingInfo.szOriginalCalledid[i], nSlen);
			if (!bRet)   //没有匹配成功 直接返回1
			{
				continue;
			}
			else
			{
				memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
				strcpy(pgwCh->szCalledId,g_PSTNCallFWDingInfo.szCalledid[i]);
				g_PSTNCallFWDingInfo.bIsCIR[i] = TRUE;
				CtiAutoDial(pgwCh->nCh, pgwCh->szCalledId);
				return 0;
			}
		}
	}
	//++end++  mod by fangbo for DS-57930, 2017-11-17

	return 1;
}


//设置主叫号码
int SetCallerIDFromList(char *szCallerId,PCallerPool CallerInfo,int nFirstRule,int nDstGroup,int nDir)
{
	int nResult = -1;
	BOOL bAppoint = FALSE;
	BOOL bReSearch = FALSE;
	BOOL bHaveResource = FALSE;
	//主叫号码变换池不符合IP->PSTN指定主叫前缀的呼叫，只要不变换主叫号码就好不用挂断 170 bug112
	if(strncmp(szCallerId,CallerInfo->szPrefix,strlen(CallerInfo->szPrefix)) && strcmp(CallerInfo->szPrefix,"*"))
	{
		return nResult;
	}

	if(CallerInfo->dwCount > 0)
	{//在有主叫号码池情况下，寻找符合条件的外呼通道

		//查询该PCM(组)是否被指定，指定需要单独查找170 bug119
		for(int i=0; i<CallerInfo->dwCount; i++)
		{
			if (CALL_IPTOPSTN==nDir)
			{
				if (CallerInfo->nDstGroup[i]==nDstGroup)
				{
					bAppoint = TRUE;
					break;
				}	
			}
			else
			{
				if (CallerInfo->nSrcGroup[i]==nDstGroup)
				{
					bAppoint = TRUE;
					break;
				}
			}
		}

		if (bAppoint == TRUE)
		{

		SERACH_1:

			for(int i=CallerInfo->nCurrentPos+1; i<CallerInfo->dwCount; i++)
			{
				if(CallerInfo->dwCurrentResource[i] > 0 	//有呼出资源
				&& (!strncmp(szCallerId,CallerInfo->szPrefix,strlen(CallerInfo->szPrefix)) || !strcmp(CallerInfo->szPrefix,"*"))
				&& ((CALL_IPTOPSTN==nDir && CallerInfo->nDstGroup[i]==nDstGroup) || (CALL_PSTNTOIP==nDir && CallerInfo->nSrcGroup[i]==nDstGroup)) //如果是IP->PSTN则符合目的PCM，如果是PSTN->IP则符合源PCM(-1表示任意)
				&& ((CALL_IPTOPSTN==nDir && ((CallerInfo->dwCurCallOutcnt[i]<CallerInfo->dwAllowCallOutcnt) || (CallerInfo->dwAllowCallOutcnt<=0))) || (CALL_PSTNTOIP==nDir))) //如果是IP->PSTN则需要外呼次数小于配置值，  如果是PSTN->IP则没有限制
				{
					strcpy(szCallerId,CallerInfo->szCallerid[i]);
					if(nFirstRule == ROUTE_FIRST)
						CallerInfo->dwCurrentResource[i]--;
					if (CALL_IPTOPSTN == nDir)
					{
						CallerInfo->dwCurCallOutcnt[i]++;
					}
					CallerInfo->nCurrentPos = i;
					nResult = i;
					return nResult;
				}
			}
			for(int i=0; i<CallerInfo->nCurrentPos+1; i++)
			{
				if(CallerInfo->dwCurrentResource[i] > 0 	//有呼出资源
				&& (!strncmp(szCallerId,CallerInfo->szPrefix,strlen(CallerInfo->szPrefix)) || !strcmp(CallerInfo->szPrefix,"*"))
				&& ((CALL_IPTOPSTN==nDir && CallerInfo->nDstGroup[i]==nDstGroup) || (CALL_PSTNTOIP==nDir && CallerInfo->nSrcGroup[i]==nDstGroup)) //如果是IP->PSTN则符合目的PCM，如果是PSTN->IP则符合源PCM(-1表示任意)
				&& ((CALL_IPTOPSTN==nDir && ((CallerInfo->dwCurCallOutcnt[i]<CallerInfo->dwAllowCallOutcnt) || (CallerInfo->dwAllowCallOutcnt<=0))) || (CALL_PSTNTOIP==nDir))) //如果是IP->PSTN则需要外呼次数小于配置值，  如果是PSTN->IP则没有限制
				{
					strcpy(szCallerId,CallerInfo->szCallerid[i]);
					if(nFirstRule == ROUTE_FIRST)
						CallerInfo->dwCurrentResource[i]--;
					if (CALL_IPTOPSTN == nDir)
					{
						CallerInfo->dwCurCallOutcnt[i]++;
					}
					CallerInfo->nCurrentPos = i;
					nResult = i;
					return nResult;
				}
			}

			if (bReSearch == FALSE)
			{
				bReSearch = TRUE;

				//可能是没有资源了，恢复目的组的资源，再去重新找一遍吧
				for(int i=0; i<CallerInfo->dwCount; i++)
				{
					if ((CALL_IPTOPSTN==nDir && CallerInfo->nDstGroup[i]==nDstGroup) || (CALL_PSTNTOIP==nDir && CallerInfo->nSrcGroup[i]==nDstGroup))
					{
						if(CallerInfo->dwCurrentResource[i] <= 0)
						{
							CallerInfo->dwCurrentResource[i] = CallerInfo->dwMaxResource[i];
						}	
					}	
				}

				goto SERACH_1;
			}
		}
		else
		{

		SERACH_2:

			for(int i=CallerInfo->nCurrentPos+1; i<CallerInfo->dwCount; i++)
			{
				//如果中继组对应的PCM中继没有设置号码池，也会走进来，在有资源的情况下无需再去恢复资源
				if (bHaveResource == FALSE && CallerInfo->dwCurrentResource[i] > 0)
				{
					bHaveResource = TRUE;
				}

				if(CallerInfo->dwCurrentResource[i] > 0 	//有呼出资源
				&& (!strncmp(szCallerId,CallerInfo->szPrefix,strlen(CallerInfo->szPrefix)) || !strcmp(CallerInfo->szPrefix,"*"))
				&& ((CALL_IPTOPSTN==nDir && -1==CallerInfo->nDstGroup[i]) || (CALL_PSTNTOIP==nDir && -1==CallerInfo->nSrcGroup[i])) //如果是IP->PSTN则符合目的PCM，如果是PSTN->IP则符合源PCM(-1表示任意)
				&& ((CALL_IPTOPSTN==nDir && ((CallerInfo->dwCurCallOutcnt[i]<CallerInfo->dwAllowCallOutcnt) || (CallerInfo->dwAllowCallOutcnt<=0))) || (CALL_PSTNTOIP==nDir))) //如果是IP->PSTN则需要外呼次数小于配置值，  如果是PSTN->IP则没有限制
				{
					strcpy(szCallerId,CallerInfo->szCallerid[i]);
					if(nFirstRule == ROUTE_FIRST)
						CallerInfo->dwCurrentResource[i]--;
					if (CALL_IPTOPSTN == nDir)
					{
						CallerInfo->dwCurCallOutcnt[i]++;
					}
					CallerInfo->nCurrentPos = i;
					nResult = i;
					return nResult;
				}
			}
			for(int i=0; i<CallerInfo->nCurrentPos+1; i++)
			{
				//如果中继组对应的PCM中继没有设置号码池，也会走进来，在有资源的情况下无需再去恢复资源
				if (bHaveResource == FALSE && CallerInfo->dwCurrentResource[i] > 0)
				{
					bHaveResource = TRUE;
				}

				if(CallerInfo->dwCurrentResource[i] > 0 	//有呼出资源
				&& (!strncmp(szCallerId,CallerInfo->szPrefix,strlen(CallerInfo->szPrefix)) || !strcmp(CallerInfo->szPrefix,"*"))
				&& ((CALL_IPTOPSTN==nDir && -1==CallerInfo->nDstGroup[i]) || (CALL_PSTNTOIP==nDir && -1==CallerInfo->nSrcGroup[i])) //如果是IP->PSTN则符合目的PCM，如果是PSTN->IP则符合源PCM(-1表示任意)
				&& ((CALL_IPTOPSTN==nDir && ((CallerInfo->dwCurCallOutcnt[i]<CallerInfo->dwAllowCallOutcnt) || (CallerInfo->dwAllowCallOutcnt<=0))) || (CALL_PSTNTOIP==nDir))) //如果是IP->PSTN则需要外呼次数小于配置值，  如果是PSTN->IP则没有限制
				{
					strcpy(szCallerId,CallerInfo->szCallerid[i]);
					if(nFirstRule == ROUTE_FIRST)
						CallerInfo->dwCurrentResource[i]--;
					if (CALL_IPTOPSTN == nDir)
					{
						CallerInfo->dwCurCallOutcnt[i]++;
					}
					CallerInfo->nCurrentPos = i;
					nResult = i;
					return nResult;
				}
			}

			if (bReSearch == FALSE && bHaveResource == FALSE)
			{
				bReSearch = TRUE;
				bHaveResource = TRUE;

				//没有资源了，恢复资源，再去重新找一遍吧
				for(int i=0; i<CallerInfo->dwCount; i++)
				{
					if(CallerInfo->dwCurrentResource[i] <= 0)
					{
						CallerInfo->dwCurrentResource[i] = CallerInfo->dwMaxResource[i];
					}	
				}

				goto SERACH_2;
			}
		}
	}
	
	if(CALL_IPTOPSTN==nDir && CallerInfo->dwAllowCallOutcnt>0)
	{
		if (CallerInfo->nType == 0)
		{
			//如果是IP->PSTN方向，则判断IP->PSTN的指定模式，如果是 SIP侧直接拒绝 模式
			nResult = -3;
		} 
		else
		{
			//如果是IP->PSTN方向，则判断IP->PSTN的指定模式，如果是 指定号码呼叫 模式，则使用备用号码外呼
			strcpy(szCallerId, CallerInfo->szCallerTmp);
			nResult = -2;
		}
		
		return nResult;
	}

	return nResult;
}

//释放主叫号码资源
void ReleaseCallerIDResource(char *szCallerId,PCallerPool CallerInfo,int nDstGroup,int nPos)
{
	//挂机时释放资源，会导致pcm中继组中存在多条中继循环递增方式呼叫时主叫号码不变的问题 DS-79454
	//修改为：查找不到资源再去释放资源，然后重新找一遍
	//if(nPos < CallerInfo->dwCount && CallerInfo->dwCurrentResource[nPos] < CallerInfo->dwMaxResource[nPos])
	//	CallerInfo->dwCurrentResource[nPos]++;

	return;
}

//设置改发的号码
int SetTxRedirectingNum(int nCh,char *szCallerId,char *szCalledId)
{
	char sztemp[32];
	int nParam;
	WORD RedirectingParam;
	int nPcm = -1;
	BOOL bIsEnablePcm = FALSE;
	int index;
	
	for(int i=g_RedirectingNumberInfo.dwCurrentPos+1; i<g_RedirectingNumberInfo.dwCount; i++)
	{
		if((!strncmp(szCallerId,g_RedirectingNumberInfo.szCalleridPre[i],strlen(g_RedirectingNumberInfo.szCalleridPre[i]))
			|| !strcmp(g_RedirectingNumberInfo.szCalleridPre[i],"*")) && (!strcmp(g_RedirectingNumberInfo.szCalledidPre[i],"*")
			|| !strncmp(szCalledId,g_RedirectingNumberInfo.szCalledidPre[i],strlen(g_RedirectingNumberInfo.szCalledidPre[i])))
			)
		{
			//+++START+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(g_bExistRedirectConfig)
			{
				bIsEnablePcm = TRUE;
			}
			else
			{
				nPcm = GetPcmNo(nCh);
				for(index=0; index< g_RedirectingNumberInfo.aPcmIndexCount[i]; index++)
				{
					if(nPcm == g_RedirectingNumberInfo.aPcmIndexGruop[i][index])
					{
						bIsEnablePcm = TRUE;	
						break;
					}
				}
			}
			//+++END+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(bIsEnablePcm)
			{
				sscanf(g_RedirectingNumberInfo.szRedirectingParam[i],"%x",&nParam);
				RedirectingParam = (WORD)nParam;
				if(g_isupParam.bSendRedirectingNumber)
				{
					CtiSetIsupParameter(nCh,0x01,0x13,2,(PUCHAR)&RedirectingParam);
					CtiSetTxRedirectingNum(nCh,g_RedirectingNumberInfo.szCurrentNumber[i]);
				}
				strcpy(sztemp,StrMinus(g_RedirectingNumberInfo.szNum[i],"1"));
				StrDel0(sztemp);
				if(strcmp(g_RedirectingNumberInfo.szCurrentNumber[i],strAdd(g_RedirectingNumberInfo.szStartRedirectingNumber[i],sztemp)) != 0)
				{//改发的号码递增
					strcpy(g_RedirectingNumberInfo.szCurrentNumber[i],strAdd(g_RedirectingNumberInfo.szCurrentNumber[i],"1"));
				}
				else
				{
					strcpy(g_RedirectingNumberInfo.szCurrentNumber[i],g_RedirectingNumberInfo.szStartRedirectingNumber[i]);
					g_RedirectingNumberInfo.dwCurrentPos = i;
				}
				return 0;
			}
		}
	}
	for(int i=0; i<g_RedirectingNumberInfo.dwCurrentPos+1; i++)
	{
		if((!strncmp(szCallerId,g_RedirectingNumberInfo.szCalleridPre[i],strlen(g_RedirectingNumberInfo.szCalleridPre[i]))
			|| !strcmp(g_RedirectingNumberInfo.szCalleridPre[i],"*")) && (!strcmp(g_RedirectingNumberInfo.szCalledidPre[i],"*")
			|| !strncmp(szCalledId,g_RedirectingNumberInfo.szCalledidPre[i],strlen(g_RedirectingNumberInfo.szCalledidPre[i])))
			)
		{
			//+++START+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(g_bExistRedirectConfig)
			{
				bIsEnablePcm = TRUE;
			}
			else
			{
				nPcm = GetPcmNo(nCh);
				for(index=0; index< g_RedirectingNumberInfo.aPcmIndexCount[i]; index++)
				{
					if(nPcm == g_RedirectingNumberInfo.aPcmIndexGruop[i][index])
					{
						bIsEnablePcm = TRUE;	
						break;
					}
				}
			}
			//+++END+++added by gb for DS-40399 改发号码和原被叫号码池、改发的号码增加PCM指定功能 2015/9/10
			if(bIsEnablePcm)
			{
				sscanf(g_RedirectingNumberInfo.szRedirectingParam[i],"%x",&nParam);
				RedirectingParam = (WORD)nParam;
				if(g_isupParam.bSendRedirectingNumber)
				{
					CtiSetIsupParameter(nCh,0x01,0x13,2,(PUCHAR)&RedirectingParam);
					CtiSetTxRedirectingNum(nCh,g_RedirectingNumberInfo.szCurrentNumber[i]);
				}
				strcpy(sztemp,StrMinus(g_RedirectingNumberInfo.szNum[i],"1"));
				StrDel0(sztemp);
				if(strcmp(g_RedirectingNumberInfo.szCurrentNumber[i],strAdd(g_RedirectingNumberInfo.szStartRedirectingNumber[i],sztemp)) != 0)
				{//改发的号码递增
					strcpy(g_RedirectingNumberInfo.szCurrentNumber[i],strAdd(g_RedirectingNumberInfo.szCurrentNumber[i],"1"));
				}
				else
				{
					strcpy(g_RedirectingNumberInfo.szCurrentNumber[i],g_RedirectingNumberInfo.szStartRedirectingNumber[i]);
					g_RedirectingNumberInfo.dwCurrentPos = i;
				}
				return 0;
			}
		}
	}
	return 1;
}

//设置通用号码
void SetGenericNumber(int nCh,char *szCallerID)
{
	UCHAR GenericNumber[256];
	int nlength = strlen(szCallerID);
	int i,j;
	//先取消设置
	CtiSetIsupParameter(nCh,0x01,0xc0,0,NULL);
	if(strlen(szCallerID) == 0)
		return;
	for(i=0; i<strlen(szCallerID); i++)
	{//非数字
		if(szCallerID[i] < '0' || szCallerID[i] > '9')
			return;
	}
	memset(GenericNumber,0,sizeof(GenericNumber));
	//号码修饰符标识语： 0x06增加的主叫用户号码
	GenericNumber[0] = (UCHAR)g_isupParam.wGenericParam[0];
	if(nlength%2 == 0)
	{
		nlength = nlength/2;
		GenericNumber[1] = (UCHAR)g_isupParam.wGenericParam[1];
	}
	else
	{
		nlength = (nlength/2)+1;
		GenericNumber[1] = (UCHAR)(g_isupParam.wGenericParam[1] | 0x80);
	}
	GenericNumber[2] = (UCHAR)g_isupParam.wGenericParam[2];
	for(i=0,j=0; i<nlength; i++)
	{
		j = 2*i;
		if(j+1 <= strlen(szCallerID)-1)
			GenericNumber[i+3] = (szCallerID[j+1] - '0')<<4 | (szCallerID[j] - '0');
		else
			GenericNumber[i+3] = 0x0<<4 | (szCallerID[j] - '0');
	}
	CtiSetIsupParameter(nCh,0x01,0xc0,nlength+3,GenericNumber);
}
void SetGenericNumberForTest(int nCh,char *szCallerID,char *szGenericParam)
{
	UCHAR GenericNumber[256];
	int nlength = strlen(szCallerID);
	int param[3];
	int i,j;
	//先取消设置
	CtiSetIsupParameter(nCh,0x01,0xc0,0,NULL);
	if(strlen(szCallerID) == 0)
		return;
	for(i=0; i<strlen(szCallerID); i++)
	{//非数字
		if(szCallerID[i] < '0' || szCallerID[i] > '9')
			return;
	}
	sscanf(szGenericParam,"%x,%x,%x",&param[0],&param[1],&param[2]);
	memset(GenericNumber,0,sizeof(GenericNumber));
	//号码修饰符标识语： 0x06增加的主叫用户号码
	GenericNumber[0] = (UCHAR)((WORD)param[0]);
	if(nlength%2 == 0)
	{
		nlength = nlength/2;
		GenericNumber[1] = (UCHAR)((WORD)param[1]);
	}
	else
	{
		nlength = (nlength/2)+1;
		GenericNumber[1] = (UCHAR)(((WORD)param[1]) | 0x80);
	}
	GenericNumber[2] = (UCHAR)((WORD)param[2]);
	for(i=0,j=0; i<nlength; i++)
	{
		j = 2*i;
		if(j+1 <= strlen(szCallerID)-1)
			GenericNumber[i+3] = (szCallerID[j+1] - '0')<<4 | (szCallerID[j] - '0');
		else
			GenericNumber[i+3] = 0x0<<4 | (szCallerID[j] - '0');
	}
	CtiSetIsupParameter(nCh,0x01,0xc0,nlength+3,GenericNumber);
}

void CtiSetGenericNumberOriCalledForTest(int nCh, char *szGenericNumber, char *szGenericParam)
{
	UCHAR GenericNumber[256];
	int nGenericLen = strlen(szGenericNumber);
	int param[3];
	int i,j;
	//先取消设置
	CtiSetIsupParameter(nCh,0x01,0xc0,0,NULL);

	if(nGenericLen == 0)
		return;
	for(i=0; i<nGenericLen; i++)
	{//非数字
		if(szGenericNumber[i] < '0' || szGenericNumber[i] > '9')
			return;
	}
	sscanf(szGenericParam,"%x,%x,%x",&param[0],&param[1],&param[2]);
	memset(GenericNumber,0,sizeof(GenericNumber));
	//号码修饰符标识语： 0x06增加的主叫用户号码
	GenericNumber[0] = (UCHAR)((WORD)param[0]);
	if(nGenericLen%2 == 0)
	{
		nGenericLen = nGenericLen/2;
		GenericNumber[1] = (UCHAR)((WORD)param[1]);
	}
	else
	{
		nGenericLen = (nGenericLen/2)+1;
		GenericNumber[1] = (UCHAR)(((WORD)param[1]) | 0x80);
	}
	GenericNumber[2] = (UCHAR)((WORD)param[2]);
	for(i=0,j=0; i<nGenericLen; i++)
	{
		j = 2*i;
		if(j+1 <= strlen(szGenericNumber)-1)
			GenericNumber[i+3] = (szGenericNumber[j+1] - '0')<<4 | (szGenericNumber[j] - '0');
		else
			GenericNumber[i+3] = 0x0<<4 | (szGenericNumber[j] - '0');
	}
	CtiSetIsupParameter(nCh,0x01,0xc0,nGenericLen+3,GenericNumber);
}

//+++START+++added by gb for DS-40287 实现sip中继组的并发限制
int GetSipGrroupCallInResource(int nSipGroup)
{
	int i = 0;
	int nTotalResUsed = 0;
	char szRemoterInfo[256] = { 0 };
	map<string,PSIPRESOURCE>:: iterator iter;
	PSIPRESOURCE pTmp = NULL;

	for(i = 0; i< MAX_SIP_TRUNKS; i++)
	{
		if(g_sip4Call[i].bUsed &&  (g_sip4Call[i].nGroupIndex == nSipGroup)) 
			{
				if (IsIpv6(g_sip4Call[i].szRemoteAddr))
					sprintf(szRemoterInfo,"[%s]:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
				else
					sprintf(szRemoterInfo,"%s:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
				if(g_sip4Call[i].bSIPAgent)
					sprintf(szRemoterInfo,"%s",g_sip4Call[i].szSAusername);
				if ((iter = g_mpSipResource.find(szRemoterInfo)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						nTotalResUsed += pTmp->nSipInResource;
					}
				}
			}
	}
	return nTotalResUsed ;
}

int GetSipGrroupCallOutResource(int nSipGroup)
{
	int i = 0;
	int nTotalResUsed = 0;
	char szRemoterInfo[256] = { 0 };
	map<string,PSIPRESOURCE>:: iterator iter;
	PSIPRESOURCE pTmp = NULL;

	for(i = 0; i< MAX_SIP_TRUNKS; i++)
	{
		if(g_sip4Call[i].bUsed &&  (g_sip4Call[i].nGroupIndex == nSipGroup)) 
			{
				if (IsIpv6(g_sip4Call[i].szRemoteAddr))
					sprintf(szRemoterInfo,"[%s]:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
				else
					sprintf(szRemoterInfo,"%s:%d",g_sip4Call[i].szRemoteAddr,g_sip4Call[i].nRemotePort);
				if(g_sip4Call[i].bSIPAgent)
					sprintf(szRemoterInfo,"%s",g_sip4Call[i].szSAusername);
				if ((iter = g_mpSipResource.find(szRemoterInfo)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						nTotalResUsed += pTmp->nSipOutResource;
					}
				}
			}
	}
	return nTotalResUsed ;
}
//+++END+++added by gb for DS-40287 实现sip中继组的并发限制
//被叫号码开头存在0或者区号是否将其删除
void AreaCodeSet(char *pCalledId)
{
	char szPrefix[64];
	map<string,string>::iterator iter;
	if(g_nSetAreaCode)
	{
		if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
			|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
			|| !strncmp(pCalledId,"019",3))
		{//手机号码
			if(strlen(pCalledId) > 7)
			{
				memset(szPrefix,0,sizeof(szPrefix));
				strncpy(szPrefix,pCalledId+1,7);
				if((iter = g_mpAreaInfo.find(szPrefix)) != g_mpAreaInfo.end())
				{//如果是本地号码，去掉0
					strcpy(pCalledId,pCalledId+1);
				}
			}
		}
		else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
		{//固话、小灵通区号为3位
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 3)
			{//本地号码去掉区号
				strcpy(pCalledId,pCalledId+3);
			}
		}
		else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
			|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
			||!strncmp(pCalledId,"09",2))
		{//固话、小灵通区号为4位
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 4)
			{//本地号码去掉区号
				strcpy(pCalledId,pCalledId+4);
			}
		}
		else if(!strncmp(pCalledId,"00",2))
		{//针对香港区号
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 5)
			{//本地号码去掉区号
				strcpy(pCalledId,pCalledId+5);
			}
		}
		else
		{
		}
	}
	
	return;
}
//+++START+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码

void fieldCalledAddPrefix(char *pCalledId, int nLen)
{
	char szPrefix[64];
	char szTmpPhone[256]={0};
	map<string,string>::iterator iter;
	BOOL bLocalPhone = false;
	
	if(g_nFiledCalledAddPreFixEnable)
	{
		if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2)
			|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
			|| !strncmp(pCalledId,"19",2))
		{//手机号码
			if(strlen(pCalledId) > 7)
			{
				memset(szPrefix,0,sizeof(szPrefix));
				strncpy(szPrefix,pCalledId,7);
				if((iter = g_mpAreaInfo.find(szPrefix)) != g_mpAreaInfo.end())
				{//是本地号码
					bLocalPhone = true;
				}
				
			}
		}
		else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
		{//固话、小灵通区号为3位
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 3)
			{//是本地号码
				bLocalPhone = true;
			}
		}
		else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
			|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
			||!strncmp(pCalledId,"09",2))
		{//固话、小灵通区号为4位
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 4)
			{//是本地号码
				bLocalPhone = true;
			}
		}
		else if(!strncmp(pCalledId,"00",2))
		{//针对香港区号
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 5)
			{//是本地号码
				bLocalPhone = true;
			}
		}
		else
		{
			bLocalPhone = true;
		}
		if (!bLocalPhone)
		{//外地号码 加前缀 0
			snprintf(szTmpPhone, sizeof(szTmpPhone), "0%s", pCalledId);
			memcpy(pCalledId, szTmpPhone, nLen);
		}
	}
	return;
}


BOOL AreaCodeBlackSet(char *pCalledId)
{
	char szPrefix[64];
	map<string,string>::iterator iter;
	if(g_nSetBlackAreaCode)
	{
		if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
			|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
			|| !strncmp(pCalledId,"019",3))
		{//手机号码
			if(strlen(pCalledId) > 7)
			{
				memset(szPrefix,0,sizeof(szPrefix));
				strncpy(szPrefix,pCalledId+1,7);
				if((iter = g_mpAreaInfo.find(szPrefix)) != g_mpAreaInfo.end())
				{//如果是本地号码，去掉0
					//strcpy(pCalledId,pCalledId+1);
					return FALSE;
				}
			}
		}
		else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
			|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
			|| !strncmp(pCalledId,"19",2))
		{//手机号码开头不带0
			if(strlen(pCalledId) > 7)
			{
				memset(szPrefix,0,sizeof(szPrefix));
				strncpy(szPrefix,pCalledId,7);
				if((iter = g_mpAreaInfo.find(szPrefix)) != g_mpAreaInfo.end())
				{//如果是本地号码，去掉0
					return FALSE;
				}
			}
		}
		else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
		{//固话、小灵通区号为3位
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 3)
			{//本地号码去掉区号
				return FALSE;
			}
		}
		else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
			|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
			||!strncmp(pCalledId,"09",2))
		{//固话、小灵通区号为4位
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 4)
			{//本地号码去掉区号
				return FALSE;
			}
		}
		else if(!strncmp(pCalledId,"00",2))
		{//固话号为5位国际号码
			if(!strncmp(pCalledId,g_szAreaCode,strlen(g_szAreaCode)) && strlen(pCalledId) > 4)
			{//本地号码去掉区号
				return FALSE;
			}
		}
	}
	
	return TRUE;
}
//+++END+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码

//+++START+++added by gb for DS-39720 根据规则禁呼被叫号码
//被叫号码属于哪个运营商 ,如果不需要带出参数pszCustomerStr,调用时 填NULL
int InForbiddenCustomer(char *pCustomer,char *pszCustomerStr)
{
	char szYDstr[25][4] = {"134","135","136","137","138","139","147","150","151","152","157","158","159","172","178","182","183","184","187","188","198"};
	char szLTstr[25][4] = {"130","131","132","145","146","155","156","166","171","175","176","185","186"};
	char szDXstr[25][4] = {"133","149","153","170","173","177","180","181","189","199"};
	int i ;
	int ncustomer = 0;

	//支持0开头的手机号码
	if(pCustomer != NULL && pCustomer[0] == '0')
		pCustomer++;
	for(i=0;i<20;i++)
	{
		if(!strncmp(pCustomer,szYDstr[i],3)) //被叫为移动手机
		{
			if(pszCustomerStr != NULL)
			{
				strncpy(pszCustomerStr,",2,2",4);
			}
			ncustomer = 2;
		}
		else if(!strncmp(pCustomer,szLTstr[i],3))//被叫为联通手机
		{
			if(pszCustomerStr != NULL)
			{
				strncpy(pszCustomerStr,",3,2",4);
			}
			ncustomer = 3;
		}
		else if(!strncmp(pCustomer,szDXstr[i],3))//被叫为电信手机
		{
			if(pszCustomerStr != NULL)
			{
				strncpy(pszCustomerStr,",1,2",4);
			}
			ncustomer = 1;
		}
	}
	return ncustomer;
}
//判断被叫是北方电信，还是南方电信; TRUE为北方电信，FALSE为南方电信
BOOL InForbiddenArea(char* Areacode, int nAreaCodeLen)
{
	BOOL bIsNorth = FALSE;
	
	//北方电信包含的区号: 010,022,024,03--,04--,053-,0543,0546,063-;	其余为南方电信
	if(nAreaCodeLen == 3)
	{
		if((strncmp(Areacode,"010",3)) ==0 ||  (strncmp(Areacode,"022",3)) ==0 || (strncmp(Areacode,"024",3)) ==0)
			bIsNorth = TRUE;
	}
	else if(nAreaCodeLen == 4)
	{
		if((strncmp(Areacode,"03",2)) ==0 ||  (strncmp(Areacode,"04",2)) ==0 || (strncmp(Areacode,"053",3)) ==0 ||  (strncmp(Areacode,"063",3)) ==0
		     || (strncmp(Areacode,"0543",4)) ==0 ||  (strncmp(Areacode,"0546",4)) ==0)
			bIsNorth = TRUE;				
	}
	return bIsNorth;	
}
//判断被叫号码是不是被禁呼
int  InForbiddenCheck(char *szForbiddenInfoStr, int nSipGroup,int nAreaNumLen, char* Areacode, int nType)
{
	int i =0,j=0;
	int temp = -1;
	char oldStr;
	BOOL bIsNorth = FALSE;
	char szForbiddenInfo[15];
	PFORBIDDENCODE pForbiddenInfo = NULL;
	map<string,string>::iterator iter;
	string StrAreaNum;
	char szPerfix[5];
	int iRuleLen = 0;
	int nRuleNum = 0;
	
	int nCustomer = 5;
	int nTelType = 7;
	//如果区号的长度为3，设置偏移量
	if(nAreaNumLen == 3)
	{
		nCustomer = 4;
		nTelType = 6;
	}
	else if(nAreaNumLen == 5)
	{
		nCustomer = 6;
		nTelType = 8;
	}

	if(nType == 0)
	{
		pForbiddenInfo = &(g_SipGroupForbiddenInfo.stForbiddenInfo[nSipGroup]);
		nRuleNum = g_SipGroupForbiddenInfo.nSipGroupForbiddenCunt[nSipGroup];
	}
	else
	{
		pForbiddenInfo = &(g_SipGroupForbiddenInfo.stForbiddenCallerInfo[nSipGroup]);
		nRuleNum = g_SipGroupForbiddenInfo.nSipGroupForbiddenCallerCunt[nSipGroup];
	}

	
	if(pForbiddenInfo->nSipGroup == nSipGroup) //判断被叫是否属于禁呼SIP中继组
	{
		for(i = 0; i< nRuleNum; i++)
		{
			bIsNorth = FALSE;
			strncpy(szForbiddenInfo,szForbiddenInfoStr,15);
			//如果该条规则是0XXX,*,*  len = 9 或者A,*,* len =5
			iRuleLen = strlen(pForbiddenInfo->szForbiddenInfo[i]);
			if(iRuleLen < 5 &&  iRuleLen < 9)
			{
				continue;
			}
			//如果该条规则是单一区号禁呼
			if(pForbiddenInfo->szForbiddenInfo[i][0] == '0')
			{
				temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);// 0XXX,*,*
				if(temp == 0)
					return 1;
				else
				{
					oldStr = szForbiddenInfo[nCustomer];
					szForbiddenInfo[nCustomer] ='0';
					temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//0XXX,0,*
					if(temp == 0)
						return 1;
					else
					{
					 	szForbiddenInfo[nTelType] = '0';
						temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//0XXX,0,0
						if(temp == 0)
							return 1;
						else
						{
							szForbiddenInfo[nCustomer] = oldStr;
							temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//0XXX,*,0
							if(temp == 0)
								return 1;
						}
					}
				}
			}
			else if(pForbiddenInfo->szForbiddenInfo[i][0] == 'A' && pForbiddenInfo->szForbiddenInfo[i][1]== ',')
			{
				//如果该条规则是全部区号禁呼
				memset(szForbiddenInfo, 0, 15);
				
				szForbiddenInfo[0] = 'A';
				strncpy(szForbiddenInfo+1,szForbiddenInfoStr+nAreaNumLen,15-nAreaNumLen);
				temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//A,*,*
				if(temp == 0)
					return 1;
				else
				{
					oldStr = szForbiddenInfo[nCustomer-nAreaNumLen+1];
					szForbiddenInfo[nCustomer-nAreaNumLen+1] ='0';
					temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//A,0,*
					if(temp == 0)
						return 1;
					else
					{
					 	szForbiddenInfo[nTelType-nAreaNumLen+1] ='0';
						temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//A,0,0
						if(temp == 0)
							return 1;
						else
						{
							szForbiddenInfo[nCustomer-nAreaNumLen+1] = oldStr;
							temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//A,*,0
							if(temp == 0)
								return 1;
						}
					}
				}
			}
			else if(pForbiddenInfo->szForbiddenInfo[i][0] == 'N' && pForbiddenInfo->szForbiddenInfo[i][1] == ',')
			{
				//如果该条规则是禁呼北方电信
				bIsNorth = InForbiddenArea(Areacode,nAreaNumLen);				
				if(bIsNorth)
				{
					memset(szForbiddenInfo, 0, 15);
				
					szForbiddenInfo[0] = 'N';
					strncpy(szForbiddenInfo+1,szForbiddenInfoStr+nAreaNumLen,15-nAreaNumLen);
					temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//N,*,*
					if(temp == 0)
						return 1;
					else
					{
						oldStr = szForbiddenInfo[nCustomer-nAreaNumLen+1];
						szForbiddenInfo[nCustomer-nAreaNumLen+1] ='0';
						temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//N,0,*
						if(temp == 0)
							return 1;
						else
						{
						 	szForbiddenInfo[nTelType-nAreaNumLen+1] ='0';
							temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//N,0,0
							if(temp == 0)
								return 1;
							else
							{
								szForbiddenInfo[nCustomer-nAreaNumLen+1] = oldStr;
								temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//N,*,0
								if(temp == 0)
									return 1;
							}
						}
					}
				}
			}
			else if(pForbiddenInfo->szForbiddenInfo[i][0] == 'S' && pForbiddenInfo->szForbiddenInfo[i][1] == ',')
			{
				//如果该条规则是禁呼南方电信
				bIsNorth = InForbiddenArea(Areacode,nAreaNumLen);
				
				if(bIsNorth)
				{
					return 0;
				}
				memset(szForbiddenInfo, 0, 15);
				szForbiddenInfo[0] = 'S';
				strncpy(szForbiddenInfo+1,szForbiddenInfoStr+nAreaNumLen,15-nAreaNumLen);
				temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//S,*,*
				if(temp == 0)
					return 1;
				else
				{
					oldStr = szForbiddenInfo[nCustomer-nAreaNumLen+1];
					szForbiddenInfo[nCustomer-nAreaNumLen+1] ='0';
					temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//S,0,*
					if(temp == 0)
						return 1;
					else
					{
					 	szForbiddenInfo[nTelType-nAreaNumLen+1] ='0';
						temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//S,0,0
						if(temp == 0)
							return 1;
						else
						{
							szForbiddenInfo[nCustomer-nAreaNumLen+1] = oldStr;
							temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//S,*,0
							if(temp == 0)
								return 1;
						}
					}					
				}
			}
			else
			{
				if(pForbiddenInfo->szForbiddenInfo[i] == "" )
				{
					return 0;
				}
				//如果该条规则是省份禁呼
				memset(szForbiddenInfo, 0, 15);
				memset(szPerfix, 0, 5);
				strncpy(szPerfix,Areacode,nAreaNumLen);
				
				iter = g_mpProvinceAreacode.find(szPerfix);
				if(iter == g_mpProvinceAreacode.end())
				{
					return 0;
				}
				memset(szPerfix, 0, 5);
				StrAreaNum = iter->second;
				strncpy(szPerfix,StrAreaNum.c_str(),2); 
				strncpy(szForbiddenInfo,szPerfix,2);
				strncpy(szForbiddenInfo+2,szForbiddenInfoStr+nAreaNumLen,15-nAreaNumLen);
				temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//XZ,*,*
				if(temp == 0)
					return 1;
				else
				{
					oldStr = szForbiddenInfo[nCustomer-nAreaNumLen+2];
					szForbiddenInfo[nCustomer-nAreaNumLen+2] ='0';
					temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//XZ,0,*
					if(temp == 0)
						return 1;
					else
					{
					 	szForbiddenInfo[nTelType-nAreaNumLen+2] ='0';
						temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//A,0,0
						if(temp == 0)
							return 1;
						else
						{
							szForbiddenInfo[nCustomer-nAreaNumLen+2] = oldStr;
							temp = strncmp(szForbiddenInfo,pForbiddenInfo->szForbiddenInfo[i],15);//A,*,0
							if(temp == 0)
								return 1;
						}
					}
				}
			}
		}
	}
	return 0;
}


/**
 * szLimitAreaCode : 主被叫号码 --- 区号 运营商 号码类型
 * szAreaCode      : 主被叫号码 --- 区号   
 * szCustomerStr   : 主被叫号码 --- 运营商 号码类型'
 * nCustomer       : 主被叫号码 --- 运营商 1---电信  2---移动  3---联通
 * nPhoneOrTel     : 主被叫号码 --- 手机(2) or 固话(1)
 * BoolIsNorth     : 主被叫号码 --- 南方电信(false) or 北方电信(true)
 * 
 * return TRUE FALSE
 *
 **/
BOOL SubOriginCallerBlackSet(char *szLimitAreaCode, char *szAreaCode, char *szCustomerStr, int nCustomer, int nPhoneOrTel, BOOL BoolIsNorth)
{
	int i;
	char szPerfix[64]         = {0};
	char szLimitData[64][MAX_DATA_LEN];
	char szLimitCpyBuf[MAX_DATA_LEN] = {0};
	string StrAreaNum;
	map<string,string>::iterator iter;

	for (i = 0; i < g_nLimitAreaCodeCount; i++)
	{	
		memset(szLimitCpyBuf, 0, sizeof(szLimitCpyBuf));
		strncpy(szLimitCpyBuf, g_szLimitAreaCodeArray[i], sizeof(szLimitCpyBuf));

		if(szLimitCpyBuf[0] == '0')     //单一区号
		{
			memset(szLimitData, 0, sizeof(szLimitData));
			Mystrtok(szLimitCpyBuf, szLimitData);

			if (!strcmp(szLimitData[0], szAreaCode))     //判断区号是否相同
			{
				//判断运营商
				if (atoi(szLimitData[1]) == 0 && atoi(szLimitData[2]) == 0)
					return FALSE;
				if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == nPhoneOrTel)
					return FALSE;
				if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2])== 0)
					return FALSE;
				if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2]) == nPhoneOrTel)
					return FALSE;
			}
		}
		else if (szLimitCpyBuf[0] == 'A' && szLimitCpyBuf[1] == ',')    //全部区号
		{

			memset(szLimitData, 0, sizeof(szLimitData));	
			Mystrtok(szLimitCpyBuf, szLimitData);
			//判断运营商
			if (atoi(szLimitData[1]) == 0 && atoi(szLimitData[2]) == 0)
				return FALSE;
			if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == nPhoneOrTel)
				return FALSE;
			if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2])== 0)
				return FALSE;
			if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2]) == nPhoneOrTel)
				return FALSE;
		}
		else if (szLimitCpyBuf[0] == 'N' && szLimitCpyBuf[1] == ',')    //北方电信
		{
			if (BoolIsNorth == TRUE)     //北方电信
			{
				memset(szLimitData, 0, sizeof(szLimitData));	
				Mystrtok(szLimitCpyBuf, szLimitData);

				if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == 0)
					return FALSE;
				if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == nPhoneOrTel)
					return FALSE;				
				if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2])== 0)
					return FALSE;
				if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2]) == nPhoneOrTel)
					return FALSE;

			}
		}
		else if (szLimitCpyBuf[0] == 'S' && szLimitCpyBuf[1] == ',')    //南方电信
		{
			if (BoolIsNorth == FALSE)
			{
				memset(szLimitData, 0, sizeof(szLimitData));	
				Mystrtok(szLimitCpyBuf, szLimitData);

				if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == 0)
					return FALSE;
				if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == nPhoneOrTel)
					return FALSE;				
				if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2])== 0)
					return FALSE;
				if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2]) == nPhoneOrTel)
					return FALSE;
			}
		}
		else     //省份
		{
			iter = g_mpProvinceAreacode.find(szAreaCode);
			if (iter != g_mpProvinceAreacode.end())
			{
				StrAreaNum = iter->second;
				memset(szPerfix, 0, sizeof(szPerfix));
				strncpy(szPerfix,StrAreaNum.c_str(),2);

				if (!strncmp(szLimitCpyBuf, szPerfix, 2))  //省份是否匹配
				{
					memset(szLimitData, 0, sizeof(szLimitData));	
					Mystrtok(szLimitCpyBuf, szLimitData);

					if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == 0)
						return FALSE;
					if (atoi(szLimitData[1])== 0 && atoi(szLimitData[2]) == nPhoneOrTel)
						return FALSE;				
					if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2])== 0)
						return FALSE;
					if (atoi(szLimitData[1]) == nCustomer && atoi(szLimitData[2]) == nPhoneOrTel)
						return FALSE;
				}
			}
		}
	}

	return TRUE;
}

/*++start++ add by fangbo for DS-51197, 2017-01-04 */
/**
 * 主被叫号码是否带原被叫号码或改发号码 
 * pCalledId  :   主被叫号码
 *
 * return TRUE FALSE
 **/
BOOL OriginCallerBlackSet(char *pCalledId)
{
	char szCustomer[64]       = {0};
	char szCustomerStr[10]    = {0};
	char szAreaCode[64]       = {0};
	char szLimitAreaCode[256] = {0};
	int nAreaNumLen           = 0;
	BOOL BoolIsNorth          = FALSE;
	BOOL bRet                 = TRUE;
	int nPhoneOrTel           = 0;       //2---phone, 1---tel
	int ncustomer             = 0;       //运营商 1---电信  2---移动  3---联通

	if (g_nSetBlackAllAreaCode)
	{
		//获取号码的区号
		GetAreaCode(pCalledId, szAreaCode);

		if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
			|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
			|| !strncmp(pCalledId,"019",3))
		{//手机号码开头带0
			strncpy(szCustomer, pCalledId+1, 3);
			//号码属于哪个运营商   主被叫号码都可以调用这个函数判断
			ncustomer = InForbiddenCustomer(szCustomer, szCustomerStr);
			nPhoneOrTel = 2;
		}
		else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
			|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
			|| !strncmp(pCalledId,"19",2))
		{//手机号码开头不带0	
			strncpy(szCustomer, pCalledId, 3);
			//号码属于哪个运营商 主被叫号码都可以调用这个函数判断
			ncustomer = InForbiddenCustomer(szCustomer, szCustomerStr);
			nPhoneOrTel = 2;

		}
		else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
		{//固话、小灵通区号为3位
			strncpy(szCustomerStr,",1,1",5);
			ncustomer = 1;
			nPhoneOrTel = 1;

		}
		else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
				|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
				||!strncmp(pCalledId,"09",2))
		{//固话、小灵通区号为4位
			strncpy(szCustomerStr,",1,1",5);

			ncustomer = 1;
			nPhoneOrTel = 1;

		}	
		else if(!strncmp(pCalledId,"00",2))
		{//固话号为5位国际号码
			strncpy(szCustomerStr,",1,1",5);
			ncustomer = 1;
			nPhoneOrTel = 1;
		}

		if (strcmp(szAreaCode, "/") != 0)     //区号非 '/', 表示是正常的主被叫号码
		{
			sprintf(szLimitAreaCode, "%s%s", szAreaCode, szCustomerStr);
			nAreaNumLen = strlen(szAreaCode);

			//判断是北方电信还是南方电信
			BoolIsNorth = InForbiddenArea(szAreaCode, nAreaNumLen);
			bRet = SubOriginCallerBlackSet(szLimitAreaCode, szAreaCode, szCustomerStr, ncustomer, nPhoneOrTel, BoolIsNorth);
		}
	}

	return bRet;
}
/*++end++ add by fangbo for DS-51197, 2017-01-04 */


int InForbiddenSipGroup(char *pCalledId,int nSipGroup, int nType)
{
	char szPrefix[64];
	char szCustomer[64];
	char szForbiddenInfoStr[15];
	char szCustomerStr[10];
	int nCustomer = -1;
	int nAreaNumLen = 0;
	int nIsFlag = 0;
	string StrAreaNum;
	char *pszForbiddenInfoStr = szForbiddenInfoStr;
	map<string,string>::iterator iter;

	if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
		|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
		|| !strncmp(pCalledId,"019",3))
	{//手机号码开头带0
		if(strlen(pCalledId) == 12)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			memset(szForbiddenInfoStr,0,15);
			memset(szCustomerStr,0,8);
			strncpy(szCustomer,pCalledId+1,3);
			InForbiddenCustomer(szCustomer, szCustomerStr);
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId+1,7); 
			iter = g_mpSipGroupForbiddenInfo.find(szPrefix);
			if(iter != g_mpSipGroupForbiddenInfo.end())
			{
				StrAreaNum = iter->second;
				nAreaNumLen = StrAreaNum.length();
				if(nAreaNumLen !=0 && nAreaNumLen <=5)
				{
					strncpy(pszForbiddenInfoStr,StrAreaNum.c_str(),nAreaNumLen); 
				}
				strncpy((pszForbiddenInfoStr+nAreaNumLen-1),szCustomerStr,8);	
				if(nAreaNumLen == 4 || nAreaNumLen == 5 || nAreaNumLen == 6)
				{
					nIsFlag = InForbiddenCheck(szForbiddenInfoStr, nSipGroup,nAreaNumLen-1,(char *)(StrAreaNum.c_str()),nType);
					if( nIsFlag == 1)
					{
						LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
					}
				}
			}
		}
	}
	else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
		|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
		|| !strncmp(pCalledId,"19",2))
	{//手机号码开头不带0
		if(strlen(pCalledId) == 11)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			memset(szForbiddenInfoStr,0,15);
			memset(szCustomerStr,0,8);
			strncpy(szCustomer,pCalledId,3);
			InForbiddenCustomer(szCustomer, szCustomerStr);
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId,7);
			iter = g_mpSipGroupForbiddenInfo.find(szPrefix);
			if(iter != g_mpSipGroupForbiddenInfo.end())
			{
				StrAreaNum = iter->second;
				nAreaNumLen = StrAreaNum.length();
				if(nAreaNumLen !=0 && nAreaNumLen <=5)
				{
					strncpy(pszForbiddenInfoStr,StrAreaNum.c_str(),nAreaNumLen);
				}
				strncpy((pszForbiddenInfoStr+nAreaNumLen-1),szCustomerStr,8);	
				nIsFlag = InForbiddenCheck(szForbiddenInfoStr, nSipGroup,nAreaNumLen-1, (char*)(StrAreaNum.c_str()),nType);
				if( nIsFlag == 1)
				{
					LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
				}
			}
		}
	}
	else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
	{//固话、小灵通区号为3位
		if(strlen(pCalledId) > 3)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			memset(szForbiddenInfoStr,0,15);
			strncpy(szPrefix,pCalledId,3);
			strncpy(pszForbiddenInfoStr,pCalledId,3);
			strncpy(szCustomerStr,",1,1",5);
			strncpy(pszForbiddenInfoStr+3,szCustomerStr,8);
			nIsFlag = InForbiddenCheck(szForbiddenInfoStr, nSipGroup,3,szPrefix,nType);
			if( nIsFlag == 1)
			{
				LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
			}
		}
	}
	else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
		|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
		||!strncmp(pCalledId,"09",2))
	{//固话、小灵通区号为4位
		if(strlen(pCalledId) > 4)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			memset(szForbiddenInfoStr,0,15);
			strncpy(szPrefix,pCalledId,4);
			strncpy(pszForbiddenInfoStr,pCalledId,4);
			strncpy(szCustomerStr,",1,1",5);
			strncpy(pszForbiddenInfoStr+4,szCustomerStr,8);
			nIsFlag = InForbiddenCheck(szForbiddenInfoStr, nSipGroup,4,szPrefix,nType);
			if( nIsFlag == 1)
			{
				LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
			}
		}
	}
	else if(!strncmp(pCalledId,"00",2) )
	{
		if(strlen(pCalledId) > 5)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			memset(szForbiddenInfoStr,0,15);
			strncpy(szPrefix,pCalledId,5);
			strncpy(pszForbiddenInfoStr,pCalledId,5);
			strncpy(szCustomerStr,",1,1",5);
			strncpy(pszForbiddenInfoStr+5,szCustomerStr,8);
			nIsFlag = InForbiddenCheck(szForbiddenInfoStr, nSipGroup,5,szPrefix,nType);
			if( nIsFlag == 1)
			{
				LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
			}
		}
	}
	return nIsFlag;
}
//+++END+++added by gb for DS-39720 根据规则禁呼被叫号码

//+++STRAT+++  added by gb for DS-41130 增加限时
int InForbiddenTime(char *pCalledId, char *pszForbiddenCode, int *pnCustomer)
{
	char szPrefix[64];
	int nAreaNumLen = 0;
	string StrAreaNum;
	map<string,string>::iterator iter;
	
	if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
		|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
		|| !strncmp(pCalledId,"019",3))
	{//手机号码开头带0
		if(strlen(pCalledId) > 8)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId+1,3); 
			*pnCustomer = InForbiddenCustomer(szPrefix,NULL);
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId+1,7); 
			iter = g_mpSipGroupForbiddenInfo.find(szPrefix);
			if(iter != g_mpSipGroupForbiddenInfo.end())
			{
				StrAreaNum = iter->second;
				nAreaNumLen = StrAreaNum.length();
				if(nAreaNumLen !=0 && nAreaNumLen <=6)
				{
					strncpy(pszForbiddenCode,StrAreaNum.c_str(),nAreaNumLen-1); 
				}
				return 1;
			}
		}
	}
	else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
		|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
		|| !strncmp(pCalledId,"19",2))
	{//手机号码开头不带0
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId,3); 
			*pnCustomer = InForbiddenCustomer(szPrefix,NULL);
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId,7);
			iter = g_mpSipGroupForbiddenInfo.find(szPrefix);
			if(iter != g_mpSipGroupForbiddenInfo.end())
			{
				StrAreaNum = iter->second;
				nAreaNumLen = StrAreaNum.length();
				if(nAreaNumLen !=0 && nAreaNumLen <=6)
				{
					strncpy(pszForbiddenCode,StrAreaNum.c_str(),nAreaNumLen-1);
				}			
				return 1;
			}
	}
	else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
	{//固话、小灵通区号为3位
		if(strlen(pCalledId) > 3)
		{
			*pnCustomer = 1;
			strncpy(pszForbiddenCode,pCalledId,3);
		}
		return 1;
	}
	else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
		|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
		||!strncmp(pCalledId,"09",2))
	{//固话、小灵通区号为4位
		if(strlen(pCalledId) > 4)
		{
			*pnCustomer = 1;
			strncpy(pszForbiddenCode,pCalledId,4);
		}
		return 1;
	}
	else if(!strncmp(pCalledId,"00",2) )
	{
		if(strlen(pCalledId) > 5)
		{
			*pnCustomer = 1;
			strncpy(pszForbiddenCode,pCalledId,5);
		}
		return 1;
	}
	return 0;
}
//+++END+++  added by gb for DS-341130 增加限时

void GetAreaCode(char *pCalledId, char *pAreaCode)
{
	char szPrefix[64];
	int nAreaNumLen = 0;
	string StrAreaNum;
	map<string,string>::iterator iter;
	if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
		|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
		|| !strncmp(pCalledId,"019",3))
	{//手机号码
		if(strlen(pCalledId) > 7)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId+1,7);
			iter = g_mpCallAreaInfo.find(szPrefix);
			if( iter  != g_mpCallAreaInfo.end())
			{
				StrAreaNum = iter->second;
				nAreaNumLen = StrAreaNum.length();
				if( nAreaNumLen != 0 && nAreaNumLen < PHONE_NO_LENGTH-1)
				{
				     strncpy(pAreaCode, StrAreaNum.c_str(), nAreaNumLen);
				     if(pAreaCode[nAreaNumLen-1] == '\r')
					 	pAreaCode[nAreaNumLen-1] = '\0';
					 return;
				}
			}
		}
	}
	else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
		|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
		|| !strncmp(pCalledId,"19",2))
	{//手机号码
		if(strlen(pCalledId) > 7)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId,7);
			iter = g_mpCallAreaInfo.find(szPrefix);
			if( iter  != g_mpCallAreaInfo.end())
			{
				StrAreaNum = iter->second;
				nAreaNumLen = StrAreaNum.length();
				if( nAreaNumLen != 0 && nAreaNumLen < PHONE_NO_LENGTH-1)
				{
				     strncpy(pAreaCode, StrAreaNum.c_str(), nAreaNumLen);
				     if(pAreaCode[nAreaNumLen-1] == '\r')
					 	pAreaCode[nAreaNumLen-1] = '\0';
					 return;
				}
			}
		}
	}
	else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
	{//固话、小灵通区号为3位
		if(strlen(pCalledId) > 3)
		{
			strncpy(pAreaCode,pCalledId,3);
			return;
		}
	}
	else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
		|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
		||!strncmp(pCalledId,"09",2))
	{//固话、小灵通区号为4位
		if(strlen(pCalledId) > 4)
		{
			strncpy(pAreaCode,pCalledId,4);
			return;
		}
	}

	strcpy(pAreaCode,"/");
	
	return;
}

//start add by fangbo for DS-46046, 2016-05-16
void AreaCodeWithoutZero(char *str, char *pAreacodebuf, int areaNumLen)
{
	if (str[0] == '0')
		strncpy(pAreacodebuf, str+1, areaNumLen);
	else 
		strncpy(pAreacodebuf, str, areaNumLen);
}
//end add by fangbo for DS-46046, 2016-05-16


/**
 * add by fangbo for DS-49079, 2016-10-09
 * 呼叫本地号码时被叫号码前添加本地区号
 * pCallerId  主叫号码
 * pCalledId  被叫号码
**/
int LocalCalledAddAreaCode(char *pCallerId, char *pCalledId)
{
	char szPrefix[64] = {0};
	char szTempCallId[PHONE_NO_LENGTH] = {0};   
	char szLocalAreaCode[PHONE_AREACODE_LENGTH] = {0};    //本地区号 主叫号码的区号
	int nAreaNumLen = 0;
	string StrAreaNum;

	map<string,string>::iterator iter;
	int nCallerIdLen = strlen(pCallerId);    //主叫号码的长度
	memset(szPrefix,0,sizeof(szPrefix));

	/**** 主叫号码处理 主要是获取到主叫号码的区号 ****/
	if (nCallerIdLen == 11 && (!strncmp(pCallerId,"010",3) || !strncmp(pCallerId,"02",2)))
	{//固话、小灵通区号为3位
		strncpy(szLocalAreaCode, pCallerId, 3);
	}
	else if (nCallerIdLen == 12 && 
		(!strncmp(pCallerId,"03",2) || !strncmp(pCallerId,"04",2) || !strncmp(pCallerId,"05",2)
			|| !strncmp(pCallerId,"06",2) || !strncmp(pCallerId,"07",2) || !strncmp(pCallerId,"08",2)
			||!strncmp(pCallerId,"09",2)))
	{//固话、小灵通区号为4位
		strncpy(szLocalAreaCode, pCallerId, 4);
	}
	else if (nCallerIdLen == 11 && 
		(!strncmp(pCallerId,"13",2) || !strncmp(pCallerId,"14",2) || !strncmp(pCallerId,"15",2) 
		|| !strncmp(pCallerId,"16",2) || !strncmp(pCallerId,"17",2) || !strncmp(pCallerId,"18",2)
		|| !strncmp(pCallerId,"19",2)))
	{//手机号码开头不带0
		strncpy(szPrefix, pCallerId, 7);	
		iter = g_mpCallAreaInfo.find(szPrefix);
		if(iter  != g_mpCallAreaInfo.end())
		{//在禁呼区号范围内
			StrAreaNum = iter->second;
			nAreaNumLen  = StrAreaNum.length();
			strncpy(szLocalAreaCode, StrAreaNum.c_str(), nAreaNumLen-1);
		}
	}
	else 
		return -1;

	int LocalAreaCodeLen = strlen(szLocalAreaCode);    //本地区号的长度
	/**** 被叫号码处理 ****/
	memset(szPrefix,0,sizeof(szPrefix));
	map<string,string>::iterator iterCalled;
	int nCalledIdLen = strlen(pCalledId);    //被叫号码的长度
	
	if (nCalledIdLen == 8)
	{//被叫号码为8位的座机固话号码
		strncpy(szTempCallId, szLocalAreaCode, LocalAreaCodeLen);
		strncpy(szTempCallId + LocalAreaCodeLen, pCalledId, nCalledIdLen);
		
		memset(pCalledId, 0, PHONE_NO_LENGTH);
		strncpy(pCalledId, szTempCallId, strlen(szTempCallId));
	}
	else if (nCalledIdLen == 12 && 
		(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
		|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
		|| !strncmp(pCalledId,"019",3)))
	{//被叫号码是带0的手机号码
		/** 首先要判断被叫号码是不是本地的号码 **/
		strncpy(szPrefix, pCalledId+1, 7);
		iterCalled = g_mpCallAreaInfo.find(szPrefix);
		if (iterCalled != g_mpCallAreaInfo.end())
		{
			StrAreaNum = iterCalled->second;
			if (!strncmp(szLocalAreaCode, StrAreaNum.c_str(), LocalAreaCodeLen))	 //被叫号码是本地号码
			{
				strncpy(szTempCallId, szLocalAreaCode, LocalAreaCodeLen);
				strncpy(szTempCallId + LocalAreaCodeLen, pCalledId+1, nCalledIdLen-1);//去0加区号
	
				memset(pCalledId, 0, PHONE_NO_LENGTH);
				strncpy(pCalledId, szTempCallId, strlen(szTempCallId));
			}
		}
	}
	else if (nCalledIdLen == 11 && 
		(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
		|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
		|| !strncmp(pCalledId,"19",2)))
	{
		strncpy(szPrefix, pCalledId, 7);
		iterCalled = g_mpCallAreaInfo.find(szPrefix);
		if (iterCalled != g_mpCallAreaInfo.end())
		{
			StrAreaNum = iterCalled->second;
			if (!strncmp(szLocalAreaCode, StrAreaNum.c_str(), LocalAreaCodeLen))	//被叫号码是本地号码
			{
				strncpy(szTempCallId, szLocalAreaCode, LocalAreaCodeLen);
				strncpy(szTempCallId +LocalAreaCodeLen, pCalledId, nCalledIdLen);
			
				memset(pCalledId, 0, PHONE_NO_LENGTH);
				strncpy(pCalledId, szTempCallId, strlen(szTempCallId));
			}
		}
	}
	
	return 0;
}

int InAddCallAreaNumber(char *pCalledId, int dirflag)
{
	char szPrefix[64];
	char szTempCalledId[PHONE_NO_LENGTH];
	char areacodebuf[PHONE_NO_LENGTH] = {0};
	char psbuf[PHONE_NO_LENGTH] = {0};
	int nCalledStrLen = 0;
	int nAreaNumLen = 0, nchAreaNumLen = 0;
	string StrAreaNum;
	string StrAreaNum1;
	map<string,string>::iterator iter;
	memset(szTempCalledId, 0, PHONE_NO_LENGTH);

	if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
		|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
		|| !strncmp(pCalledId,"019",3))
	{//手机号码开头带0
		if(strlen(pCalledId) > 8)
		{
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId+1,7);
			iter = g_mpCallAreaInfo.find(szPrefix);
			if(iter  != g_mpCallAreaInfo.end())
			{//在禁呼区号范围内
				StrAreaNum = iter->second;
				nAreaNumLen  = StrAreaNum.length();
				nCalledStrLen = strlen(pCalledId);
				if( nAreaNumLen != 0 && nAreaNumLen < PHONE_NO_LENGTH-1)
				{
					strncpy(psbuf, StrAreaNum.c_str(), nAreaNumLen);
					if (g_AreaCodeWith0 && dirflag == DIR_CALLER)    //PSTN->IP主叫
						AreaCodeWithoutZero(psbuf, areacodebuf, nAreaNumLen);    //去0区号处理  fangbo	
					else
						strncpy(areacodebuf, psbuf, nAreaNumLen);
					nchAreaNumLen = strlen(areacodebuf);

					strncpy(szTempCalledId, areacodebuf, nchAreaNumLen);
					strncpy(szTempCalledId +(nchAreaNumLen-1), pCalledId+1, nCalledStrLen-1);
					memset(pCalledId,0,PHONE_NO_LENGTH);
					strncpy(pCalledId, szTempCalledId, (nCalledStrLen+nchAreaNumLen-1));  
				}
				return 1;
			}
		}
	}
	else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
		|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
		|| !strncmp(pCalledId,"19",2))
	{//手机号码开头不带0
		memset(szPrefix,0,sizeof(szPrefix));
		strncpy(szPrefix,pCalledId,7);	
		iter = g_mpCallAreaInfo.find(szPrefix);
		if( iter  != g_mpCallAreaInfo.end())
		{//在禁呼区号范围内
			StrAreaNum = iter->second;
			nAreaNumLen = StrAreaNum.length();
			nCalledStrLen = strlen(pCalledId);
			if( nAreaNumLen != 0 && nAreaNumLen < PHONE_NO_LENGTH-1)
			{
				strncpy(psbuf, StrAreaNum.c_str(), nAreaNumLen);
				if (g_AreaCodeWith0 && dirflag == DIR_CALLER)    //PSTN->IP主叫
					AreaCodeWithoutZero(psbuf, areacodebuf, nAreaNumLen);    //去0区号处理  fangbo	
				else
					strncpy(areacodebuf, psbuf, nAreaNumLen);
				nchAreaNumLen = strlen(areacodebuf);

				strncpy(szTempCalledId, areacodebuf, nchAreaNumLen);
				strncpy(szTempCalledId +(nchAreaNumLen-1), pCalledId, nCalledStrLen);
				memset(pCalledId,0,PHONE_NO_LENGTH);
				strncpy(pCalledId, szTempCalledId, (nCalledStrLen+nchAreaNumLen-1));
			}
			return 1;
	    }
    }
	
	return 0;
}

int InForbiddenArea(char *pCalledId)
{
	char szPrefix[64];
	map<string,string>::iterator iter;
	if(g_ForbiddenInfo.nEnableForbidden)
	{
		if(!strncmp(pCalledId,"013",3) || !strncmp(pCalledId,"014",3) || !strncmp(pCalledId,"015",3)
			|| !strncmp(pCalledId,"016",3) || !strncmp(pCalledId,"017",3) || !strncmp(pCalledId,"018",3) 
			|| !strncmp(pCalledId,"019",3))
		{//手机号码开头带0
			if(strlen(pCalledId) > 8)
			{
				memset(szPrefix,0,sizeof(szPrefix));
				strncpy(szPrefix,pCalledId+1,7);
				if((iter = g_mpForbidAreaInfo.find(szPrefix)) != g_mpForbidAreaInfo.end())
				{//在禁呼区号范围内
					LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
					return 1;
				}
			}
		}
		else if(!strncmp(pCalledId,"13",2) || !strncmp(pCalledId,"14",2) || !strncmp(pCalledId,"15",2) 
			|| !strncmp(pCalledId,"16",2) || !strncmp(pCalledId,"17",2) || !strncmp(pCalledId,"18",2)
			|| !strncmp(pCalledId,"19",2))
		{//手机号码开头不带0
			memset(szPrefix,0,sizeof(szPrefix));
			strncpy(szPrefix,pCalledId,7);
			if((iter = g_mpForbidAreaInfo.find(szPrefix)) != g_mpForbidAreaInfo.end())
			{//在禁呼区号范围内
				LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
				return 1;
			}
		}
		else if(!strncmp(pCalledId,"010",3) || !strncmp(pCalledId,"02",2))
		{//固话、小灵通区号为3位
			for(int i=0; i<g_ForbiddenInfo.nCount; i++)
			{
				if(!strncmp(pCalledId,g_ForbiddenInfo.szAreaCode[i],strlen(g_ForbiddenInfo.szAreaCode[i])) 
					&& strlen(pCalledId) > 3)
				{//在禁呼区号范围内
					LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
					return 1;
				}
			}
		}
		else if(!strncmp(pCalledId,"03",2) || !strncmp(pCalledId,"04",2) || !strncmp(pCalledId,"05",2)
			|| !strncmp(pCalledId,"06",2) || !strncmp(pCalledId,"07",2) || !strncmp(pCalledId,"08",2)
			||!strncmp(pCalledId,"09",2))
		{//固话、小灵通区号为4位
			for(int i=0; i<g_ForbiddenInfo.nCount; i++)
			{
				if(!strncmp(pCalledId,g_ForbiddenInfo.szAreaCode[i],strlen(g_ForbiddenInfo.szAreaCode[i])) 
					&& strlen(pCalledId) > 4)
				{//在禁呼区号范围内
					LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
					return 1;
				}
			}
		}
		else if(!strncmp(pCalledId,"00",2))
		{//固话号为5位国际号码
			for(int i=0; i<g_ForbiddenInfo.nCount; i++)
			{
				if(!strncmp(pCalledId,g_ForbiddenInfo.szAreaCode[i],strlen(g_ForbiddenInfo.szAreaCode[i])) 
					&& strlen(pCalledId) > 5)
				{//在禁呼区号范围内
					LogWrite(LOG_INFO,"in forbidden area at line %d",__LINE__);
					return 1;
				}
			}
		}
	}
	return 0;
}
void TranslateFinishReason(int nFiniReason, char* pszStr, int nLanguage)
{
	if(nLanguage == 1)
	{	
		 switch(nFiniReason) 
		 {
			case CNT_Busy:   wsprintf(pszStr,"用户忙"); break;
			case CNT_NoAnswer:   wsprintf(pszStr,"无应答"); break;
			case CNT_RouteFailed:   wsprintf(pszStr,"路由失败"); break;
			case CNT_NoResource: 
			/*++start++ add by fangbo for OS-12406, 2018-07-18 */
			#if defined(SBC200) ||defined(SBC60)
				if (g_nSBCMaxChNum == 0)
				{
					wsprintf(pszStr,"未授权, 或者最大授权路数为0, 无空闲资源"); 	
				}
				else
			#endif  /*++end++ add by fangbo for OS-12406, 2018-07-18 */
				{
					wsprintf(pszStr,"无空闲资源"); 
				}
				break;
			case CNT_DialFailed: 	wsprintf(pszStr,"呼叫失败"); break;
			case CNT_RelCall:   wsprintf(pszStr,"主叫取消"); break;
			case CNT_Reject:   wsprintf(pszStr,"呼叫拒绝"); break;
			case CNT_Normal:   wsprintf(pszStr,"正常未指定"); break;
			case CNT_EmpNum:   wsprintf(pszStr,"空号"); break;
			case CNT_NorStit:   wsprintf(pszStr,"正常拆线"); break;
			case CNT_ShaiHao:   wsprintf(pszStr,"筛号结束"); break;
			default:  wsprintf(pszStr,"其他"); break;
		   }
	}
	else if(nLanguage == 0)
	{
		 switch(nFiniReason) 
		 {
			case CNT_Busy:   wsprintf(pszStr,"User busy"); break;
			case CNT_NoAnswer:   wsprintf(pszStr,"No answer from user"); break;
			case CNT_RouteFailed:   wsprintf(pszStr,"Route failed"); break;
			case CNT_NoResource:   
			/*++start++ add by fangbo for OS-12406, 2018-07-18 */
			#if defined(SBC200) ||defined(SBC60)
				if (g_nSBCMaxChNum == 0)
				{
					wsprintf(pszStr,"No Authorized, or the authorization numbers is 0, Resource unavailable"); 	
				}
				else
			#endif  /*++end++ add by fangbo for OS-12406, 2018-07-18 */
				{
					wsprintf(pszStr,"Resource unavailable"); 
				}
				break;
			case CNT_DialFailed: 	wsprintf(pszStr,"Call failed"); break;
			case CNT_RelCall:   wsprintf(pszStr,"Cancelled by calling party"); break;
			case CNT_Reject:   wsprintf(pszStr,"Call rejected"); break;
			case CNT_Normal:   wsprintf(pszStr,"Normal unspecified"); break;
			case CNT_EmpNum:   wsprintf(pszStr,"Unallocated number"); break;
			case CNT_NorStit:   wsprintf(pszStr,"Normal call clearing"); break;
			default:  wsprintf(pszStr,"Others"); break;
		 }
	}
 	return ;
}

//记录筛号信息 只有光口(MO) 和 电口才会去执行
#if !defined(SBO2000_MO) && !defined(SBO2000_FR) && !defined(SR500) 
void RecordCallInfoSh(PGWCH pgwCh, BOOL bShaihaoRes)
{
	struct tm *ptm = NULL;
	struct tm* newptm = NULL;
	struct timeval valtime;
	char szStartTime[128] = "";
	char szEndTime[128] = "";
	char msg[1024] = "";
	PGWCH pgwBindCh = NULL;
	static FILE *fp = NULL;
	char szShLogPath[256] = "/var/log";
	struct stat fsstat;
	static char fname_pre[256];
    static char fname_next[256];
	pgwBindCh = GetGwCh(pgwCh->nBindCh);
	if (pgwBindCh == NULL)
	{
		return;
	}
	//转换开始筛号时间
	ptm = localtime(&pgwCh->stShStartTime.tv_sec);
	snprintf(szStartTime,sizeof(szStartTime)-1,"%04d-%02d-%02d %02d:%02d:%02d",
			ptm->tm_year + 1900,
			ptm->tm_mon + 1,
			ptm->tm_mday,
			ptm->tm_hour,
			ptm->tm_min,
			ptm->tm_sec
			);

	//mod by fangbo for DS-61713, 2018-06-04
	if (bShaihaoRes)   //true  表示正常的筛号结束
	{
		//转换结束筛号时间
		ptm = localtime(&pgwCh->stShEndTime.tv_sec);
	}
	else    //筛号中断  时间就取当前的系统时间好了
	{
		struct timeval stSysTime;
		gettimeofday(&stSysTime, NULL);

		ptm = localtime(&stSysTime.tv_sec);
	}

	snprintf(szEndTime,sizeof(szEndTime)-1,"%04d-%02d-%02d %02d:%02d:%02d",
		ptm->tm_year + 1900,
		ptm->tm_mon + 1,
		ptm->tm_mday,
		ptm->tm_hour,
		ptm->tm_min,
		ptm->tm_sec
		);

	if(g_nLanguage == 0)
	{
		
		sprintf(msg,"call start at:%s,callerID:%s, calledID:%s,IPCH:%d,result:%s,sip num:%d,call end at:%s",
				szStartTime,pgwCh->szCallerId,pgwCh->szCalledId,pgwCh->nBindCh,pgwCh->szResult,pgwBindCh->nHangupRzn,szEndTime);
	}
	else //chinese
	{
		sprintf(msg,"起始时间:%s,主叫号码:%s,被叫号码:%s,IPCH:%d,结果:%s,sip原因值:%d,结束时间:%s",
				szStartTime,pgwCh->szCallerId,pgwCh->szCalledId,pgwCh->nBindCh, pgwCh->szResult,pgwBindCh->nHangupRzn,szEndTime);	
	}
	
	pgwCh->bIsRecordszResult = true;
	
	if (fp == NULL)
	{
		if (stat(szShLogPath, &fsstat))
		{
			mkdir(szShLogPath, 00644);
		}

		sprintf(g_szRecordShFilePath, "%s/shcallinfo.0.log",szShLogPath);
		if ((fp = fopen(g_szRecordShFilePath, "a+")) == NULL)
		{
			syslog(LOG_ERR, "fopen(%s)=%s", g_szRecordShFilePath, strerror(errno));
			return ;
		}
	}
	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp,0,sizeof(sztmp));
		gettimeofday(&valtime, NULL);
		newptm = localtime(&valtime.tv_sec);
		snprintf(sztmp,sizeof(sztmp),"\n%04d-%02d-%02d %02d:%02d:%02d:%03d=>%s",
				newptm->tm_year + 1900,
				newptm->tm_mon + 1,
				newptm->tm_mday,
				newptm->tm_hour,
				newptm->tm_min,
				newptm->tm_sec,
				valtime.tv_usec / 1000,
	            msg);
		fwrite(sztmp,strlen(sztmp),1,fp);


		struct sockaddr_in addr;
#ifdef SMG3064_MO
		/*+++START+++added by ykf for DS-48021 筛号信息发送和客户的服务器 2016/10/08*/
		if (g_bEnableSH && g_ShaihaoConfig.nEnable==1)
		{//光口筛号 先把结果发给FR，让FR转发出去
			char szShInfo[1024];
			memset(&addr, 0, sizeof(addr));
			addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
			addr.sin_port = htons(g_nLocalPort); //服务端口
			addr.sin_family = AF_INET;
			snprintf(sztmp,sizeof(sztmp),"%s,%s,%s,%d,%d,%s",
					szStartTime,
					pgwCh->szCallerId,
					pgwCh->szCalledId,
					pgwBindCh->nShaihaoResult,
					pgwBindCh->nHangupRzn,
					szEndTime);
			sprintf(szShInfo, "%s:%08d%s",SHINFO, strlen(sztmp), sztmp);
			sendto(g_skCtrl, szShInfo, strlen(szShInfo)+1,
						0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
		}
		/*+++END+++added by ykf for DS-48021*/
#else
		/*+++START+++added by ykf for DS- DS-50519 筛号信息发送和客户的服务器 2017/03/10*/
		if (g_bEnableSH && g_ShaihaoConfig.nEnable==1)
		{//电口筛号 直接把数据发出去
			char szShInfo[1024];
			if (g_skSH == INVALID_SOCKET)
			{
				InitSH();
			}
			if (g_skSH != INVALID_SOCKET)
			{
				memset(&addr, 0, sizeof(addr));
				addr.sin_addr.s_addr = inet_addr(g_szSHSvrIP);  //对端IP
				addr.sin_port = htons(g_nSHPort); //对端端口
				addr.sin_family = AF_INET;
				snprintf(sztmp,sizeof(sztmp),"%s,%s,%s,%d,%d,%s",
					szStartTime,
					pgwCh->szCallerId,
					pgwCh->szCalledId,
					pgwBindCh->nShaihaoResult,
					pgwBindCh->nHangupRzn,
					szEndTime);
				sprintf(szShInfo, "%08d%s", strlen(sztmp), sztmp);
				int nRt = sendto(g_skSH, szShInfo, strlen(szShInfo),
					0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
				if (nRt == -1)
				{//发送失败就在发送一次
					sendto(g_skSH, szShInfo, strlen(szShInfo),
						0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
				}
			}
		}
		/*+++END+++added by ykf for DS-48021*/
#endif
	}
	fflush(fp);
	if (!stat(g_szRecordShFilePath, &fsstat))
	{
		if (fsstat.st_size > LOG_SIZE)
		{
			if (fclose(fp))
			{
				syslog(LOG_ERR , "fclose(%s)=%s", g_szRecordShFilePath, strerror(errno));
				fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
				return ;
			}
			fp = NULL;
					
			int i;
			for (i = 0; i >= 0; i--)
			{
				sprintf(fname_pre, "%s/shcallinfo.%u.log",szShLogPath, i);
				sprintf(fname_next, "%s/shcallinfo.%u.log",szShLogPath, i + 1);
				if (!stat(fname_pre, &fsstat))
				{
					rename(fname_pre, fname_next);
				}
			}
		}
	}
}
#endif


void RecordShModuleInfo(int nTs)
{
	struct tm *ptm = NULL;
	struct tm* newptm = NULL;
	struct timeval valtime;
	char szStartTime[128] = "";
	char szEndTime[128] = "";
	char msg[1024] = "";
	static FILE *fp = NULL;
	char szShLogPath[256] = "/var/log";
	struct stat fsstat;
	static char fname_pre[256];
	static char fname_next[256];

	if (nTs >= MAX_IP_CH_NUM || nTs < 0)
	{
		return;
	}


	sprintf(msg, "srresult ts=%d,ch=%d,bindch=%d,state=%d,statetime=%d,operator=%d,reclen=%d,calledID:%s,result:%d(%s),Record File=%s",
		nTs, g_ShaihaoInfo[nTs].nCh, g_ShaihaoInfo[nTs].nBindCh, g_ShaihaoInfo[nTs].nState, g_ShaihaoInfo[nTs].dwStatetime,
		g_ShaihaoInfo[nTs].nOperator,g_ShaihaoInfo[nTs].nRecordLen, g_ShaihaoInfo[nTs].szCalledId, 
		g_ShaihaoInfo[nTs].nResult, g_ShaihaoInfo[nTs].szSRResult, g_ShaihaoInfo[nTs].szSRFileName);

	if (fp == NULL)
	{
		if (stat(szShLogPath, &fsstat))
		{
			mkdir(szShLogPath, 00644);
		}

		sprintf(g_szShModuleFilePath, "%s/shmoduleinfo.0.log", szShLogPath);
		if ((fp = fopen(g_szShModuleFilePath, "a+")) == NULL)
		{
			syslog(LOG_ERR, "fopen(%s)=%s", g_szShModuleFilePath, strerror(errno));
			return;
		}
	}
	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp, 0, sizeof(sztmp));
		gettimeofday(&valtime, NULL);
		newptm = localtime(&valtime.tv_sec);
		snprintf(sztmp, sizeof(sztmp)-1, "\n%04d-%02d-%02d %02d:%02d:%02d:%03d=>%s",
			newptm->tm_year + 1900,
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
			msg);
		fwrite(sztmp, strlen(sztmp), 1, fp);
	}
	fflush(fp);
	if (!stat(g_szShModuleFilePath, &fsstat))
	{
		if (fsstat.st_size > 1024 * 1024 * 50)
		{
			if (fclose(fp))
			{
				syslog(LOG_ERR, "fclose(%s)=%s", g_szShModuleFilePath, strerror(errno));
				fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
				return;
			}
			fp = NULL;

			int i;
			for (i = 0; i >= 0; i--)
			{
				sprintf(fname_pre, "%s/shmoduleinfo.%u.log", szShLogPath, i);
				sprintf(fname_next, "%s/shmoduleinfo.%u.log", szShLogPath, i + 1);
				if (!stat(fname_pre, &fsstat))
				{
					rename(fname_pre, fname_next);
				}
			}
		}
	}
}


//更新侵入检测信息
void UpdateIntrusionDetectInfo(ULONG ul_addr, UCHAR ucType, ULONG ulValue, UCHAR ucFlag)
{
	//检查列表里是否存在该的地址
	BOOL bFoundAddr = FALSE;
	int sipindex = 0;

	if (ulValue == -1)
	{
		return ;
	}

	for (sipindex = 0; sipindex < MAX_SIP_REMOTE_SIZE; sipindex++)
	{
		if (ul_addr == g_IntrusionDetect[sipindex].ul_addr)
		{
			bFoundAddr = TRUE;
			break;
		}
	}

	//如果找到该地址，说明已经在统计范围内了
	if (bFoundAddr)
	{   
		switch(ucType)
		{
		case TLS_AUTH_FAILURE:
			g_IntrusionDetect[sipindex].nTLSAuthFailure = ulValue;
			break;
		case SIP_MALFORMED:
			g_IntrusionDetect[sipindex].nMalformedSip = ulValue;
			break;
		case SIP_AUTH_FAILURE:
			if (ucFlag == 0)
			{
				g_IntrusionDetect[sipindex].nAuthFailure = ulValue;
			}
			else
			{
				g_IntrusionDetect[sipindex].nAuthFailure ++;
			}
		    break;
		case SIP_DIALOG_FAILURE:
			g_IntrusionDetect[sipindex].nDialogFailue++;
		    break;
		case SIP_ABNORMAL_FLOW:
			g_IntrusionDetect[sipindex].nAbnormalflow = ulValue;
		    break;
		default:
		    break;
		}
	}
	else //没有找到？那么是新的地址，给它一个计数的位置
	{
		switch(ucType)
		{
		case TLS_AUTH_FAILURE:
			g_IntrusionDetect[g_IntrusionDetectPos].nTLSAuthFailure = ulValue;
			break;
		case SIP_MALFORMED:
			g_IntrusionDetect[g_IntrusionDetectPos].nMalformedSip = ulValue;
			break;
		case SIP_AUTH_FAILURE:
			if (ucFlag == 0)
			{
				g_IntrusionDetect[g_IntrusionDetectPos].nAuthFailure = ulValue;
			}
			else
			{
				g_IntrusionDetect[g_IntrusionDetectPos].nAuthFailure ++;
			}
		    break;
		case SIP_DIALOG_FAILURE:
			g_IntrusionDetect[g_IntrusionDetectPos].nDialogFailue++;
		    break;
		case SIP_ABNORMAL_FLOW:
			g_IntrusionDetect[g_IntrusionDetectPos].nAbnormalflow = ulValue;
		    break;
		default:
		    return;
		}
		g_IntrusionDetect[g_IntrusionDetectPos].ul_addr = ul_addr; //这个地址保存下来
		g_IntrusionDetectPos++;
		g_IntrusionDetectPos = g_IntrusionDetectPos%MAX_SIP_REMOTE_SIZE;
	}

	return;
}

void GetIpAddr(char *pSrc,char *pDst)
{
	if (pSrc == NULL || pDst == NULL)
	{
		return;
	}

	char* pstr;

	pstr= strchr(pSrc,':');
	if (pstr != NULL)
	{		
		strncpy(pDst, pSrc, pstr - pSrc);
	}
	else
	{
		strcpy(pDst,pstr);
	}

	return;
}

//记录呼叫信息
void RecordCallInfo(PGWCH pgwCh)
{
	static struct tm* newptm;
    static char fname_pre[256];
    static char fname_next[256];
    static FILE*  fp=NULL;
    static int   logs;
	struct stat fsstat;
	struct timeval valtime;
	struct tm* ptm;
	char szLogPath[256] = "/var/log";
	char msg[1024] = "";
	char szStartTime[128];
	char szEndTime[128];
	char szCalldir[64];
	char szCallResult[64];
	PGWCH pgwBindCh;
	PGWCH pgwSboCallInCh;
	PGWCH pgwSboCallOutCh;
	int   SboCallInReleaseID = -1;
	int   SboCallOutReleaseID = -1;
	int nLanguage;
	char szHangUpDir[64];
	char szHangUpReason[64];
	char szHangupParty[64];
	char szAddr[128];
	int  nSBO = 0;
	int nReleaseReason = -1;
	int nBindReleaseReason = -1;
	int nAutoDialFailureReason = -1;
	PCDRINFO pCdrInfo = NULL;
	map<int, PCDRINFO>::iterator iter2;
	map<int, PCDRINFO>::iterator iter1;
	int hour,min,sec;
	int szCallDuration;//通话时长


    if(1)
    {
		if (pgwCh == NULL)
		{
			return;
		}
		//转换通话开始时间
		ptm = localtime(&pgwCh->StartTime.tv_sec);
		snprintf(szStartTime,sizeof(szStartTime)-1,"%02d:%02d:%02d",
			ptm->tm_hour,
			ptm->tm_min,
			ptm->tm_sec
			);
		ptm = localtime(&pgwCh->EndTime.tv_sec);
		snprintf(szEndTime,sizeof(szEndTime)-1,"%02d:%02d:%02d",
			ptm->tm_hour,
			ptm->tm_min,
			ptm->tm_sec
			);
		
		pgwBindCh = GetGwCh(pgwCh->nBindCh);

		if(pgwCh->nChType == CTI_SIP_CH)
		{
			if(pgwCh->nCallDir == CALL_OUT)
				strcpy(szCalldir,"PSTN->IP");
			else
				strcpy(szCalldir,"IP->PSTN");
			
			
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
			strcpy(szCalldir,"IP->IP");
			nSBO = 1;
#endif
			//数字网关 ip to ip
			if (pgwBindCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
			{
				strcpy(szCalldir,"IP->IP");
				nSBO = 1;
			}

			if (pgwCh->nHangupRzn == 488)
			{
				pgwCh->nFinalRsn = CNT_RouteFailed;
			}
			else if (pgwCh->nHangupRzn == 503)
			{
				pgwCh->nFinalRsn = CNT_NoResource;
			}
			TranslateFinishReason(pgwCh->nFinalRsn,szHangUpReason,g_nLanguage);
			nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);
			if (nAutoDialFailureReason != 65535 && nAutoDialFailureReason !=0)
			{
				nReleaseReason = nAutoDialFailureReason;
			}
			if(g_nLanguage == 0)
			{
				if(pgwCh->bTalked)
					strcpy(szCallResult,"Succeed");
				else
					strcpy(szCallResult,"Fail");
				strcpy(szHangUpDir,"IP side");
				strcpy(szHangupParty,"IP");
				if(0 == nSBO)
				{
					if (pgwBindCh != NULL)
					{
						sprintf(msg,"call start at %s, call direction:%s, Remote Address:%s, IP side callerID:%s, IP side calledID:%s, E1 side callerID:%s, E1 side calledID:%s, call result:%s, release direction:%s, finish reason:%s, release reason Id:%d(ip)/%d(pstn), local hangup reason Id:%d(ip)/%d(pstn)",
							szStartTime,szCalldir,pgwCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,pgwBindCh->szCallerId,pgwBindCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,nReleaseReason,pgwBindCh->nReleaseReason,pgwCh->nHangupRzn,pgwBindCh->nHangupRzn);
					}
					else
					{
						sprintf(msg,"call start at %s, call direction:%s, Remote Address:%s, IP side callerID:%s, IP side calledID:%s, call result:%s, release direction:%s, finish reason:%s, release reason Id:%d(ip), local hangup reason Id:%d(ip)",
							szStartTime,szCalldir,pgwCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,nReleaseReason,pgwCh->nHangupRzn);	
					}
					if (g_globalids.nDialogFailue)
					{
						//更新侵入检测
						memset(szAddr, 0, sizeof(szAddr));
						GetIpAddr(pgwCh->szRemoteAddr, szAddr);
						UpdateIntrusionDetectInfo(inet_addr(szAddr), SIP_DIALOG_FAILURE, pgwCh->nHangupRzn, 1);
					}
				}
				else// sbo callinfo
				{
					if (pgwBindCh != NULL)
					{
						nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwBindCh->nCh);
						if (nAutoDialFailureReason != 65535 && nAutoDialFailureReason !=0)
						{
							nBindReleaseReason = nAutoDialFailureReason;
						}
						if (pgwCh->nCallDir == CALL_OUT)
						{
							pgwSboCallOutCh = pgwCh;
							pgwSboCallInCh  = pgwBindCh;
							SboCallOutReleaseID = nReleaseReason;
							SboCallInReleaseID = nBindReleaseReason; 
							strcpy(szHangUpDir,"called side");
							strcpy(szHangupParty,"called");
						}
						else
						{
							pgwSboCallOutCh = pgwBindCh;
							pgwSboCallInCh  = pgwCh;
							SboCallOutReleaseID = nBindReleaseReason;
							SboCallInReleaseID = nReleaseReason; 
							strcpy(szHangUpDir,"caller side");
							strcpy(szHangupParty,"caller");
						}
						
						if (g_globalids.nDialogFailue)
						{
							//更新侵入检测
							memset(szAddr, 0, sizeof(szAddr));
							GetIpAddr(pgwSboCallInCh->szRemoteAddr, szAddr);
							UpdateIntrusionDetectInfo(inet_addr(szAddr), SIP_DIALOG_FAILURE, SboCallOutReleaseID, 1);
						}
						sprintf(msg,"call start at %s, call direction:%s, from IP:%s, to IP:%s, callerID:%s, calledID:%s, call result:%s, release direction:%s, finish reason:%s, caller release reason Id:%d, called release reason Id:%d",
							szStartTime,szCalldir,pgwSboCallInCh->szRemoteAddr,pgwSboCallOutCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,SboCallInReleaseID,SboCallOutReleaseID);
					}
					else
					{
						if (g_globalids.nDialogFailue)
						{
							//更新侵入检测
							memset(szAddr, 0, sizeof(szAddr));
							GetIpAddr(pgwCh->szRemoteAddr, szAddr);
							UpdateIntrusionDetectInfo(inet_addr(szAddr), SIP_DIALOG_FAILURE, pgwCh->nHangupRzn, 1);
						}
						strcpy(szHangUpDir,"gateway");
						strcpy(szHangupParty,"gateway");
						sprintf(msg,"call start at %s, call direction:%s, from IP:%s, callerID:%s, calledID:%s, call result:%s, release direction:%s, finish reason:%s, local hangup reason Id:%d",
						szStartTime,szCalldir,pgwCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,pgwCh->nHangupRzn);						
					}
				}
			}
			else //chinese
			{
				strcpy(szHangUpDir,"IP 侧");
				strcpy(szHangupParty,"IP");
				if(pgwCh->bTalked)
					strcpy(szCallResult,"成功");
				else
					strcpy(szCallResult,"失败");
				if (0 == nSBO)
				{
					if(pgwBindCh != NULL)
					{
						sprintf(msg,"起始时间:%s, 呼叫方向:%s, 远端地址:%s, IP侧主叫号码:%s, IP侧被叫号码:%s, E1侧主叫号码:%s, E1侧被叫号码:%s, 呼叫结果:%s, 释放方向:%s, 结束原因:%s, 释放原因Id:%d(ip)/%d(pstn), 本端挂机原因Id:%d(ip)/%d(pstn)",
							szStartTime,szCalldir,pgwCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,pgwBindCh->szCallerId,pgwBindCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,nReleaseReason,pgwBindCh->nReleaseReason,pgwCh->nHangupRzn,pgwBindCh->nHangupRzn);
					}
					else
					{
						sprintf(msg,"起始时间:%s, 呼叫方向:%s, 远端地址:%s, IP侧主叫号码:%s, IP侧被叫号码:%s, 呼叫结果:%s, 释放方向:%s, 结束原因:%s, 释放原因Id:%d(ip), 本端挂机原因Id:%d(ip)",
							szStartTime,szCalldir,pgwCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,nReleaseReason,pgwCh->nHangupRzn);
					}
					if (g_globalids.nDialogFailue)
					{
						//更新侵入检测
						memset(szAddr, 0, sizeof(szAddr));
						GetIpAddr(pgwCh->szRemoteAddr, szAddr);
						UpdateIntrusionDetectInfo(inet_addr(szAddr), SIP_DIALOG_FAILURE, pgwCh->nHangupRzn, 1);
					}
				}
				else// sbo callinfo
				{
					if (pgwBindCh != NULL)
					{
						nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwBindCh->nCh);
						if (nAutoDialFailureReason != 65535 && nAutoDialFailureReason !=0)
						{
							nBindReleaseReason = nAutoDialFailureReason;
						}
						if (pgwCh->nCallDir == CALL_OUT)
						{
							pgwSboCallOutCh = pgwCh;
							pgwSboCallInCh  = pgwBindCh;
							SboCallOutReleaseID = nReleaseReason;
							SboCallInReleaseID = nBindReleaseReason; 
							strcpy(szHangUpDir,"被叫侧");
							strcpy(szHangupParty,"called");
						}
						else
						{
							pgwSboCallOutCh = pgwBindCh;
							pgwSboCallInCh  = pgwCh;
							SboCallOutReleaseID = nBindReleaseReason;
							SboCallInReleaseID = nReleaseReason; 
							strcpy(szHangUpDir,"主叫侧");
							strcpy(szHangupParty,"caller");
						}
						if (g_globalids.nDialogFailue)
						{
							//更新侵入检测
							memset(szAddr, 0, sizeof(szAddr));
							GetIpAddr(pgwSboCallInCh->szRemoteAddr, szAddr);
							UpdateIntrusionDetectInfo(inet_addr(szAddr), SIP_DIALOG_FAILURE, SboCallOutReleaseID, 1);
						}
						sprintf(msg,"起始时间:%s, 呼叫方向:%s, 源地址:%s, 目的地址:%s, 主叫号码:%s, 被叫号码:%s, 呼叫结果:%s, 释放方向:%s, 结束原因:%s, 主叫释放原因值:%d, 被叫释放原因值:%d",
								szStartTime,szCalldir,pgwSboCallInCh->szRemoteAddr,pgwSboCallOutCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,SboCallInReleaseID,SboCallOutReleaseID);
					}
					else
					{
						if (g_globalids.nDialogFailue)
						{
							//更新侵入检测
							memset(szAddr, 0, sizeof(szAddr));
							GetIpAddr(pgwCh->szRemoteAddr, szAddr);
							UpdateIntrusionDetectInfo(inet_addr(szAddr), SIP_DIALOG_FAILURE, pgwCh->nHangupRzn, 1);
						}
						strcpy(szHangUpDir,"网关");
						strcpy(szHangupParty,"gateway");
						sprintf(msg,"起始时间:%s, 呼叫方向:%s, 源地址:%s, 主叫号码:%s, 被叫号码:%s, 呼叫结果:%s, 释放方向:%s, 结束原因:%s, 本端挂机原因Id:%d",
							szStartTime,szCalldir,pgwCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,pgwCh->nHangupRzn);
					}
				}
			}
		}
		else
		{
			if(pgwCh->nCallDir == CALL_OUT)
				strcpy(szCalldir,"IP->PSTN");
			else
				strcpy(szCalldir,"PSTN->IP");
			
			TranslateFinishReason(pgwCh->nFinalRsn,szHangUpReason,g_nLanguage);
			if (pgwBindCh != NULL)
			{
				nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwBindCh->nCh);
				if (nAutoDialFailureReason != 65535 && nAutoDialFailureReason !=0)
				{
					nReleaseReason = nAutoDialFailureReason;
				}
			}
			if(g_nLanguage == 0) //english
			{
				strcpy(szHangUpDir,"PSTN side");
				strcpy(szHangupParty,"PSTN");
				if(pgwCh->bTalked)
					strcpy(szCallResult,"Succeed");
				else
					strcpy(szCallResult,"Fail");

				if(pgwBindCh != NULL)
				{
					sprintf(msg,"call start at %s, call direction:%s, Remote Address:%s, E1 side callerID:%s, E1 side calledID:%s, IP side callerID:%s, IP side calledID:%s, call result:%s, release direction:%s, finish reason:%s, release reason Id:%d(ip)/%d(pstn), local hangup reason Id:%d(ip)/%d(pstn)",
						szStartTime,szCalldir,pgwBindCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,pgwBindCh->szCallerId,pgwBindCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,nReleaseReason,pgwCh->nReleaseReason,pgwBindCh->nHangupRzn,pgwCh->nHangupRzn);
				}
				else
				{
					sprintf(msg,"call start at %s, call direction:%s, E1 side callerID:%s, E1 side calledID:%s, call result:%s, release direction:%s, finish reason:%s, release reason Id:%d(pstn), local hangup reason Id:%d(pstn)",
						szStartTime,szCalldir,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,pgwCh->nReleaseReason,pgwCh->nHangupRzn);
				}
			}
			else //chinese
			{
				strcpy(szHangUpDir,"PSTN 侧");
				strcpy(szHangupParty,"PSTN");
				if(pgwCh->bTalked)
					strcpy(szCallResult,"成功");
				else
					strcpy(szCallResult,"失败");
				
				if(pgwBindCh != NULL)
				{
					sprintf(msg,"起始时间:%s, 呼叫方向:%s, 远端地址:%s, E1侧主叫号码:%s, E1侧被叫号码:%s, IP侧主叫号码:%s, IP侧被叫号码:%s, 呼叫结果:%s, 释放方向:%s, 结束原因:%s, 释放原因Id:%d(ip)/%d(pstn), 本端挂机原因Id:%d(ip)/%d(pstn)",
						szStartTime,szCalldir,pgwBindCh->szRemoteAddr,pgwCh->szCallerId,pgwCh->szCalledId,pgwBindCh->szCallerId,pgwBindCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,nReleaseReason,pgwCh->nReleaseReason,pgwBindCh->nHangupRzn,pgwCh->nHangupRzn);
				}
				else
				{
					sprintf(msg,"起始时间:%s, 呼叫方向:%s, E1侧主叫号码:%s, E1侧被叫号码:%s, 呼叫结果:%s, 释放方向:%s, 结束原因:%s, 释放原因Id:%d(pstn), 本端挂机原因Id:%d(pstn)",
						szStartTime,szCalldir,pgwCh->szCallerId,pgwCh->szCalledId,szCallResult,szHangUpDir,szHangUpReason,pgwCh->nReleaseReason,pgwCh->nHangupRzn);
				}
			}
		}

		SmartLock smtLock(&g_csConfigLock);
		smtLock.SLock(); //加锁

		if (fp == NULL)
		{
			if (stat(szLogPath, &fsstat))
			{
				mkdir(szLogPath, 00644);
			}

			sprintf(g_szRecordFilePath, "%s/callinfo.0.log",szLogPath);
			if ((fp = fopen(g_szRecordFilePath, "a+")) == NULL)
			{
				syslog(LOG_ERR, "fopen(%s)=%s", g_szRecordFilePath, strerror(errno));

				smtLock.SUnLock();//解锁
				return ;
			}
		}
		if (g_bEnableCDR && g_bCDRMode && !g_globalrule.nEnablePolicy)
		{
			char sztmp[4000];
			char sendBuf[4096];
			char sz1stCallerID[256] = "\0";

			/*改发号码，必须是PSTN->IP的*/
			if (nSBO == 0)
			{
				if(pgwCh->nChType == CTI_SIP_CH)
				{
					if(pgwCh->nCallDir == CALL_OUT && pgwBindCh != NULL)
					{
						strcpy(sz1stCallerID, CtiGet1stPhoNumStrA(pgwBindCh->nCh));
					}
				}
				else
				{
					if(pgwCh->nCallDir == CALL_IN)
					{
						strcpy(sz1stCallerID, CtiGet1stPhoNumStrA(pgwCh->nCh));
					}
				}
			}
			TranslateFinishReason(pgwCh->nFinalRsn, szHangUpReason, 0);
			if(g_nCDRType == 0)
			{
				snprintf(sztmp,sizeof(sztmp),"%s,%s,%s,%s,%s,%s", 
					szStartTime, szCalldir, pgwCh->szCallerId,pgwCh->szCalledId, sz1stCallerID, szHangUpReason);
			}
			else
			{
				snprintf(sztmp,sizeof(sztmp),"%s,%s,%s,%s,%s,%s,%s,%s,%s,%s",
					szStartTime,szEndTime,szCalldir,pgwCh->szOriginalCallerID,pgwCh->szOriginalCalledID,pgwCh->szCallerID,
					pgwCh->szCalledID,sz1stCallerID,szHangupParty,szHangUpReason);
			}
			if (pgwCh->nBlkFinInfo == 1)
			{
					strcat(sztmp,"-rule");
			}
#ifdef SMG3064_MO
			//光口CDR 先把结果发给FR，让FR转发出去
			struct sockaddr_in addr;
			memset(&addr, 0, sizeof(addr));
			addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
			addr.sin_port = htons(g_nLocalPort); //服务端口
			addr.sin_family = AF_INET;
			snprintf(sendBuf, sizeof(sztmp), "%s:CdrModeFirst%08d%s\r\n",CDRFLG,strlen(sztmp)+2,sztmp);
			sendto(g_skCtrl, sendBuf, strlen(sendBuf)+1,
						0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
			snprintf(sendBuf, sizeof(sztmp), "CdrModeFirst%08d%s\r\n",strlen(sztmp)+2,sztmp);
			g_cdrbuf.push_back(sendBuf);
#endif
		}

		if (msg != NULL)
		{
			char sztmp[4096];
			memset(sztmp,0,sizeof(sztmp));
			gettimeofday(&valtime, NULL);
			newptm = localtime(&valtime.tv_sec);
			snprintf(sztmp,sizeof(sztmp)-1,"\n%04d-%02d-%02d %02d:%02d:%02d:%03d=>%s",
				newptm->tm_year + 1900,
				newptm->tm_mon + 1,
				newptm->tm_mday,
				newptm->tm_hour,
				newptm->tm_min,
				newptm->tm_sec,
				valtime.tv_usec / 1000,
	            msg);
			fwrite(sztmp,strlen(sztmp),1,fp);
		}
	    fflush(fp);
	    logs = (++logs) % 100;

	    if (!logs)
		{
			if (!stat(g_szRecordFilePath, &fsstat))
			{
				if (fsstat.st_size > LOG_SIZE)
				{
					if (fclose(fp))
					{
						syslog(LOG_ERR , "fclose(%s)=%s", g_szRecordFilePath, strerror(errno));
						fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！
						
						smtLock.SUnLock();//解锁
						return ;
					}
					fp = NULL;
					
					int i;
					for (i = 0; i >= 0; i--)
					{
						sprintf(fname_pre, "%s/callinfo.%u.log",szLogPath, i);
						sprintf(fname_next, "%s/callinfo.%u.log",szLogPath, i + 1);
						if (!stat(fname_pre, &fsstat))
						{
							rename(fname_pre, fname_next);
						}
					}
				}
			}
		}

		smtLock.SUnLock();//解锁

		if (g_bEnableCDR && !g_bCDRMode)
		{
#ifdef SMG3064_MO
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			iter1 = g_cdrInfo.find(pgwCh->nBindCh);
			if (iter1 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter1->second;
				if(pCdrInfo != NULL && hasHangupDir > 0)
				{
					if( !strncasecmp(szHangUpDir,"IP",2) )
						strcpy(pCdrInfo->HangupDir,"IP release");
					else
						strcpy(pCdrInfo->HangupDir,"PSTN release");
				}
			}
#else
			iter2 = g_cdrInfo.find(pgwCh->nBindCh);
			iter1 = g_cdrInfo.find(pgwCh->nCh);
#endif
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				if(pCdrInfo != NULL)
				{
					if(pgwCh->dwTalkingTime>0)
					{
						szCallDuration = pgwCh->dwTalkingTime/1000;
						hour = szCallDuration/3600;
						min = (szCallDuration-hour*3600)/60;
						sec = szCallDuration - hour*3600 - min*60;
						sprintf(pCdrInfo->szCallDuration,"%02d:%02d:%02d\n",hour,min,sec);
					}
					else if(pgwBindCh->dwTalkingTime>0)
					{
						szCallDuration = pgwBindCh->dwTalkingTime/1000;
						hour = szCallDuration/3600;
						min = (szCallDuration-hour*3600)/60;
						sec = szCallDuration - hour*3600 - min*60;
						sprintf(pCdrInfo->szCallDuration,"%02d:%02d:%02d\n",hour,min,sec);
					}
					else
					{
						sprintf(pCdrInfo->szCallDuration,"%02d:%02d:%02d\n",0,0,0);
					}
					
#if !defined(SBC_500)
					if(CtiChToPcmTs(pgwCh->nCh,&pCdrInfo->nPcm,&pCdrInfo->nTs) == -1)
					{
						if(CtiChToPcmTs(pgwCh->nBindCh,&pCdrInfo->nPcm,&pCdrInfo->nTs) == -1)
						{
							//printf("pgwCh->nBindCh = %d,failed at line %d\n",pgwCh->nBindCh,__LINE__);
						}
						else
						{
							//printf("pgwCh->nBindCh = %d,pCdrInfo->nPcm=%d,pCdrInfo->nTs=%d,at line %d\n",pgwCh->nBindCh,pCdrInfo->nPcm,pCdrInfo->nTs,__LINE__);
						}
					}
					else
					{
						//printf("pgwCh->nCh = %d,pCdrInfo->nPcm=%d,pCdrInfo->nTs=%d,at line %d\n",pgwCh->nCh,pCdrInfo->nPcm,pCdrInfo->nTs,__LINE__);
					}
					if(hasHangupDir > 0)//添加挂机方
					{
						if( !strncasecmp(szHangUpDir,"IP",2) )
							strcpy(pCdrInfo->HangupDir,"IP release");
						else
							strcpy(pCdrInfo->HangupDir,"PSTN release");
					}
#endif
					TranslateFinishReason(pgwCh->nFinalRsn,pCdrInfo->szHangupReason,0);
				}
			}
			else if (iter1 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter1->second;
				if(pCdrInfo != NULL)
				{
					if(pgwCh->dwTalkingTime>0)
					{
						szCallDuration = pgwCh->dwTalkingTime/1000;
						hour = szCallDuration/3600;
						min = (szCallDuration-hour*3600)/60;
						sec = szCallDuration - hour*3600 - min*60;
						sprintf(pCdrInfo->szCallDuration,"%02d:%02d:%02d\n",hour,min,sec);
					}
					else if(pgwBindCh->dwTalkingTime>0)
					{
						szCallDuration = pgwBindCh->dwTalkingTime/1000;
						hour = szCallDuration/3600;
						min = (szCallDuration-hour*3600)/60;
						sec = szCallDuration - hour*3600 - min*60;
						sprintf(pCdrInfo->szCallDuration,"%02d:%02d:%02d\n",hour,min,sec);
					}
					else
					{
						sprintf(pCdrInfo->szCallDuration,"%d:%d:%d\n",0,0,0);
					}
#if !defined(SBC_500)
					if(CtiChToPcmTs(pgwCh->nCh,&pCdrInfo->nPcm,&pCdrInfo->nTs) == -1)
					{
						
						if(CtiChToPcmTs(pgwCh->nBindCh,&pCdrInfo->nPcm,&pCdrInfo->nTs) == -1)
						{
							//printf("pgwCh->nBindCh = %d,failed at line %d\n",pgwCh->nBindCh,__LINE__);
						}
						else
						{
							//printf("pgwCh->nBindCh = %d,pCdrInfo->nPcm=%d,pCdrInfo->nTs=%d,at line %d\n",pgwCh->nBindCh,pCdrInfo->nPcm,pCdrInfo->nTs,__LINE__);
						}
					}
					else
					{
						//printf("nCh = %d,pCdrInfo->nPcm=%d,pCdrInfo->nTs=%d,at line %d\n",pgwCh->nCh,pCdrInfo->nPcm,pCdrInfo->nTs,__LINE__);
					}
					if(hasHangupDir > 0)//添加挂机方
					{
						if( !strncasecmp(szHangUpDir,"IP",2) )
							strcpy(pCdrInfo->HangupDir,"IP release");
						else
							strcpy(pCdrInfo->HangupDir,"PSTN release");
					}
#endif
					TranslateFinishReason(pgwCh->nFinalRsn,pCdrInfo->szHangupReason,0);
				}

			}
		}
	}

#if !defined(SBC_500)
		if( !strncasecmp(szHangUpDir,"IP",2) )
		{
			strcpy(pgwCh->HangupDir,"IP Release");
		}
		else
		{
			strcpy(pgwCh->HangupDir,"PSTN Release");
		}
#endif
}

//记录协议栈直接拒绝掉的呼叫 503
void RecordCallInfoSipStack503(int nCount)
{
	static struct tm* newptm;
    static char fname_pre[256];
    static char fname_next[256];
    static FILE*  fp=NULL;
    static int   logs;
	struct stat fsstat;
	struct timeval valtime;
	struct tm* ptm;
	char szLogPath[256] = "/var/log";
	char msg[1024] = "";
	char szStartTime[128];
	char szEndTime[128];

	if(g_nLanguage == 0) //english
	{	
		sprintf(msg,"sip stack recv new invite, reject with 503, count %d", nCount);
	}
	else //chinese
	{	
		 sprintf(msg,"sip协议栈收到新的invite消息, 回复503拒绝, 数目 %d", nCount);
	}

	SmartLock smtLock(&g_csConfigLock);
	smtLock.SLock(); //加锁

	if (fp == NULL)
	{
		if (stat(szLogPath, &fsstat))
		{
			mkdir(szLogPath, 00644);
		}

		sprintf(g_szRecordFilePath, "%s/callinfo.0.log",szLogPath);
		if ((fp = fopen(g_szRecordFilePath, "a+")) == NULL)
		{
			syslog(LOG_ERR, "fopen(%s)=%s", g_szRecordFilePath, strerror(errno));
			
			smtLock.SUnLock();//解锁
			return ;
		}
	}
	

	if (msg != NULL)
	{
		char sztmp[4096];
		memset(sztmp,0,sizeof(sztmp));
		gettimeofday(&valtime, NULL);
		newptm = localtime(&valtime.tv_sec);
		snprintf(sztmp,sizeof(sztmp)-1,"\n%04d-%02d-%02d %02d:%02d:%02d:%03d=>%s",
			newptm->tm_year + 1900,
			newptm->tm_mon + 1,
			newptm->tm_mday,
			newptm->tm_hour,
			newptm->tm_min,
			newptm->tm_sec,
			valtime.tv_usec / 1000,
	        msg);
		fwrite(sztmp,strlen(sztmp),1,fp);
	}
	fflush(fp);
	logs = (++logs) % 100;

	if (!logs)
	{
		if (!stat(g_szRecordFilePath, &fsstat))
		{
			if (fsstat.st_size > LOG_SIZE)
			{
				if (fclose(fp))
				{
					syslog(LOG_ERR , "fclose(%s)=%s", g_szRecordFilePath, strerror(errno));
					fp = NULL;	//关闭文件失败也要置为空，因为文件句柄已失效！

					smtLock.SUnLock();//解锁

					return ;
				}
				fp = NULL;
				
				int i;
				for (i = 0; i >= 0; i--)
				{
					sprintf(fname_pre, "%s/callinfo.%u.log",szLogPath, i);
					sprintf(fname_next, "%s/callinfo.%u.log",szLogPath, i + 1);
					if (!stat(fname_pre, &fsstat))
					{
						rename(fname_pre, fname_next);
					}
				}
			}
		}
	}

	smtLock.SUnLock();//解锁
}

void FilterBlank(char *szString)
{
	char szResult[PHONE_NO_LENGTH];
	char *p = szResult;
	memset(szResult,0,sizeof(szResult));
	for(int i=0; i<strlen(szString); i++)
	{
		if(szString[i] != ' ')
			*p++ = szString[i];
	}
	strcpy(szString,szResult);
}

/*++start++ add by fangbo for OS-10085, 2017-06-05 对主被叫号码进行url解码处理 */
#define NON_NUM '0'

char Char2Num(char ch)
{
	if (ch >= '0' && ch <= '9')
		return (char)(ch-'0');
	
	if (ch >= 'a' && ch <= 'f')
		return (char)(ch-'a'+10);

	if (ch >= 'A' && ch <= 'F') 
		return (char)(ch-'A'+10);

	return NON_NUM;
	
}

/*****************************************************
 * 把字符串进行URL编码
 * 输入: 
 * str: 要编码的字符串
 * strSize: 字符串的长度, 这样str中可以使二进制数据
 * result: 结果缓冲区的地址
 * resultSize: 结果地址的缓冲区大小(如果str所有字符都编码,该值为strSize*3)
 *
 * 返回值:
 * >0: result中实际有效的字符长度
 * 0: 编码失败,原因是结果缓冲区result长度太小
 */
int URLEncode(const char *str, const int strSize, char *result, const int resultSize)
{
	char ch, ch1, ch2;
	int i; 
	int j = 0;   /* for result index */

	if ((str == NULL) || (result == NULL) || (strSize <= 0) || (resultSize <= 0))
		return 0;

	for (i = 0; (i < strSize)&&(j < resultSize); i++)
	{
		ch = str[i];
		if (ch >= 'A' && ch <= 'Z')
			result[j++] = ch;
		else if (ch >= 'a' && ch <= 'z')
			result[j++] = ch;
		else if (ch >= '0' && ch <= '9') 
			result[j++] = ch;
		else
		{
			if (j + 3 < resultSize)
			{
				sprintf(result+j, "%%%02x", (unsigned char)ch);
				j += 3;
			}
			else
				return 0;
		}
	}

	result[j] = '\0';
	return j;
}


/*****************************************************
 * 把字符串进行URL解码
 * 输入: 
 * str: 要解码的字符串
 * strSize: 字符串的长度
 * result: 结果缓冲区的地址
 * resultSize: 结果地址的缓冲区大小, 可以<=strSize
 *
 * 返回值:
 * >0: result中实际有效的字符长度
 * 0: 解码失败,原因是结果缓冲区result长度太小
 */
int URLDecode(const char *str, const int strSize, char *result, const int resultSize)
{
	char ch, ch1, ch2;
	int i; 
	int j = 0;

	if ((str == NULL) || (result == NULL) || (strSize <= 0) || (resultSize <= 0))
		return 0;

	for (i = 0; (i < strSize)&&(j < resultSize); i++)
	{
		ch = str[i];
		switch (ch)
		{
		case '$':
		case '#':
		case '~':
		case '^':
		case '(':
		case ')':
		case '{':
		case '}':
		case '*':
		case '&':
		case '?':
			result[j++] = ' ';
			break;
		case '%':
			if (i+2 < strSize)
			{
				ch1 = Char2Num(str[i+1]);
				ch2 = Char2Num(str[i+2]);

				if ((ch1 != NON_NUM) && (ch2 != NON_NUM))
				{
					result[j++] = (char)((ch1 << 4)|ch2);

					i += 2;
					break;
				}
			}
		default:
			result[j++] = ch;
			break;
		}
	}

	result[j] = '\0';
	return j;
}
/*++end++ add by fangbo for OS-10085, 2017-06-05 对主被叫号码进行url解码处理 */

//根据时隙编号获取pcm编号
int GetPcmByCh(int nCh)
{
	for(int i=0; i<g_nMaxPcmNum; i++)
	{
		if(nCh >= g_pcmInfo[i].nStartCh && nCh <= g_pcmInfo[i].nEndCh)
			return i;
	}
	return -1;
}



/*播放查询语音*/
BOOL play_voice(PGWCH pgwCh, BOOL bEnableRingBack, int nRingBackIndex)
{
	char szIndexString[Max_TipVoice * 5] = {0};
	int nMaxIndexLen = ARRAY_SIZE(szIndexString);
	char content[1024] = {'\0'};

	switch(pgwCh->nTone)
	{
	case IVR_Echo_Ring:
		GetPlayIndexString(TIPELEM_EchoRing, szIndexString, nMaxIndexLen, (void *)content);
		break;
	case IVR_Unavailable:
		GetPlayIndexString(TIPELEM_Unavaiable, szIndexString, nMaxIndexLen, (void *)content);
		break;
	case IVR_NotAnswer:
		GetPlayIndexString(TIPELEM_NotAnswer, szIndexString, nMaxIndexLen, (void *)content);
		break;
	case IVR_Refer:
		GetPlayIndexString(TIPELEM_Refer, szIndexString, nMaxIndexLen, (void *)content);
		break;
	case IVR_Forbidden:
		GetPlayIndexString(TIPELEM_Forbidden, szIndexString, nMaxIndexLen, (void *)content);
		break;
	}
	
	LogWrite(LOG_INFO,"%s() Ch %d szIndexString:%s\n", __func__, pgwCh->nCh,szIndexString);

	//由于callwait放音需要开启混音模式，这里增加一个参数，控制调用OctStartPlay放音
	return CtiPlayIndexString(pgwCh->nCh, szIndexString, true) == 0;
}

//判断是否在时间区间内
BOOL InTimeSpan(SYSTEMTIME sysTime,TIMESPAN tmSpan)
{
	//先将时间转换成秒
	DWORD dwSysTime = (DWORD)sysTime.wHour * 3600 + 
								 (DWORD)sysTime.wMinute * 60 + 
								 (DWORD)sysTime.wSecond;

	DWORD dwSpanStart = (DWORD)tmSpan.htStart.wHour * 3600 + 
								 (DWORD)tmSpan.htStart.wMinute * 60 + 
								 (DWORD)tmSpan.htStart.wSecond;

	DWORD dwSpanEnd = (DWORD)tmSpan.htEnd.wHour * 3600 + 
								 (DWORD)tmSpan.htEnd.wMinute * 60 + 
								 (DWORD)tmSpan.htEnd.wSecond;
	if(dwSysTime >= dwSpanStart && dwSysTime < dwSpanEnd) return TRUE;

	return FALSE;
}

//PCM中继组是否限定时长超时
void getPcmGroupEnableTalkTimeOver(PGWCH pgwCh)
{
	int i = 0;
	int nPcmIndex = 0;
	int aPcmTrunkIndex[256] = {0};          //PCM中继组中的PCM中继号对应的PCM中继
	int nEnableTalkTime = 1;
	int cnt = 0;
	 
	for (i = 0; i < MAX_PCM_TRUNKS; i++)
	{
		if (pgwCh->nGroupIndex == g_pcmTrunk[i].nGroupIndex)
		{
			aPcmTrunkIndex[cnt] = g_pcmTrunk[i].nPcmIndex;
			cnt++;
		}
	}
	
	for (i = 0; i < cnt; i++)
	{
		nPcmIndex = aPcmTrunkIndex[i];
		if (g_globalrule.nPcmEnableTalkTime[nPcmIndex] == 0)
		{
			nEnableTalkTime = 0;
			break;
		}
	}
	
	g_globalrule.nPcmGroupEnableTalkTime[pgwCh->nGroupIndex] = nEnableTalkTime;

}

/*********************************************
 * 判断号码是否在号码变换保留池中
 * phonenum: 号码
 * calldir: 呼叫方向, 0---IP->PSTN, 1----PSTN-IP
 * calltype: 0---主叫, 1---被叫
 * return: TRUE, FALSE
 * add by fangbo for DS-55633, 2017-07-31
*********************************************/
BOOL CheckPhoneNoReserve(char *phonenum, int calldir, int calltype)
{
	BOOL result = FALSE;
	map<int,string>::iterator iter;
	string strNum;

	switch(calldir)
	{
		case CALL_IPTOPSTN:    //IP->PSTN
			if (DIR_CALLER == calltype)    //主叫
			{
				for (iter=g_mpCallerResIpToTelInfo.begin(); iter != g_mpCallerResIpToTelInfo.end(); iter++)
				{
					strNum = iter->second;
					if (!strcmp(phonenum, strNum.c_str()))
					{
						result = TRUE;
						break;
					}
				}			
			}

			break;
		default:
			break;
		
	}

	return result;
}

BOOL InCallerWhiteList(char *szCallerID)
{
	int index = g_ShaihaoConfig.nCallerWhiteList;
	if(index != -1)
	{
		for(int j=0; j<g_CallerNumberList[index].dwCount; j++)
		{//主叫号码池白名单
			if(MatchPoolRule(szCallerID,g_CallerNumberList[index].szNumber[j],
				g_CallerNumberList[index].szNum[j]))
			{
				return TRUE;
			}
		}
	}
	else
	{//未开启功能直接返回TRUE
		return TRUE;
	}
	return FALSE;
}

void CheckFunctionCode(PGWCH pgwCh)
{
	int nDialRslt = 0;
	char szMatchDial[256] = {0};
	struct matching_message dial_match_msg;

	if(strlen(pgwCh->szFunctionCode) > 0)
	{
		memset(&dial_match_msg, 0, sizeof(struct matching_message));
		nDialRslt = CheckDialDigit(	pgwCh,
									pgwCh->szFunctionCode,
									0,
									szMatchDial,
									&dial_match_msg
									);
		if(nDialRslt > 1)
		{
			if(dial_match_msg.index == FUNCTION_CODE_HANGUP)
			{
				LogWrite(LOG_INFO, "ch %d receive function code: hangup",pgwCh->nCh);
				pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			}
			else if(dial_match_msg.index == FUNCTION_CODE_STOP_REDIAL)
			{
				LogWrite(LOG_INFO, "ch %d receive function code: stop_redial",pgwCh->nCh);
				pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			}
		}
	}
	
	return;
}

//呼入通道统一处理函数
void HandleCallInCh(PGWCH pgwCh)
{
	if(pgwCh->nChType == CTI_USER_CH)
		FXSHandleCallInCh(pgwCh);
	else if(pgwCh->nChType == CTI_ANALOG_CH)
		FXOHandleCallInCh(pgwCh);
	else if(pgwCh->nChType == CTI_SIP_CH)
		IPHandleCallInCh(pgwCh);
	else
		DGTHandleCallInCh(pgwCh);
}
//呼出通道统一处理函数
void HandleCallOutCh(PGWCH pgwCh)
{
	if(pgwCh->nChType == CTI_USER_CH)
		FXSHandleCallOutCh(pgwCh);
	else if(pgwCh->nChType == CTI_ANALOG_CH)
		FXOHandleCallOutCh(pgwCh);
	else if(pgwCh->nChType == CTI_SIP_CH)
		IPHandleCallOutCh(pgwCh);
	else
		DGTHandleCallOutCh(pgwCh);
}
//驱动上报IP通道状态改变
void IPChStateChange(int nCh,int nDriverState)
{
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
	PGWCH pgwBindCh = NULL;
	int nPendindReason = -1;
	int nAutodialFailureReason = -1;
	int nEmCh = -1;
	char szWarning[256] = {0};
	map<int, PCDRINFO>::iterator iter2;
	PCDRINFO pCdrInfo = NULL;
	SYSTEMTIME st;
	if(pgwCh == NULL) return ;
	switch(nDriverState)
	{
	case CTI_CALL_UNAVAILABLE:	//通道状态不可用
	case CTI_CALL_VOIP_REG_ING:	//IP通道注册中
	case CTI_CALL_VOIP_REG_FAILED:	//IP通道注册失败
	case CTI_CALL_VOIP_CHANNEL_UNUSABLE:
		
		NextStat(__LINE__,pgwCh,GWS_UNUSABLE);
		//这一步不进入到GWS_IN_CALL_FINISHED是因为通道已经不可用了
		//没有跳转功能

		//do 通道状态清理
		//...
		//绑定通道跑到需要清理的状态
		if(pgwCh->nBindCh != -1)
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh != NULL)
			{
				if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
				{
					pgwCh->nBindCh = -1;
					NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
					break;
				}
				//pgwBindCh->nState = GWS_CALL_CLEAR;
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		break;
	case CTI_CALL_PENDING:	//通道挂起，需要判断原因
		nPendindReason = CtiGetPendingReason(nCh);
		if(-1 == pgwCh->nCallDir &&	//只有空闲状态的通道才有这可能
			nPendindReason == CTI_PEND_WaitBckStpMsg)
		{//如果是处在等待回复的状态，
		 //那就是有电话呼入，且状态需要切换到GWS_IN_CALL_IN状态
			if (g_globalrule.nEnableLock && g_globalrule.nLockStatus) //如果设备被锁定，直接拒绝呼叫
			{
				LogWrite(LOG_ERROR,"This device had locked!");
				NextCallDir(__LINE__,pgwCh,CALL_IN);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			SYSTEMTIME systime;
			GetTime(&systime);
			if(g_globalrule.unWorkTimeSpan4Ip > 0 && g_globalrule.unWorkTimeSpan4Ip <= 3)
			{
				int j;
				for(j = 0; j < g_globalrule.unWorkTimeSpan4Ip; j++)
				{
					if(InTimeSpan(systime,g_globalrule.tsWork4Ip[j]))
					{
						break;
					}
				}
				if (j == g_globalrule.unWorkTimeSpan4Ip)
				{
					LogWrite(LOG_ERROR,"This time %.2d:%.2d:%.2d is not in the range of worktime!",systime.wHour,systime.wMinute,systime.wSecond);
					sprintf(szWarning,"NOTICE:This time %.2d:%.2d:%.2d isnot in the range of worktime!",systime.wHour,systime.wMinute,systime.wSecond);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					NextCallDir(__LINE__,pgwCh,CALL_IN);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}
			}
			if (pgwCh->nState != GWS_IDLE)
			{
				//清理IP通道之前绑定的数字通道
				if (pgwCh->nBindCh != -1)
				{
					pgwBindCh = GetGwCh(pgwCh->nBindCh);
					NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
				}
			}
			NextCallDir(__LINE__,pgwCh,CALL_IN);
			NextStat(__LINE__,pgwCh,GWS_IN_CALL_IN);			
			pgwCh->nsrcsiptrunkgroup = getSrcsiptrunkgroup(pgwCh->nCh);
			break;
		}
		else
		{
			if(pgwCh->nCallDir == -1)	
			{//如果呼叫方向都没定，则说明这个通道还没用到，那么需要hangup
				CtiHangup(pgwCh->nCh);
				break;
			}
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if (pgwBindCh != NULL)
			{
				if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
				{
					pgwCh->nBindCh = -1;
					NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
					break;
				}
			}
			//其他状态的通道挂起，需要到CALL_FINISHED状态，
			//看看是否有绑定的通道也需要清理
			if(pgwCh->nState != GWS_CALL_FINISHED
				&& pgwCh->nState != GWS_CALL_CLEAR
				)
			{
				if (nPendindReason == CTI_PEND_IP_INVITE_NORESPONSE)
				{
					int  nTotalPorts = 0;
					PTRUNKGROUP pSipGroup;
					
					pgwBindCh = GetGwCh(pgwCh->nBindCh);

					pgwBindCh->nDialCheckIndex = 0;
#ifdef SBC200
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
#else
					if(pgwBindCh->nDstGroup >= 0  &&  pgwBindCh->nDstGroup < MAX_SIP_GROUPS) 
					{
					 	pSipGroup= &g_sipGroup[pgwBindCh->nDstGroup];		
						nTotalPorts = o_list_size(&pSipGroup->InnerTrunk);
						if (g_globalrule.nPSTNCallForWarding == 1) //根据条件自动呼转
						{
							if (g_globalrule.nRemoteSipHeartBeat == 0)
							{
								if(g_sip4Call[pgwBindCh->nRemoteId].nSipCallOutFailedCount < g_globalrule.nInviteNoResponseTime)
								{
									//当前sip中继呼叫失败次数加1
									g_sip4Call[pgwBindCh->nRemoteId].nSipCallOutFailedCount++;
									printf("g_sip4Call[%d].nSipCallOutFailedCount = %d\n",pgwBindCh->nRemoteId, g_sip4Call[pgwBindCh->nRemoteId].nSipCallOutFailedCount);
								}
							}
						}
					}

					if (nTotalPorts == 1)	//当中继组中只有一个sip中继时不需要做备份
					{
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);	
					}
					else
					{
						NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
						NextStat(__LINE__,pgwBindCh,GWS_IN_CALL_IN);
						SetSIPTrunkEnable(pgwBindCh->nDstGroup,pgwBindCh->nRemoteId,FALSE);
						sprintf(szWarning,"WARNING:There may be a problem on this Siptrunk(%s),the backup one will be used.",g_sipAddrInfo[pgwCh->nCh].szRemoteAddr);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
					}
#endif
				}
				else				
				{

					if (g_globalrule.nPlayMusicToE1Enable == 1)
					{
						pgwBindCh = GetGwCh(pgwCh->nBindCh);
						if(pgwBindCh == NULL) 
						{
							NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
							break;
						}

						if (pgwCh->bIsRefer == true && pgwBindCh->bPlay_start == true)
						{
							CtiStopPlay(pgwBindCh->nCh);
							pgwBindCh->bPlay_start = false;
						}
						pgwCh->bIsRefer = false;
					}
					if(pgwCh->nState == GWS_OUT_WAIT_CALL_RESULT || pgwCh->nState == GWS_OUT_WAIT_CONNECT)
					{
						if(pgwBindCh && pgwBindCh->nCh)
							nEmCh = pgwBindCh->nCh - MAX_IP_CH;
						if(nEmCh >= 0)
						{
							//收到4xx重呼
							if(nPendindReason == CTI_PEND_IP_REMOTE_REJECTED 
								&& g_emParam.nRedial_4xx[nEmCh] > 0
								&& (pgwCh->nRedialTimes_4xx < g_emParam.nRedial_4xx[nEmCh]
								|| g_emParam.nRedial_4xx[nEmCh] == 6))
							{
								nAutodialFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);
								if(nAutodialFailureReason >= 400 && nAutodialFailureReason < 500)
								{
									pgwCh->dwRecvByeTime = 0;
									pgwCh->dwRecv4xxTime = GetRunCount();
									pgwCh->nRedialTimes_4xx++;
									pgwCh->bRedialState = TRUE;
									CtiHangup(pgwCh->nCh);
									NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_REDIAL);
									break;
								}
							}
							//收到bye重呼
							else if(nPendindReason == CTI_PEND_IP_REMOTE_CLOSED 
								&& g_emParam.nRedial_bye[nEmCh] > 0
								&& (pgwCh->nRedialTimes_bye < g_emParam.nRedial_bye[nEmCh]
								|| g_emParam.nRedial_bye[nEmCh] == 6))
							{
								pgwCh->dwRecv4xxTime = 0;
								pgwCh->dwRecvByeTime = GetRunCount();
								pgwCh->nRedialTimes_bye++;
								pgwCh->bRedialState = TRUE;
								CtiHangup(pgwCh->nCh);
								NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_REDIAL);
								break;
							}
						}
					}
					
					pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}

			break;	
		}
	case CTI_CALL_VOIP_SESSION_PROCEEDING:
	case CTI_CALL_WAIT_REMOTE_PICKUP:
	//case ...:	//其他表示回铃的状态
		//毫无疑问这是呼出端的状态
		if(pgwCh->nCallDir != CALL_OUT)
		{
			//is something wrong?
			//补救
			break;
		}

		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
		{//啥情况？
			if(pgwCh->nState != GWS_CALL_FINISHED
				&& pgwCh->nState != GWS_CALL_CLEAR
				)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			}
			break;
		}

		if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
		{
			pgwCh->nBindCh = -1;
			NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
			break;
		}

		if(pgwBindCh->ShadowCh && pgwBindCh->ShadowCh->bShadowCh && (CALL_IN == pgwBindCh->ShadowCh->nCallDir))
		{
			pgwBindCh = pgwBindCh->ShadowCh;
		}

		// +++Start+++ modified by ykf for DS-57785 收到180或者183的情况，由字段决定是否发生回铃音。
		/*根据 P-Early-Media 字段判断是否要播放回铃音。目前方案：
		(1).接收到183停止回铃音播放
		(2).接收到180根据字段判断是否播放回铃音
			被叫侧回的180消息中，如果带有P-Early-Media 而且参数值为sendrev或sendonly 则为被叫侧放回铃音（运营商放）；
 			被叫侧回的180消息中，如果没有带P-Early-Media 或者参数值为inactive则为主叫侧放回铃音（网关放）。*/
		if (g_globalrule.bIPSideRingBackAdapEnable)
		{
			if (CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwCh->nCh, NULL) == 1)
			{
				//判断字段 要放回铃音
				CtiSendTone(pgwCh->nBindCh,2);
			}
			else if (CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwCh->nCh, NULL) == 0)
			{
				CtiStopSendTone(pgwCh->nBindCh);
			}
		}
		//++end+++ modified by ykf for DS-57785

		/*++start++ add by fangbo for OS-12416, 这里需要检测下对方发送过来的是否是180还是183 */
		if (g_globalrule.bPstnToIpCustomRingBack)
		{
			CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwCh->nCh, &pgwCh->nRec18xCode);

			if (pgwBindCh->bPlayRingBackStart && pgwCh->nRec18xCode == 183)
				CtiStopPlay(pgwBindCh->nCh);
		}
		/*++end++ add by fangbo for OS-12416 */

		if (g_ShaihaoConfig.nEnable && pgwCh->nState == GWS_OUT_WAIT_CONNECT) //已经收到过之前的180或者183，并且开启了筛号，认为是筛号自环功能。不自环也会发送CPG消息！
		{
			if (pgwBindCh->nChType == CTI_ISUP_CH)
			{
				//这里收到第二个、第三个180，181,182,183才会进来！
				int n18x = SsmGetKB(pgwCh->nCh);

				if (n18x == 181)
				{
					SsmIsupSendCpg(pgwBindCh->nCh, 0x01); //提示-彩铃
				}
				else if (n18x == 182)
				{
					SsmIsupSendCpg(pgwBindCh->nCh, 0x02); //进展-回铃音
				}
				else if (n18x == 183)
				{
					SsmIsupSendCpg(pgwBindCh->nCh, 0x03); //带内信息或适当的码型现在可用-彩铃回铃音以外的情况
				}
				
			}
			else if (pgwBindCh->nChType == CTI_ISDN_USER_CH || pgwBindCh->nChType == CTI_ISDN_NET_CH)
			{
				//发送一条自定义非SETUP消息（NOTIFY）：08 02 80 01 6e 27 01 81

				unsigned char msu[100] = "";
				msu[0] = 0x01;
				msu[1] = 0x81;

				CtiSetIsdnParameter(pgwBindCh->nCh, 0x6e, 0x27, msu, 2);
			}
		}

		if(pgwCh->nState == GWS_OUT_WAIT_CALL_RESULT)
		{
			if (nDriverState == CTI_CALL_WAIT_REMOTE_PICKUP)	//收到的非183消息，此时网关需要判断是否需要向数字端发送回铃音
			{
				if (g_globalrule.bIpSideRingBackEnable)
				{
					pgwBindCh->nRcv183Msg = 1;
				}

#if defined(SBC_500)
				if (g_globalrule.nRecv180sendTone == 1)   //开启接收180发送回铃音 mod by fangbo for DS-65799
				{
					pgwBindCh->bSendRingType = 1;
				}
				else
#endif
				{
					pgwBindCh->bSendRingType = 0;
				}
			}
			else
			{
				pgwBindCh->bSendRingType = 1;
			}
			
			/*+++start+++ add by fangbo for DS-56310, 2017-08-30 */
			for (int i = 0; i < g_nMaxCh; i++)
			{
				PGWCH pwgTempCh = GetGwCh(i);
				if (pwgTempCh == NULL)
					continue;

				//查找与IP通道相同Call_ID的IP通道
				if (pwgTempCh->nChType == CTI_SIP_CH && !strcmp(pgwCh->szCall_ID, pwgTempCh->szCall_ID))
				{
					if (pwgTempCh->nCh != pgwCh->nCh && pgwBindCh->nChType == CTI_ISUP_CH)
					{
						PGWCH pwgTempBindCh = GetGwCh(pwgTempCh->nBindCh);
						if (pwgTempBindCh == NULL)
							continue;
						
						CtiSetIsupParameter(pgwBindCh->nCh, 0x06, 0x12, pwgTempBindCh->nLength, pwgTempBindCh->ucACMContent);

						pwgTempBindCh->nLength = 0;
						memset(pwgTempBindCh->ucACMContent, 0, sizeof(pwgTempBindCh->ucACMContent));

						break;
					}
				}
			}
			/*+++end+++ add by fangbo for DS-56310, 2017-08-30 */
			
			pgwBindCh->nTone = -1;
			
#if defined(SH_SUPPORT) && (defined(SBC200) || defined(SBC60))	//SBC支持筛号需要执行以下代码
			if (!pgwCh->bCallTest && g_ShaihaoConfig.nEnable && InCallerWhiteList(pgwBindCh->szCallerId)) //外呼之后立即启动筛号
			{
				DWORD dwCodec = 0;
				DWORD dwPayloadValue = 0;
				SsmGetRTPPayload(pgwCh->nCh, &dwCodec, &dwPayloadValue);
				pgwCh->nCurrPayload = dwCodec;
				pgwCh->nRtpPayload = dwPayloadValue;
				
				if (pgwCh->nCurrPayload == -1 || pgwCh->nRtpPayload == -1) //can not get payload,shaihao will maybe fail！
				{
					pgwCh->nCurrPayload = 8;
					pgwCh->nRtpPayload = 8;
					LogWrite(LOG_INFO,"ERROR: sbc can not get payload,shaihao will maybe fail!\n");
				}
				
				//RTP转发规则，只转发来话RTP流（IP被叫来话），源端口号和目的端口号相同：6000+pgwBindCh->nCh*2
				if (pgwBindCh->nCh < 256) //SR500最大支持512路筛号，小于256的，用前一半OCT去筛号，大于256的用后一片OCT去筛号
				{
					if (pgwCh->nCurrPayload == 8 || pgwCh->nCurrPayload == 0)	//alaw，或者ualw，直接转发到50000或者50002端口处理，不再经过oct转码！
					{
						LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
								pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 50000, 50000, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + (pgwBindCh->nCh+256) * 4, 6000 + (pgwBindCh->nCh+256) * 4, 1, __LINE__);
						SsmSetForwardFlag(pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 50000, 50000, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + (pgwBindCh->nCh+256) * 4, 6000 + (pgwBindCh->nCh+256) * 4, 1);
					}
					else
					{
						LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
								pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000 + pgwBindCh->nCh * 4, 6000 + pgwBindCh->nCh * 4, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + pgwBindCh->nCh * 4, 6000 + pgwBindCh->nCh * 4, 1, __LINE__);
						SsmSetForwardFlag(pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000 + pgwBindCh->nCh * 4, 6000 + pgwBindCh->nCh * 4, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + pgwBindCh->nCh * 4, 6000 + pgwBindCh->nCh * 4, 1);
					}
				}
				else
				{
					if (pgwCh->nCurrPayload == 8 || pgwCh->nCurrPayload == 0)	//alaw，或者ualw，直接转发到50000或者50002端口处理，不再经过oct转码！
					{
						LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
								pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 50002, 50002, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + (pgwBindCh->nCh + 256 + 256) * 4 + 4096, 6000 + (pgwBindCh->nCh + 256 + 256) * 4 + 4096, 1, __LINE__);
						SsmSetForwardFlag(pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 50002, 50002, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + (pgwBindCh->nCh + 256 + 256) * 4 + 4096, 6000 + (pgwBindCh->nCh + 256 + 256) * 4 + 4096, 1);
					}
					else
					{
						LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
								pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 1, __LINE__);
						SsmSetForwardFlag(pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 1);
					}
				}

				//应该等到对方回铃了，才真正开始筛号
				NextStat(__LINE__,pgwCh,GWS_OUT_START_SHAIHAO); //开始回铃筛号
			}
			else
			{
				NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CONNECT);
			}
#else
			NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CONNECT);
#endif
			NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_RING);
		}
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
		//如果绑定通道已经setkb过了，那么再发送180或者183！
		if (pgwBindCh->nState == GWS_IN_WAIT_OUT_CONNECT)
		{
			pgwBindCh->nTone = -1;
			CtiStopPlay(pgwBindCh->nCh);
			if (nDriverState == CTI_CALL_WAIT_REMOTE_PICKUP)	//收到180，再发送180.
			{
				CtiSetKB(pgwBindCh->nCh,1);
				LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwBindCh->nCh, __LINE__);
			}
			else if (nDriverState == CTI_CALL_VOIP_SESSION_PROCEEDING)
			{
				if(g_sip4Call[pgwBindCh->nInSIPTrunkIndex].bSend180And183 == 1)
				{
					CtiSetKB(pgwBindCh->nCh, 1);   //180
					LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwBindCh->nCh, __LINE__);
				}
				CtiSetKB(pgwBindCh->nCh, 3);    //183
				LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwBindCh->nCh, __LINE__);
			}
		}
#else
		//数字网关 ip to ip
		if (pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
		{
			//如果绑定通道已经setkb过了，那么再发送180或者183！
			if (pgwBindCh->nState == GWS_IN_WAIT_OUT_CONNECT)
			{
				if (nDriverState == CTI_CALL_WAIT_REMOTE_PICKUP)	//收到180，再发送180.
				{
					CtiSetKB(pgwBindCh->nCh,1);
				}
				else if (nDriverState == CTI_CALL_VOIP_SESSION_PROCEEDING)
				{
					if(g_sip4Call[pgwBindCh->nInSIPTrunkIndex].bSend180And183 == 1)
						CtiSetKB(pgwBindCh->nCh, 1);
					CtiSetKB(pgwBindCh->nCh, 3);
				}
			}
		}
#endif
		if (g_bSetCatchNumber)
		{
			if (strstr(pgwCh->szCallerId,g_szCatchNumber)!= NULL 
				|| strstr(pgwCh->szCalledId, g_szCatchNumber) != NULL
				)
			{
				SsmSetRTPCatchPort(nCh); //找到指定的抓包号码
			}
		}

		//在等待远端摘记情况下，开启录音
		if (g_bEnableRec && g_RecState == ID_STATE_CONNECTED && g_RecMode == 0)	//开启录音，且开启了回铃或振铃时录音
		{
				if (!pgwCh->bRecording)
				{
					//发送新呼叫命令，并通知网卡驱动开启当前通道的转发
					NEWCALL_CMD newcall_cmd;

					SsmGetRTPPayload(pgwCh->nCh, &newcall_cmd.dwPayloadValue, &newcall_cmd.dwPayloadDetail);

					//判断当前语音流是否已打开，如果未打开，则在通话时再启动录音！
					if (newcall_cmd.dwPayloadValue == (DWORD)-1)
					{
						break;  //这里不启动录音,等通话时再启动！
					}

#if defined(SBC_500) ||defined(SBC60)
					if(pgwCh->nCallDir != CALL_IN) //SBO500 只录来话方向即可
					{
						break;
					}
#else
					//数字网关 ip to ip
					if (pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
					{
						if(pgwCh->nCallDir != CALL_IN) //SBO500 只录来话方向即可
						{
							break;
						}
					}
#endif
					//如果该通道之前的命令没有得到完整的响应，但是马上就要录音了，放弃重发！
					pgwCh->bRecording = TRUE;

					newcall_cmd.CmdId = ID_GS_NEWCALL;
					pgwCh->dwRecCSeq = NEXTSEQ(pgwCh->dwRecCSeq);
					newcall_cmd.CSeq = pgwCh->dwRecCSeq;
					newcall_cmd.dwSerial = g_dwSerial;
					strcpy(newcall_cmd.szToken, g_szToken);
					newcall_cmd.dwSipCh = pgwCh->nCh;
#if defined(SBC_500)  ||defined(SBC60)
					newcall_cmd.dwCallDir = 2;
#else
					//数字网关 ip to ip
					if (pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
					{
						newcall_cmd.dwCallDir = 2;
					}
					else
					{
						newcall_cmd.dwCallDir = pgwCh->nCallDir;
					}	
#endif
					strcpy(newcall_cmd.szSIPTrunk, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
					strcpy(newcall_cmd.szCallerID, pgwCh->szCallerId);
					strcpy(newcall_cmd.szCalleeID, pgwCh->szCalledId);
					#ifndef MARVELL_LINUX
						SMGRec_htonl((PUCHAR)&newcall_cmd, ID_GS_NEWCALL);
					#endif
					SendRecCmd((PUCHAR)&newcall_cmd, sizeof(newcall_cmd));
					LogWrite(LOG_INFO,"send ID_GS_NEWCALL ch %d line:%d",pgwCh->nCh, __LINE__);
					//通知网卡驱动，该通道进行RTP转发！
					LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 3, __LINE__);
					SsmSetForwardFlag(pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 3); //同时转发来去话

					//备份请求消息，在RecManagerTick里重发
					pgwCh->nLastCmdBufferLen = sizeof(newcall_cmd);
					memcpy(pgwCh->ucLastCmdBuffer, (PUCHAR)&newcall_cmd, pgwCh->nLastCmdBufferLen);
				}
		}
		break;
	case CTI_CALL_RINGING:	//振铃状态

		if (g_bSetCatchNumber)
		{
			if (strstr(pgwCh->szCallerId, g_szCatchNumber) != NULL
				|| strstr(pgwCh->szCalledId, g_szCatchNumber) != NULL
				)
			{
				SsmSetRTPCatchPort(nCh); //找到指定的抓包号码
			}
		}

#if defined(SBC_500)
		//++start++  add by fangbo for DS-65799, 2018-11-15 sbo接收到180发送回铃音给对方
		if (g_globalrule.nRecv180sendTone == 1 && pgwCh->nCallDir == CALL_IN)
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}

			Sleep(90);  //这里延迟90ms 主要是等183发送给呼入端，语音需要先开启才能发送回铃音 否则回铃音会播放失败
			CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwBindCh->nCh, &pgwBindCh->nRec18xCode);
			if (pgwBindCh->nRec18xCode == 180 && pgwCh->bPlayRingBackStart == false)
			{
				pgwCh->bPlayRingBackStart = false;
				if (0 != CtiStopPlay(pgwCh->nCh))
				{
					LogWrite(LOG_ERROR, "CtiStopPlay failed! line %d", __LINE__);
				}

				pgwCh->nTone = IVR_Echo_Ring;
				if (play_voice(pgwCh, TIPELEM_EchoRing))  //呼入端发回铃音
				{
					pgwCh->bPlayRingBackStart = true;
				}
				else
				{
					LogWrite(LOG_ERROR, "play_voice failed! bPlayRingBackStart = %d, line %d", pgwCh->bPlayRingBackStart, __LINE__);
				}
				pgwCh->nTipFileType = TIPELEM_EchoRing;
			}
		}
		//++end++  add by fangbo for DS-65799, 2018-11-15 sbo接收到180发送回铃音给对方
#endif
		
		//在振铃情况下，开启录音
		if (g_bEnableRec && g_RecState == ID_STATE_CONNECTED && g_RecMode == 0)	//开启录音，且开启了回铃或振铃时录音
		{
			if (!pgwCh->bRecording)
			{

				//发送新呼叫命令，并通知网卡驱动开启当前通道的转发
				NEWCALL_CMD newcall_cmd;

				SsmGetRTPPayload(pgwCh->nCh, &newcall_cmd.dwPayloadValue, &newcall_cmd.dwPayloadDetail);
				//判断当前语音流是否已打开，如果未打开，则在通话时再启动录音！
				if (newcall_cmd.dwPayloadValue == (DWORD)-1)
				{
					break;  //这里不启动录音,等通话时再启动！
				}

				pgwBindCh = GetGwCh(pgwCh->nBindCh);

#if defined(SBC_500) || defined(SBC60)
				if (pgwCh->nCallDir != CALL_IN) //SBO500 只录来话方向即可
				{
					break;
				}
#else		
				if (pgwBindCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
				{
					if (pgwCh->nCallDir != CALL_IN) //SBO500 只录来话方向即可
					{
						break;
					}
				}
#endif

				//如果该通道之前的命令没有得到完整的响应，但是马上就要录音了，放弃重发！
				pgwCh->bRecording = TRUE;

				newcall_cmd.CmdId = ID_GS_NEWCALL;
				pgwCh->dwRecCSeq = NEXTSEQ(pgwCh->dwRecCSeq);
				newcall_cmd.CSeq = pgwCh->dwRecCSeq;
				newcall_cmd.dwSerial = g_dwSerial;
				strcpy(newcall_cmd.szToken, g_szToken);
				newcall_cmd.dwSipCh = pgwCh->nCh;
#if defined(SBC_500) ||defined(SBC60)
				newcall_cmd.dwCallDir = 2;
#else
				if (pgwBindCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
					newcall_cmd.dwCallDir = 2;
				else
					newcall_cmd.dwCallDir = pgwCh->nCallDir;
#endif
				strcpy(newcall_cmd.szSIPTrunk, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
				strcpy(newcall_cmd.szCallerID, pgwCh->szCallerId);
				strcpy(newcall_cmd.szCalleeID, pgwCh->szCalledId);
				
				#ifndef MARVELL_LINUX
					SMGRec_htonl((PUCHAR)&newcall_cmd, ID_GS_NEWCALL);
				#endif
				SendRecCmd((PUCHAR)&newcall_cmd, sizeof(newcall_cmd));
				LogWrite(LOG_INFO,"send ID_GS_NEWCALL ch %d line:%d",pgwCh->nCh, __LINE__);
				//通知网卡驱动，该通道进行RTP转发！
				LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 3, __LINE__);
				SsmSetForwardFlag(pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 3); //同时转发来去话

				//备份请求消息，在RecManagerTick里重发
				pgwCh->nLastCmdBufferLen = sizeof(newcall_cmd);
				memcpy(pgwCh->ucLastCmdBuffer, (PUCHAR)&newcall_cmd, pgwCh->nLastCmdBufferLen);
			}
		}



		break;
	case CTI_CALL_TALKING:	//进入通话中
		pgwBindCh = GetGwCh(pgwCh->nBindCh);
		if(pgwBindCh != NULL && pgwCh->nCallDir == CALL_OUT)
		{
			if(pgwBindCh == NULL)
			{//啥情况？
				if(pgwCh->nState != GWS_CALL_FINISHED
					&& pgwCh->nState != GWS_CALL_CLEAR)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}

				break;
			}

			if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
			{
				pgwCh->nBindCh = -1;
				NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
				break;
			}

			if(pgwBindCh->ShadowCh && pgwBindCh->ShadowCh->bShadowCh && (CALL_IN == pgwBindCh->ShadowCh->nCallDir))
			{
				pgwBindCh = pgwBindCh->ShadowCh;
			}

			if (pgwCh->nState != GWS_HOLD_ON && pgwBindCh->nCallRoleChange != 1 && pgwBindCh->nState != GWS_IN_CONNECTED)
			{
				//NextStat(__LINE__, pgwBindCh, GWS_IN_SEND_PICKUP);
				NextStat(__LINE__, pgwBindCh, GWS_IN_CONNECTED);
			}
			else
			{
				NextStat(__LINE__, pgwBindCh, GWS_IN_CONNECTED);
			}

			iter2 = g_cdrInfo.find(pgwBindCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szAcktime, "%04u-%02u-%02u %02u:%02u:%02u.%03u",
					st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
			}

			if (g_globalrule.nPlayHoldMusicToE1Enable == 1)
			{
				/* off-hold */
				if (pgwCh->nState == GWS_HOLD_ON && pgwBindCh->nState == GWS_IN_CONNECTED)
				{
					CtiStopPlay(pgwBindCh->nCh);
					pgwBindCh->bPlay_start = false;
				}
			}

			if (pgwBindCh->nTone != -1 && !pgwBindCh->bPlay_stop)
			{
				pgwBindCh->nTone = -1;
				CtiStopPlay(pgwBindCh->nCh);
			}
			
			NextStat(__LINE__,pgwCh,GWS_OUT_CONNECTED);
			pgwCh->bRedialState = FALSE;
			if (g_globalrule.bIpSideRingBackEnable)
			{
				CtiStopSendTone(pgwBindCh->nCh);//数字端停止向对方发送回铃音
			}

			if (g_globalrule.bSmgPstn2IpRecv180to183StopTone && pgwBindCh->bPlayRingBackStart)
			{
				CtiStopSendTone(pgwBindCh->nCh);//数字端停止向对方发送回铃音
				pgwBindCh->bPlayRingBackStart = false;
			}

			/*++start++ add by fangbo for OS-12416, 2018-07-25 */
			if (g_globalrule.bPstnToIpCustomRingBack && pgwBindCh->bPlayRingBackStart)
			{
				if(!CtiStopPlay(pgwBindCh->nCh))
				{
					pgwBindCh->bPlayRingBackStart = false;
				}
			}
			/*++end++ add by fangbo for OS-12416, 2018-07-25 */

			if (g_globalrule.nPlayMusicToE1Enable == 1)
			{
				if (pgwCh->bIsRefer && pgwBindCh->bPlay_start == true)
				{
					CtiStopPlay(pgwBindCh->nCh);
					pgwBindCh->bPlay_start = false;
				}
				pgwCh->bIsRefer = false;
			}

#if defined(SBC_500)
			//++start++  add by fangbo for DS-65799, 2018-11-15 sbo接收到180发送回铃音给对方
			//进入通话后停止呼入侧的回铃音
			if (g_globalrule.nRecv180sendTone == 1 && pgwBindCh->bPlayRingBackStart == true)
			{
				if (!CtiStopPlay(pgwBindCh->nCh)) //呼入侧停止回铃音
				{
					pgwBindCh->bPlayRingBackStart = false;
				}
				else
				{
					LogWrite(LOG_ERROR, "CtiStopPlay failed! line %d", __LINE__);
				}
			}
			//++end++  add by fangbo for DS-65799, 2018-11-15 sbo接收到180发送回铃音给对方
#endif
		}
		else if((pgwCh->nCallDir == CALL_IN) && (pgwCh->nCallinHold))
		{
			if (g_globalrule.nPlayHoldMusicToE1Enable == 1)
			{
				/* off-hold */
				if (pgwCh->nState == GWS_HOLD_ON && pgwBindCh!= NULL && pgwBindCh->nState == GWS_OUT_CONNECTED)
				{
					CtiStopPlay(pgwBindCh->nCh);
					pgwBindCh->bPlay_start = false;
				}
			}
			NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);
		}

		//看看这个ip通道是否是需要抓包的通道
		if (g_bSetCatchNumber)
		{
			if (strstr(pgwCh->szCallerId, g_szCatchNumber) != NULL
				|| strstr(pgwCh->szCalledId, g_szCatchNumber) != NULL
				)
			{
				SsmSetRTPCatchPort(nCh);//找到指定的抓包号码
			}
		}


		//在进入通话情况下，开启录音
		if (g_bEnableRec && g_RecState == ID_STATE_CONNECTED && (g_RecMode == 1 || g_RecMode == 0))	//开启录音，且开启了通话时录音
		{
			if (!pgwCh->bRecording)
			{

#if defined(SBC_500) ||defined(SBC60)
				if (pgwCh->nCallDir != CALL_IN) //SBO500 只录来话方向即可
				{
					break;
				}
#else
				if (pgwBindCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
				{
					if (pgwCh->nCallDir != CALL_IN) //SBO500 只录来话方向即可
					{
						break;
					}
				}
#endif

				//如果该通道之前的命令没有得到完整的响应，但是马上就要录音了，放弃重发！
				pgwCh->bRecording = TRUE;
				//发送新呼叫命令，并通知网卡驱动开启当前通道的转发
				NEWCALL_CMD newcall_cmd;
				newcall_cmd.CmdId = ID_GS_NEWCALL;
				pgwCh->dwRecCSeq = NEXTSEQ(pgwCh->dwRecCSeq);
				newcall_cmd.CSeq = pgwCh->dwRecCSeq;
				newcall_cmd.dwSerial = g_dwSerial;
				strcpy(newcall_cmd.szToken, g_szToken);
				newcall_cmd.dwSipCh = pgwCh->nCh;
#if defined(SBC_500) ||defined(SBC60)
				newcall_cmd.dwCallDir = 2;   //IP-->IP
#else
				if (pgwBindCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
					newcall_cmd.dwCallDir = 2;   //IP-->IP
				else
					newcall_cmd.dwCallDir = pgwCh->nCallDir;
#endif
				strcpy(newcall_cmd.szSIPTrunk, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
				strcpy(newcall_cmd.szCallerID, pgwCh->szCallerId);
				strcpy(newcall_cmd.szCalleeID, pgwCh->szCalledId);
				SsmGetRTPPayload(pgwCh->nCh, &newcall_cmd.dwPayloadValue, &newcall_cmd.dwPayloadDetail);
				#ifndef MARVELL_LINUX
					SMGRec_htonl((PUCHAR)&newcall_cmd, ID_GS_NEWCALL);
				#endif
				SendRecCmd((PUCHAR)&newcall_cmd, sizeof(newcall_cmd));
				LogWrite(LOG_INFO,"send ID_GS_NEWCALL ch %d line:%d",pgwCh->nCh, __LINE__);
				//通知网卡驱动，该通道进行RTP转发！
				LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 3, __LINE__);
				SsmSetForwardFlag(pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 3); //同时转发来去话

				//备份请求消息，在RecManagerTick里重发
				pgwCh->nLastCmdBufferLen = sizeof(newcall_cmd);
				memcpy(pgwCh->ucLastCmdBuffer, (PUCHAR)&newcall_cmd, pgwCh->nLastCmdBufferLen);
			}
		}
		
		if(pgwCh->nCallDir == CALL_IN)
		{
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				DWORD dwCodec,dwPayloadValue;
				pCdrInfo = (PCDRINFO)iter2->second;
				SsmGetRTPPayload(pgwCh->nCh, &dwCodec, &dwPayloadValue);
				sprintf(pCdrInfo->szCallerCodec,"%u",dwPayloadValue);
				
				SsmGetRTPPayload(pgwCh->nBindCh, &dwCodec, &dwPayloadValue);
				sprintf(pCdrInfo->szCalleeCodec,"%u",dwPayloadValue);
			}
		}
		pgwCh->dwTalkingStartTime = GetRunCount();//记录通话开始时间
		break;

	case CTI_CALL_REFER:
		{
			//开关开启
			if((1 == g_globalrule.nPlayMusicToE1Enable) && 
			   ((GWS_OUT_CONNECTED == pgwCh->nState) || (GWS_IN_CONNECTED == pgwCh->nState) || (GWS_HOLD_ON == pgwCh->nState)))
			{
				if(pgwCh->nChType == CTI_SIP_CH)
				{
					pgwBindCh = GetGwCh(pgwCh->nBindCh);
					if(pgwBindCh == NULL) 
					{
						NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
						break;
					}

					pgwCh->bIsRefer = true;
					if (pgwBindCh->bPlay_start == true)
						CtiStopPlay(pgwBindCh->nCh);

					pgwBindCh->nTone = IVR_Refer;
					pgwBindCh->bPlay_start = play_voice(pgwBindCh, TIPELEM_Refer);
					if (!pgwBindCh->bPlay_start)
					{
						LogWrite(LOG_ERROR, "play_voice refer failed! bPlay_start = %d, line %d", pgwBindCh->bPlay_start, __LINE__);
					}
					pgwBindCh->nTipFileType = TIPELEM_Refer;
				}
			}
		}
		break;
	case CTI_CALL_STANDBY:	//空闲	
		if (pgwCh->nCallDir != -1) //还未清理过！
		{
			//这是这几个状态，需要先进入finish
			if (pgwCh->nState != GWS_IDLE
				&& pgwCh->nState != GWS_WAIT_TO_IDLE
				&& pgwCh->nState != GWS_CALL_CLEAR
				&& pgwCh->nState != GWS_CALL_FINISHED
				&& pgwCh->nState != GWS_UNUSABLE
				&& pgwCh->nState != GWS_OUT_WAIT_POLICY
				&& pgwCh->nState != GWS_OUT_WAIT_REGISTER
				&& pgwCh->nState != GWS_OUT_WAIT_HANGUP
				&& pgwCh->nState != GWS_OUT_MAKE_CALL
				&& pgwCh->nState != GWS_OUT_WAIT_CALL_RESULT
				&& pgwCh->nState != GWS_OUT_WAIT_REDIAL)
			{
				//自己需要一个finish动作，clear动作和对方需要进入清理状态！然后自己直接切到idle状态。
				pgwCh->nFinRsn = FIN_RSN_STATE_IDLE;
				NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				//执行finish
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);

				//执行clear
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);
			}
			else if (pgwCh->nState == GWS_CALL_FINISHED)	//已经是finish，也需要执行掉
			{
				//执行finish
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);

				//执行clear
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);
			}
			else if (pgwCh->nState == GWS_CALL_CLEAR) //已经是clear需要执行掉。
			{
				//执行clear
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);
			}
		}
		
		if (g_nListenCh == pgwCh->nCh)	//IP通道被监听状态，检查是否为被通道空闲了，如果已空闲，那么重新监听。
		{
			CtiSetListener(g_nListenCh, FALSE, "", LISTENER_PORT, g_callMonitorConditons.nMonitorEth);
			//+++START+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
			g_nListenCh = -1;
			//发个停止监听命令给客户端，让客户端退出
			struct sockaddr_in addr_listen;
			memset(&addr_listen, 0, sizeof(addr_listen));
			addr_listen.sin_family = AF_INET;
			addr_listen.sin_addr.s_addr = inet_addr(g_szListenAddr);
			addr_listen.sin_port = htons(LISTENER_PORT);
			char data[4];
			memset(data, 0, sizeof(data));
			data[0] = 0x15;
			data[1] = 0x16;
			data[2] = 0x17;
			if (sendto(g_skSendData, data, 3, 0, (struct sockaddr*)&addr_listen, sizeof(struct sockaddr_in)) < 0)
			{
				LogWrite(LOG_WARNING, "send data to %s failed,ErrCode = %d!", g_szListenAddr, WSAGetLastError());
			}
			//+++END+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
		}

		//其他通道，不管出于何种状态，都要切到idle！
		if(pgwCh->nState != GWS_OUT_WAIT_POLICY && pgwCh->nState != GWS_OUT_WAIT_REGISTER 
			&& pgwCh->nState != GWS_OUT_WAIT_HANGUP && pgwCh->nState != GWS_OUT_MAKE_CALL
			&& pgwCh->nState != GWS_OUT_WAIT_CALL_RESULT && pgwCh->nState != GWS_OUT_WAIT_REDIAL)
		{
			CtiSetBindFlag(pgwCh->nCh, FALSE);
			NextStat(__LINE__, pgwCh, GWS_IDLE);
		}
		break;
	case CTI_CALL_VOIP_CALL_ON_HOLD:
		pgwCh->nCallinHold = 1;

		if (g_globalrule.nPlayHoldMusicToE1Enable == 1)
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh == NULL) break;
			
			CtiStopPlay(pgwBindCh->nCh);
			pgwBindCh->bPlay_start = false;
			pgwBindCh->nTone = IVR_Refer;
			pgwBindCh->bPlay_start = play_voice(pgwBindCh, TIPELEM_Refer);
			if (!pgwBindCh->bPlay_start)
			{
				LogWrite(LOG_ERROR, "play_voice refer failed! bPlay_start = %d, line %d", pgwBindCh->bPlay_start, __LINE__);
			}

			pgwBindCh->nTipFileType = TIPELEM_Refer;
		}
		
		NextStat(__LINE__,pgwCh,GWS_HOLD_ON); 
		break;
	case CTI_CALL_LOCKED:	//此处是IP远端做呼叫转移时的处理逻辑
		{
			if((GWS_OUT_CONNECTED == pgwCh->nState) || (GWS_IN_CONNECTED == pgwCh->nState) || (GWS_HOLD_ON == pgwCh->nState))
			{
				if(pgwCh->nChType == CTI_SIP_CH)
				{
					pgwBindCh = GetGwCh(pgwCh->nBindCh);
					if(pgwBindCh == NULL) break;
					CtiTalkWith(pgwCh->nCh,pgwBindCh->nCh);
					//把IP端作为呼出，TDM端作为呼入
					NextCallDir(__LINE__,pgwCh,CALL_OUT);
					NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CALL_RESULT);
					NextCallDir(__LINE__,pgwBindCh,CALL_IN);
					NextStat(__LINE__,pgwBindCh,GWS_IN_WAIT_OUT_CALL);
					
					pgwBindCh->nCallRoleChange = 1;

					if (g_globalrule.bIpSideRingBackEnable)
					{
						CtiSendTone(pgwBindCh->nCh,2);//数字端向对方发送回铃音
					}

					/*++start++ add by fangbo for OS12416, 2018-07-25 */
					if (g_globalrule.bPstnToIpCustomRingBack)
					{
						pgwCh->nTone = IVR_Echo_Ring;
						if (play_voice(pgwBindCh, TIPELEM_EchoRing))
						{
							pgwBindCh->bPlayRingBackStart = true;
						}
						else
						{
							LogWrite(LOG_ERROR, "play_voice failed! bPlayRingBackStart = %d, line %d", pgwBindCh->bPlayRingBackStart, __LINE__);
						}
						pgwBindCh->nTipFileType = TIPELEM_EchoRing;
					}
					/*++end++ add by fangbo for OS12416, 2018-07-25 */
				}
			}
		}
		
		break;
	default:
		break;
	}

}
//+++START+++  added by gb for DS-41330 针对某一地区的呼叫（区分区号，运营商）进行时间限制
int  IPHandleCallInTimeCheck(char *pCalledId)
{

	char szForbiddencode[10];
	int nCustomer = 0;
	int nLeftTime = 0;
	char szAreacode[64];
	char szForbiddenInfo[64];
	char szSubKey[64];
	char *token;
	char* pSafe=NULL;
	int nNum,temp,i;
	int nTimeLimitflag = 0;
	
	if(g_stForbiddenFlag.nCount > 0)
	{
		memset(szForbiddencode,0,10);
		InForbiddenTime(pCalledId, szForbiddencode, &nCustomer);
		fCloseCfgA(SMG_CH_CONFIG_FILE);
		for(i = 0; i < g_stForbiddenFlag.nCount; i++)
		{
			memset(szSubKey,0,64);
			memset(szForbiddenInfo,0,64);
			wsprintf(szSubKey,"ForbiddenTimeStr%d",i);
			GetPrivateProfileString("FORBIDDENTIME",szSubKey,"",szForbiddenInfo,64,SMG_CH_CONFIG_FILE); 
			if(strlen(szForbiddenInfo) < 0)
			{
				continue;
			}
			
			token = strtok_r(szForbiddenInfo,",",&pSafe);
			if(token)
			{
				strcpy(szAreacode,token);
				nNum = atoi(token);
				token = strtok_r(NULL, ",", &pSafe);
				if (token)
				{
					temp = atoi(token);
					token = strtok_r(NULL, ",", &pSafe);
				}
			}
			if(nCustomer == temp && (strcmp(szAreacode,szForbiddencode) == 0))
			{
				nLeftTime = g_ForbiddenTime[nNum].dwLeftTime[temp];
				if(nLeftTime <= 0)
				{
					nTimeLimitflag = 1;
				}
				break;
			}
		}
	}
	return nTimeLimitflag;
}
//+++END+++  added by gb for DS-41330 针对某一地区的呼叫（区分区号，运营商）进行时间限制

//IP处理呼入的通道

void IPHandleCallInCh(PGWCH pgwCh)
{
	int nActiveState;
	PGWCH pgwBindCh = NULL;
	PGWCH pgwIPCh = NULL;
	char szcmd[256] = {0};
	int nPcm = -1;
	int nTs = -1;
	DWORD dwTime = 0;
	DWORD ulAddr;
	char szRemoteAddr[4][MAX_REMOTE_ADDRESS_LENGTH] = {0};
	char szFrSrcSiptrunkAddr[MAX_REMOTE_ADDRESS_LENGTH] = "";
	int nRemotePort;
	int nLocalPort;
	char szAreaCode[64] = {0};
	char szWarning[256] = {0};
	char szEndReason[16];
	int nFinishReason = 0;
	DWORD dwCurrentTime;
	SYSTEMTIME st;
	PCDRINFO pCdrInfo = NULL;
	map<string,PSIPRESOURCE>::iterator iter;
	map<string,PUSERINFO>::iterator iter3;
	PSIPRESOURCE pTmp = NULL;
	PVos11KeyInfo pVos11KeyInfo = NULL;
	//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
	map<int, PCDRINFO>::iterator iter2;
	//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21
	//+++STRAT+++  added by gb for DS-41130 增加限时
	int nTimeLimitflag;
	int nLoop;
	//+++END+++  added by gb for DS-41130 增加限时
	int nIPId = 0;
	//+++START+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
	int nPstnProvider = 0;	//电话运营商 
	//+++END+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28

	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_IN_CALL_IN:	//有呼叫呼入，需要绑定呼出通道呼出
		{
			bool bDstIsGroup = FALSE;
			int nDstGroup;
			int nDstPort;
			int PortsNum;
			int nIsForbidden;
			int nSrcGroup;
			bool bSrcIsGroup;
			int nLineType = LINE_TYPE_TDM;
			char szCallerId[256];
			char szTmpCallerId[PHONE_NO_LENGTH];
			char szTmpCalledId[PHONE_NO_LENGTH];
			char szCalledIdBuf[PHONE_NO_LENGTH] = {0};    // 用于IP->PSTN禁呼使用
			char szOriginalCalledID[PHONE_NO_LENGTH] = {0};
			int nRouteRslt = -1;
			char szMatchDial[256] = {0};
			int nFirstRule;
			BOOL bExistSecId = FALSE;
			//+++START+++added by gb for DS-40287 实现sip中继组的并发限制
			int nForbidden = 0;
			int nCallInResource = 0;
			int nDstPcmId = -1;
			char szDstPcmId[10] = {0};
			int nLength = 0;
			char szCallerResult[PHONE_NO_LENGTH] = {0};
			char szCalledResult[PHONE_NO_LENGTH] = {0};
			char szUsertoUserTemp[512]={0}; 
			//int nCallOutResource = 0;
			//+++END+++added by gb for DS-40287 实现sip中继组的并发限制
			int nForbiddenArea = 0;
			int nRstFlg = 0;
			BOOL bCallerResult = FALSE;
			
			pgwCh->dwSend183Start = GetTickCount();//added by lqf for VOS软交换发送183延时
			gettimeofday(&pgwCh->StartTime, NULL);
			if (g_bEnableCDR && g_globalrule.nEnablePolicy)
			{//联正达CDR
				BOOL bNeedInsert = FALSE;

				iter2 = g_cdrInfo.find(pgwCh->nCh);
				if (iter2 != g_cdrInfo.end())
				{
					pCdrInfo = (PCDRINFO)iter2->second;
					if (pCdrInfo->nState != 2)
					{
						pCdrInfo = (PCDRINFO)iter2->second;
					}
					else
					{
						pCdrInfo = new CDRINFO;
						bNeedInsert = TRUE;
					}
				}
				else
				{
					pCdrInfo = new CDRINFO;
					bNeedInsert = TRUE;
				}
				memset(pCdrInfo, 0, sizeof(CDRINFO));

				GetLocalTime(&st);
				sprintf(pCdrInfo->szStarttime, "%04u-%02u-%02u %02u:%02u:%02u.%03u",
					st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
				pCdrInfo->nEndReason = 3;
				pCdrInfo->nEnddirection = 1;
				if (bNeedInsert)
				{
					g_cdrInfo.insert(pair<int, PCDRINFO>(pgwCh->nCh, pCdrInfo));
				}
			}
			CtiGetCallerId(pgwCh->nCh,pgwCh->szCallerId,g_globalrule.nSIPGetCallerIdPlace);	//获取主叫号码
			CtiGetPhoNumStr(pgwCh->nCh,pgwCh->szCalledId,g_globalrule.nSIPCalledIdPalce);	//获取被叫号码
			CtiGetUsertoUserInfo(pgwCh->nCh, szUsertoUserTemp);  //获取user to user 字段
			pgwCh->szUsertoUserInfo[0] = g_globalrule.ucUUIProtocolDiscriminator;
			strncpy(&(pgwCh->szUsertoUserInfo[1]), szUsertoUserTemp, strlen(szUsertoUserTemp));
#if defined(SMG3064_MO)
			if (CtiIpGetMessageFieldA(pgwCh->nCh,"dstpcmid",szDstPcmId,&nLength) >= 0)
			{
				nDstPcmId=atoi(szDstPcmId);
				pgwCh->nDstPcmId=nDstPcmId;
			}	
#endif
			/*++start++ add by fangbo for OS-10085, 2017-06-05 对主被叫号码进行url解码处理 */
			int nCallerIdSize = strlen(pgwCh->szCallerId);
			int nCalledIdSize = strlen(pgwCh->szCalledId);
			URLDecode(pgwCh->szCallerId, nCallerIdSize, szCallerResult, PHONE_NO_LENGTH);
			URLDecode(pgwCh->szCalledId, nCalledIdSize, szCalledResult, PHONE_NO_LENGTH);
			sprintf(pgwCh->szCallerId, "%s", szCallerResult);
			sprintf(pgwCh->szCalledId, "%s", szCalledResult);
			/*++end++ add by fangbo for OS-10085, 2017-06-05 对主被叫号码进行url解码处理 */

			//过滤掉主被叫号码的空格
			FilterBlank(pgwCh->szCallerId);
			FilterBlank(pgwCh->szCalledId);
			//记录变换前的主被叫号码
			strcpy(pgwCh->szOriginalCallerID,pgwCh->szCallerId);
			strcpy(pgwCh->szOriginalCalledID,pgwCh->szCalledId);
#if defined(SMG2060L) || defined(P1010) || defined(SMG3016)
#else
			if(g_bTrialVer && g_nExpireTime <= 0)
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				strcpy(szWarning,"ERROR:Authorization has expired!");
				WriteRunInfo("ErrorData",szWarning,0);
				WriteRunInfo("warning.log",szWarning,1);
				break;
			}
#endif
			nLocalPort = CtiGetLocalPortFromRequestURI(pgwCh->nCh);
			strcpy(pgwCh->szCall_ID, CtiIPGetCallerId(pgwCh->nCh));
			GetRemoteAddr(pgwCh->nCh,szRemoteAddr[0],&nRemotePort);
			if (IsIpv6(szRemoteAddr[0]))
			{
				sprintf(pgwCh->szRemoteAddr,"[%s]:%d",szRemoteAddr[0],nRemotePort);
			}
			else
			{
				sprintf(pgwCh->szRemoteAddr,"%s:%d",szRemoteAddr[0],nRemotePort);
			}
#ifndef UNIWAY_FR

#if defined(P1010) || defined(UNIWAY_MO) || defined(UMG4EM)
			int soltNum = CtiGetSlotNum();
			if(szRemoteAddr[1] != NULL && (soltNum >= 0 && soltNum < 8))
				sprintf(pgwCh->szRemoteAddr,"%s:%d",szRemoteAddr[1],nRemotePort);
#endif
			pgwCh->nRemoteId = FindSIPTrunk(szRemoteAddr[0], nRemotePort, nLocalPort, &nSrcGroup);
			pgwCh->nSipAccountIndex = GetSipAccountIndexByUsername(pgwCh->szCalledId);
			if(pgwCh->nRemoteId >= 0 && pgwCh->nSipAccountIndex >= 0)
				nSrcGroup = 0;
#endif
			pgwCh->nInSIPTrunkIndex = pgwCh->nRemoteId;
			if(nSrcGroup == -1)
			{//远端地址不是注册服务器，或者被叫号码不在SIP账号列表内，当做路由失败
				//先查找SIP坐席
				pgwCh->nRemoteId = GetSIPTrunkByName(pgwCh->szCallerId);
				nSrcGroup = GetGroupIndex(pgwCh->szCallerId);

				LogWrite(LOG_INFO, "func %s line %d: pgwCh->szCallerId=%s,pgwCh->nRemoteId=%d,nSrcGroup=%d", 
					__func__, __LINE__, pgwCh->szCallerId, pgwCh->nRemoteId,nSrcGroup);

				if (pgwCh->nRemoteId != -1)
				{
					LogWrite(LOG_INFO, "func %s line %d: g_sip4Call[pgwCh->nRemoteId=%d].bSIPAgent=%d, g_sip4Call[pgwCh->nRemoteId=%d].bRegistered=%d", 
						__func__, __LINE__, pgwCh->nRemoteId, g_sip4Call[pgwCh->nRemoteId].bSIPAgent, pgwCh->nRemoteId, g_sip4Call[pgwCh->nRemoteId].bRegistered);
				}


				if(pgwCh->nRemoteId != -1 && g_sip4Call[pgwCh->nRemoteId].bSIPAgent 
					&& g_sip4Call[pgwCh->nRemoteId].bRegistered)
				{
					pgwCh->nInSIPTrunkIndex = pgwCh->nRemoteId;

					//如果IP地址不匹配，照样走失败流程
					//这个就算校验了，不用再发407那么麻烦
					char host[64] = {0};
					sprintf(host, "%s",szRemoteAddr[0]);
					if(strstr(g_sip4Call[pgwCh->nRemoteId].szIPAddress, host) == NULL)
					{
						pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						sprintf(szWarning, "ERROR:Can't find this ip(reg client addr=%s,remote=%s) in sip user or call in resource reach max !", g_sip4Call[pgwCh->nRemoteId].szIPAddress, host);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
						break;
					}
				}
				else
				{
					//再查找VOS账号
					pgwCh->nRemoteId = GetSIPTrunkByNameFromVosinfo(pgwCh->szCallerId);
#ifndef UNIWAY_FR
					nSrcGroup = GetVosGroupIndex();
#endif
					LogWrite(LOG_INFO, "func %s line=%d,pgwCh->szCallerId=%s,pgwCh->nRemoteId=%d,nSrcGroup=%d", __func__, __LINE__ ,pgwCh->szCallerId, pgwCh->nRemoteId,nSrcGroup);
					if(pgwCh->nRemoteId != -1 && nSrcGroup != -1)
					{
						pgwCh->nInSIPTrunkIndex = pgwCh->nRemoteId;
						char host[64];
						sprintf(host, "%s",szRemoteAddr[0]);
						pVos11KeyInfo = GetPVos11KeyInfo(pgwCh->szCallerId);
						if(pVos11KeyInfo == NULL || (pVos11KeyInfo != NULL && pVos11KeyInfo->bRegistered
							&& strstr(pVos11KeyInfo->szIPAddress,host) == NULL))
						{
							pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
							sprintf(szWarning, "ERROR:Can't find this ip(reg client addr=%s,remote=%s) in sip user or call in resource reach max !", g_sip4Call[pgwCh->nRemoteId].szIPAddress, host);
							WriteRunInfo("ErrorData",szWarning,0);
							WriteRunInfo("warning.log",szWarning,1);
							break;
						}
					}
					else
					{
						pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						sprintf(szWarning,"ERROR:Can't find this ip(%s) in siptrunk or the calls from this trunk reach maximum number of call-in resource!", pgwCh->szRemoteAddr);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
						break;
					}
				}
			}
	#if defined(SMG3064_MO)
			if (nSrcGroup == 0) //3064容灾 等于1 呼转使用
			{
				if (CtiIpGetMessageFieldA(pgwCh->nCh,"dstpcmid",szDstPcmId,&nLength) >= 0)
				{
					nDstPcmId=atoi(szDstPcmId);
					pgwCh->nDstPcmId=nDstPcmId;
				}	
			}	
	#endif
			SIPTRUNKPARAM stSipTrunkParam;
			memset(&stSipTrunkParam, 0, sizeof(SIPTRUNKPARAM));
			stSipTrunkParam.bSendRel = g_sip4Call[pgwCh->nRemoteId].bSendRel;
			stSipTrunkParam.bEnableSipSessionExpires = g_sip4Call[pgwCh->nRemoteId].bEnableSipSessionExpires;
			stSipTrunkParam.nSipSessionExpiresMin = g_sip4Call[pgwCh->nRemoteId].nSipSessionExpiresMin;
			stSipTrunkParam.nSipSessionExpires = g_sip4Call[pgwCh->nRemoteId].nSipSessionExpires;
			stSipTrunkParam.bInviteAddToContent = g_sip4Call[pgwCh->nRemoteId].bInviteAddToContent;
			strncpy(stSipTrunkParam.szSipInviteToContent, g_sip4Call[pgwCh->nRemoteId].szSipInviteToContent, MAX_NAME_LENGTH);
			CtiSetParam(pgwCh->nCh, g_sip4Call[pgwCh->nRemoteId].nIndex, g_sip4Call[pgwCh->nRemoteId].nSendDTMFType, g_sip4Call[pgwCh->nRemoteId].nFaxMode, (void *)&stSipTrunkParam);
#ifdef SBO2000_MO
			if (CtiIpGetMessageFieldA(pgwCh->nCh,"Sbo2000srctrunkip",szFrSrcSiptrunkAddr,&nLength) >= 0)
			{
				if(nLength-2 >= 0 && szFrSrcSiptrunkAddr[nLength-2] == '\r')
					szFrSrcSiptrunkAddr[nLength-2] = '\0';
				for(int i=0; i<MAX_SIP_TRUNKS; i++)
				{
					if(strcmp(g_szFrSipTrunkAddr[i],szFrSrcSiptrunkAddr) == 0)
					{
						CtiSetParam(pgwCh->nCh, g_sip4Call[pgwCh->nRemoteId].nIndex, g_sip4Call[pgwCh->nRemoteId].nSendDTMFType, g_nFrFaxmode[i], (void *)&stSipTrunkParam);
						break;
					}
				}
			}
#endif
			SYSTEMTIME systime;
			GetTime(&systime);
			if(g_sip4Call[pgwCh->nRemoteId].unWorkTimeSpan4Ip > 0 && g_sip4Call[pgwCh->nRemoteId].unWorkTimeSpan4Ip <= 3)
			{
				int j;
				for(j = 0; j < g_sip4Call[pgwCh->nRemoteId].unWorkTimeSpan4Ip; j++)
				{
					if(InTimeSpan(systime,g_sip4Call[pgwCh->nRemoteId].tsWork4Ip[j]))
					{
						break;
					}
				}
				if (j == g_sip4Call[pgwCh->nRemoteId].unWorkTimeSpan4Ip)
				{
					LogWrite(LOG_ERROR,"This time %.2d:%.2d:%.2d is not in the range of worktime!",systime.wHour,systime.wMinute,systime.wSecond);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					sprintf(szWarning,"NOTICE:This time %.2d:%.2d:%.2d is not in the range of worktime of siptrunk(%s)!",systime.wHour,systime.wMinute,systime.wSecond,pgwCh->szRemoteAddr);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					break;
				}
			}
			nIPId = g_sip4Call[pgwCh->nRemoteId].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[pgwCh->nRemoteId].nIPId;
			CtiSetChIPId(pgwCh->nCh, nIPId, g_sip4Call[pgwCh->nInSIPTrunkIndex].nPortId, g_sip4Call[pgwCh->nRemoteId].nSipTransportProtocol, g_sip4Call[pgwCh->nRemoteId].bUseSrtpInOffer,
				g_sip4Call[pgwCh->nRemoteId].bIms, g_sip4Call[pgwCh->nRemoteId].szOutBoundAddr, g_sip4Call[pgwCh->nRemoteId].nOutBoundPort);
			g_nChNumOnEth[nIPId]++;
			if (g_globalrule.bEthResource && g_nChNumOnEth[nIPId]>g_globalrule.nEthResourceNum)
			{
				pgwCh->nFinRsn = FIN_RSN_SIPTRUNK_NORESOURCE;
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			if(g_nGatewayType == GATEWAY_TYPE_ANALOG)
				bSrcIsGroup = false;
			else
				bSrcIsGroup = true;
			nLineType = LINE_TYPE_IP;
			nFirstRule = g_globalrule.nIPToTelFirstRule;

			//判断被叫号码前缀，是否需要发送180，需要在号码变换前
			pgwCh->bSend180byPrefix = NeedSend180byCalledIdPrefix(pgwCh->szCalledId, g_szSend180Prefix, g_bSendSipMsg183);
			LogWrite(LOG_INFO,"ch(chid=%04d, chid=%04d, Send180byPrefix=%d, CALLED_ID=%s, 180Prefix=%s, SendSipMsg183=%d, nsrcsiptrunkgroup=%d\n",
				pgwCh->nCh,
				pgwCh->nBindCh,
				pgwCh->bSend180byPrefix,
				pgwCh->szCalledId,
				g_szSend180Prefix,
				g_bSendSipMsg183,
				pgwCh->nsrcsiptrunkgroup
			);
			//路由规则与号码变换规则，按配置顺序执行
			if(nFirstRule == ROUTE_FIRST)
			{
				strcpy(szTmpCallerId,pgwCh->szCallerId);
				strcpy(szTmpCalledId,pgwCh->szCalledId);
				
				//+++start+++ add by fangbo for DS-51830, 2017-02-15
				strncpy(szCalledIdBuf, szTmpCalledId, sizeof(szCalledIdBuf));  //用于后面IP->PSTN禁呼
				//+++start+++ add by fangbo for DS-51830, 2017-02-15
			}
			else
			{
				if (g_nGatewayType == GATEWAY_TYPE_DIGIT)
				{
					char szSecondCallerID[256] = {0};
					CtiGetPhoNumStr(pgwCh->nCh,szSecondCallerID,!g_globalrule.nSIPCalledIdPalce);
					if (strlen(szSecondCallerID) > 0 && strcmp(szSecondCallerID,pgwCh->szCalledId))
					{
						bExistSecId = TRUE;
					}
				}
				//+++start+++ mod by fangbo for DS-51830, 2017-02-15
				if (g_nEnableAreaCodePriority == 0)    //号码变换后  默认
				{
					//号码变换前先判断号码是否在号码变换保留池中
					bCallerResult = CheckPhoneNoReserve(pgwCh->szCallerId, CALL_IPTOPSTN, DIR_CALLER);
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
						if (!bCallerResult)	 //不在保留池中需要号码变换
						{
							TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											pgwCh->szCallerId,pgwCh->szCalledId,"",
											szTmpCallerId,DIR_CALLER,LINE_TYPE_OTHER,bExistSecId);
						}
						else
							strncpy(szTmpCallerId, pgwCh->szCallerId, PHONE_NO_LENGTH);
					
						TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											pgwCh->szCallerId,pgwCh->szCalledId,"",
											szTmpCalledId,DIR_CALLEE,LINE_TYPE_OTHER,bExistSecId);
#else
						if (!bCallerResult)	 //不在保留池中需要号码变换
						{
							TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											pgwCh->szCallerId,pgwCh->szCalledId,"",
											szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
						}
						else
							strncpy(szTmpCallerId, pgwCh->szCallerId, PHONE_NO_LENGTH);
						
						TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											pgwCh->szCallerId,pgwCh->szCalledId,"",
											szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
#endif			
					//+++start+++ add by fangbo for DS-51830, 2017-02-15
					strncpy(szCalledIdBuf, szTmpCalledId, sizeof(szCalledIdBuf));  //用于后面IP->PSTN禁呼
					//+++start+++ add by fangbo for DS-51830, 2017-02-15

					AreaCodeSet(szTmpCalledId);
					fieldCalledAddPrefix(szTmpCalledId, sizeof(szTmpCalledId));
					/* ++start++ add by fangbo for DS-49079 2016-10-09 */
					if (g_LocalCalledAddAreaCode)
					{
						LocalCalledAddAreaCode(szTmpCallerId, szTmpCalledId);
					}
					/* ++end++ add by fangbo for DS-49079 2016-10-09 */

					if(g_bIsAddAreaCode)
					{
						InAddCallAreaNumber(szTmpCalledId, DIR_CALLEE);
					}
				}
				else
				{//号码变换前先添加区号
					char szTemCallerId[256] = {0};
					char szTemCalledId[256] = {0};
					strncpy(szTemCallerId,pgwCh->szCallerId, sizeof(szTemCallerId));
					strncpy(szTemCalledId,pgwCh->szCalledId, sizeof(szTemCalledId));

					if(g_bIsAddAreaCode)
					{
						InAddCallAreaNumber(szTemCalledId, DIR_CALLEE);
					}
	
					AreaCodeSet(szTemCalledId);
					fieldCalledAddPrefix(szTemCalledId, sizeof(szTemCalledId));
					/* ++start++ add by fangbo for DS-49079 2016-10-09 */
					if (g_LocalCalledAddAreaCode)
					{
						LocalCalledAddAreaCode(szTemCallerId, szTemCalledId);
					}
					/* ++end++ add by fangbo for DS-49079 2016-10-09 */

					bCallerResult = CheckPhoneNoReserve(szTemCallerId, CALL_IPTOPSTN, DIR_CALLER);
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
					if (!bCallerResult)
					{
						TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											szTemCallerId,szTemCalledId,"",
											szTmpCallerId,DIR_CALLER,LINE_TYPE_OTHER,bExistSecId);
					}
					else
						strncpy(szTmpCallerId, szTemCallerId, PHONE_NO_LENGTH);
					
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											szTemCallerId,szTemCalledId,"",
											szTmpCalledId,DIR_CALLEE,LINE_TYPE_OTHER,bExistSecId);
#else
					if (!bCallerResult)
					{
						TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											szTemCallerId,szTemCalledId,"",
											szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
					}
					else
						strncpy(szTmpCallerId, szTemCallerId, PHONE_NO_LENGTH);

					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											szTemCallerId,szTemCalledId,"",
											szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
#endif
				}
				strcpy(szCallerId,pgwCh->szCallerId);
				//+++end+++ mod by fangbo for DS-51830, 2017-02-15
			}
			//记录变换后的号码
			strcpy(pgwCh->szCallerID,szTmpCallerId);
			strcpy(pgwCh->szCalledID,szTmpCalledId);
			//+++START+++added by gb for DS-40287 实现sip中继组的并发限制
			nForbidden = 0;
			if(nSrcGroup < MAX_SIP_GROUPS  &&  nSrcGroup > -1) //合法的sip中继组编号
			{
				if(g_sipGroup[nSrcGroup].nCallInResource  != 0)	
				{
					nCallInResource = GetSipGrroupCallInResource(nSrcGroup);
					if(nCallInResource >= g_sipGroup[nSrcGroup].nCallInResource )
					{
						nForbidden =  1;
						pgwCh->nFinRsn = FIN_RSN_SIPTRUNK_NORESOURCE;
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						sprintf(szWarning,"ERROR:Call form this sip trunk group(%d) reach maximum number of call-in resource (remoteaddr:%s)!", nSrcGroup, pgwCh->szRemoteAddr);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
						break;
					}
				}
			}
			//+++END+++added by gb for DS-40287 实现sip中继组的并发限制
			
			//+++START+++added by gb for DS-39720 根据规则禁呼被叫号码
			nIsForbidden = 0;
			if(nSrcGroup < MAX_SIP_GROUPS  &&  nSrcGroup > -1) //合法的sip中继组编号
			{
				//判断某个sip 中继组是否开启禁呼功能，并添加了禁呼规则
				if(g_SipGroupForbiddenInfo.nSipGroupForbidden[nSrcGroup])
				{
					if((pgwCh->szCalledId  != NULL)  && (pgwCh->szCallerId  != NULL)) 
					{
						if(g_SipGroupForbiddenInfo.nSipGroupForbiddenCunt[nSrcGroup] > 0)
						{
							nIsForbidden = InForbiddenSipGroup(pgwCh->szCalledId,nSrcGroup,0);
						}
						if(nIsForbidden != 1)
						{
							if(g_SipGroupForbiddenInfo.nSipGroupForbiddenCallerCunt[nSrcGroup] > 0)
							{
								nIsForbidden = InForbiddenSipGroup(pgwCh->szCallerId,nSrcGroup,1);
							}
						}
					}
				}
			}
			//+++END+++added by gb for DS-39720 根据规则禁呼被叫号码
			CtiGetPhoNumStr(pgwCh->nCh,szOriginalCalledID,!g_globalrule.nSIPCalledIdPalce);
			
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
			LogWrite(LOG_INFO,"ch(chid=%04d, chid=%04d, goto IP2IPROUTE line %d\n",pgwCh->nCh, pgwCh->nBindCh, __LINE__);
			goto IP2IPROUTE;
#endif

			//数字网关加入sbc功能需设置ip to ip路由优先还是ip to pstn路由优先
			if (g_globalrule.nFirstIPtoIPRoute == 1 && g_nIPtoIPMaxChNum > 0)
			{
				LogWrite(LOG_INFO,"ch(chid=%04d, chid=%04d, goto IP2IPROUTE line %d\n",pgwCh->nCh, pgwCh->nBindCh, __LINE__);
				goto IP2IPROUTE;
			}
			else
			{
				LogWrite(LOG_INFO,"ch(chid=%04d, chid=%04d, goto IP2PSTNROUTE line %d\n",pgwCh->nCh, pgwCh->nBindCh, __LINE__);
				goto IP2PSTNROUTE;
			}

IP2PSTNROUTE:
			//++start++ add by fangbo for DS-51830, 2017-02-15
			if (g_nEnableAreaCodePriority == 0)      //默认 号码变换后添加区号
			{
				nForbiddenArea = InForbiddenArea(szCalledIdBuf);
			}
			else
			{//号码变换前添加区号
				nForbiddenArea = InForbiddenArea(pgwCh->szCalledId);  //号码变换前 用原始被叫号码
			}
			//++end++ add by fangbo for DS-51830, 2017-02-15

			//客户业务系统要控制呼叫
			//added by zhahaobing for DS-57810
			if(g_nIsSetCallCtl > 0 && pgwCh->nIsLoadCallCtl <= 0)
			{
				//转换通话开始时间,DS-57810
				SYSTEMTIME st;
				GetLocalTime(&st);
				sprintf(pgwCh->BeginTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
						st.wYear,
						st.wMonth,
						st.wDay,
						st.wHour,
						st.wMinute,
						st.wSecond,
						st.wMilliseconds);
				pthread_mutex_lock(&mutexCDRbuf);
				g_ncallCtlPGWCH.push_back(pgwCh->nCh);//互斥		
				pthread_mutex_unlock(&mutexCDRbuf);
				NextStat(__LINE__, pgwCh, GWS_IN_WAIT_HTTPPOST_SERVER);
				break;
			}
			nRstFlg = 0;
			nRouteRslt = RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,szOriginalCalledID,&nDstGroup,&bDstIsGroup,nLineType, &nRstFlg);
			nRouteRslt = 0;
			nDstGroup = 0;
			if(nRouteRslt == -1 || nIsForbidden == 1 || nForbiddenArea || IPHandleCallInTimeCheck(pgwCh->szCalledId) == 1)
			{//路由失败

				if (g_globalrule.nFirstIPtoIPRoute == 0 && g_nIPtoIPMaxChNum > 0)
				{
					LogWrite(LOG_INFO,"ch(chid=%04d, chid=%04d, goto IP2IPROUTE line %d\n",pgwCh->nCh, pgwCh->nBindCh, __LINE__);
					goto IP2IPROUTE;
				}
				
				if(g_nGatewayType == GATEWAY_TYPE_ANALOG)
				{
					pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}
				else
				{//数字通道没有直接对应关系
					//所有的对应全靠路由表实现
					pgwCh->nBlkFinInfo = nRstFlg;
					pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
					if(nLineType == LINE_TYPE_IP)
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
					}
					else
					{
						CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
					}
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					if(nRouteRslt == -1)
					{
						sprintf(szWarning,"ERROR:Route failed, please check the configuration of 'IP->PSTN' route (remoteaddr:%s)!",pgwCh->szRemoteAddr);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
					}
					break;
				}
				
			}
			if(g_nGatewayType == GATEWAY_TYPE_ANALOG)
			{//模拟网关FXS口业务
				//如果是端口组，则从组内找到符合的端口
				if(nRouteRslt == 0)
				{
					if(bDstIsGroup)
					{
						nDstPort = FindTDMPortFromGroup(nDstGroup);
						if(nDstPort == -1)
						{
							pgwCh->nFinRsn = FIN_RSN_FIND_PORT_FROM_GROUP_FAILED;
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
							break;
						}

					}
					else 
					{
						pgwCh->nFinRsn = FIN_RSN_FIND_PORT_FROM_GROUP_FAILED;
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						nDstPort = nDstGroup;
					}
				}

				//如果是端口，处理端口该有的业务
				//无条件呼转
				if(strlen(g_tdmports[nDstPort].szUnconditionalFwd) > 0)
				{
					char szSIPCalledId[256];
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											pgwCh->szCallerId,pgwCh->szCalledId,"",
											szTmpCallerId,DIR_CALLER,nLineType,FALSE);
					if(GetSIPCalledId(GetGwCh(g_tdmports[nDstPort].nAppId),szTmpCallerId,g_tdmports[nDstPort].szUnconditionalFwd,szSIPCalledId) == -1)
					{
						pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Busy,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						break;	
					}
					CtiIpInitiateTransfer(pgwCh->nCh,szSIPCalledId);
					pgwCh->nFinRsn = FIN_RSN_UNCONDITION_TRANSFER;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_CallFwd,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;	
				}
				//免打扰
				if(g_tdmports[nDstPort].bDntDistrubt)
				{
					pgwCh->nFinRsn = FIN_RSN_DNT_DISTRUBT;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;	
				}
				pgwBindCh = GetGwCh(g_tdmports[nDstPort].nAppId);
				if(pgwBindCh == NULL)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;	
				}
				//已经被使用
				if(pgwBindCh->nState != GWS_IDLE)
				{
					if(g_tdmports[nDstPort].bCallWaiting 
						&& (pgwBindCh->nState == GWS_OUT_CONNECTED || pgwBindCh->nState == GWS_IN_CONNECTED)
						&& g_tdmports[pgwBindCh->nPortIndex].nCallWaiter < 0	//没有人处在等待状态
						)
					{
						//进入呼叫等待
						pgwCh->nBindCh = pgwBindCh->nCh;
						g_tdmports[nDstPort].nCallWaiter = pgwCh->nCh;
						pgwCh->bCallWaiting = TRUE;
						NextStat(__LINE__,pgwCh,GWS_IN_SEND_RING);
						break;
					}
					else
					{//是否有遇忙转移
						if(strlen(g_tdmports[nDstPort].szBusyFwd) > 0)
						{
							char szSIPCalledId[256];
							TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
													pgwCh->szCallerId,pgwCh->szCalledId,"",
													szTmpCallerId,DIR_CALLER,nLineType,FALSE);
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_CallFwd,pgwCh->nCh);
							if(GetSIPCalledId(pgwBindCh,szTmpCallerId,g_tdmports[nDstPort].szBusyFwd,szSIPCalledId) == -1)
							{
								pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
								NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
								break;	
							}
							CtiIpInitiateTransfer(pgwCh->nCh,szSIPCalledId);
							pgwCh->nFinRsn = FIN_RSN_BUSY_TRANSFER;
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						}
						else
						{
							pgwCh->nFinRsn = FIN_RSN_STATE_BUSY;
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Busy,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						}
						break;	
					}
				}
				else
				{//如果是空闲，那就简单了
					pgwCh->nBindCh = pgwBindCh->nCh;
					pgwBindCh->nBindCh = pgwCh->nCh;
					pgwCh->bCallWaiting = FALSE;
					NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
				}
			}
			else
			{//数字网关，IP

				//清理IP通道之前绑定的数字通道
				if (pgwCh->nBindCh != -1)
				{
					pgwBindCh = GetGwCh(pgwCh->nBindCh);
					if (pgwBindCh != NULL)
					{
						NextStat(__LINE__, pgwBindCh, GWS_CALL_CLEAR);
					}
				}
				//呼入成功，允许占用资源
				if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
					sprintf(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr,"[%s]:%d",g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
				else
				{
					if(!g_sip4Call[pgwCh->nRemoteId].bSIPAgent)
					sprintf(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr,"%s:%d",g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
				else
					sprintf(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr,"%s",g_sip4Call[pgwCh->nRemoteId].szSAusername);
				}
				if (pgwCh->bHaveSipCallInResource) //绑定通道之前已占用过一个SIP呼入资源？不太可能吧
				{
					if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
					{
						pTmp = (PSIPRESOURCE)iter->second;
						if (pTmp)
						{
							if (pTmp->nSipInResource > 0)
							{
								pTmp->nSipInResource--;
							}
						}
					}
					pgwCh->bHaveSipCallInResource = FALSE;
				}

				//分配一个资源
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						pTmp->nSipInResource++;
					}
				}
				pgwCh->bHaveSipCallInResource = TRUE;
				pgwCh->nGroupIndex = nSrcGroup;

				int nCallOutCh = -1;
				/*if((nCallOutCh = (pgwCh->nDstPcmId==-1?FindPSTNChFromGroup(nDstGroup):CtiSearchIdleCallOutCh(0xc02,pgwCh->nDstPcmId))) == -1)
				{
					pgwCh->nDstGroup = nDstGroup;
					NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_RESOURCE);
					break;
				}*/
				nCallOutCh = MAX_IP_CH + pgwCh->nSipAccountIndex;

				//PCM未授权，不能呼叫
				/*int nPcm = GetPcmByCh(nCallOutCh);
				if(nPcm >= 0 && nPcm < MAX_PCM_NUM && g_pcmTrunk[nPcm].bAuthorizationState == FALSE)
				{
					pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					sprintf(szWarning,"ERROR:IP Call IN, PCM%d NO Authorization", nPcm);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					break;
				}*/

				pgwBindCh = GetGwCh(nCallOutCh);
				if(pgwBindCh->nState != GWS_IDLE)
				{
					//检查与EM通道绑定的IP通道是否在重呼中
					if(g_emParam.nRedialReceiveNewCall[nCallOutCh-MAX_IP_CH]
						&& pgwBindCh->nCallDir == CALL_IN 
						&& pgwBindCh->nState != GWS_IN_CONNECTED
						&& pgwBindCh->nBindCh != -1)
					{
						pgwIPCh = GetGwCh(pgwBindCh->nBindCh);
						if(pgwIPCh && pgwIPCh->bRedialState)
						{
							NextStat(__LINE__,pgwIPCh,GWS_CALL_FINISHED);
							pgwCh->nBindCh = nCallOutCh;
							NextStat(__LINE__,pgwCh,GWS_WAIT_STOP_REDIAL);
							break;
						}
					}

					pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}

				g_nCurUsedDGTCh++;	
				pgwCh->nBindCh = pgwBindCh->nCh;
				pgwBindCh->nBindCh = pgwCh->nCh;
				pgwBindCh->nInSIPTrunkIndex = pgwCh->nInSIPTrunkIndex;
			#ifdef B60L
				//将两个通道Talkwith
				CtiTalkWith(pgwCh->nCh, pgwCh->nBindCh);
			#endif
				CtiSetIPOctId(pgwCh->nCh, pgwCh->nBindCh);
				strcpy(pgwBindCh->szCall_ID, pgwCh->szCall_ID);
				//另一侧需要记录号码
				strcpy(pgwBindCh->szOriginalCallerID,pgwCh->szOriginalCallerID);
				strcpy(pgwBindCh->szOriginalCalledID,pgwCh->szOriginalCalledID);
				strcpy(pgwBindCh->szCallerID,pgwCh->szCallerID);
				strcpy(pgwBindCh->szCalledID,pgwCh->szCalledID);
				NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
			}
			if (pgwBindCh->nState != GWS_IDLE)
			{
				//NextStat(__LINE__, pgwCh, GWS_IN_WAIT_MAKE_CALL);
				//break;
			}
	
			NextStat(__LINE__,pgwBindCh,GWS_OUT_CONNECTED);
			CtiSetKB(pgwCh->nCh,1);
			CtiPickup(pgwCh->nCh);
			NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);

			//按中继RTP加密
			CtiSetChRtpEncrypt(pgwCh->nCh, g_sip4Call[pgwCh->nInSIPTrunkIndex].bRtpEnableEncrypt);

			if(g_globalrule.nFirstRingback)
			{
				if (0 == g_globalrule.nSend183Delay)
				{
					if (pgwCh->bSend180byPrefix == TRUE)
					{
						CtiSetKB(pgwCh->nCh,4);   //180
						LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwBindCh->nCh, __LINE__);
					}
					else
					{
						CtiSetKB(pgwCh->nCh,1);  //183
						LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwBindCh->nCh, __LINE__);
					}
				}
			}
			break;
IP2IPROUTE:
			BOOL bNoResource = FALSE;
			nRstFlg = 0;
			#if defined(SMG2060L) || defined(P1010) || defined(SMG3016)//数字网关支持SBC功能，SIP呼叫资源共享
				PSIPRESOURCE pTmp = NULL;
				int nCurRes = 0;
				
				if(g_bTrialVer && g_nExpireTime <= 0) //试用期剩余时间0，禁止ip to ip呼叫其他的正常
				{
					pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					strcpy(szWarning,"ERROR:Authorization has expired!");
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					break;
				}

				for(iter=g_mpSipResource.begin(); iter!=g_mpSipResource.end(); iter++)
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if(pTmp)
					{
						nCurRes += pTmp->nSipIptoIpOutResource;
					}
				}

				if(g_nIPtoIPMaxChNum > 0 && nCurRes >= g_nIPtoIPMaxChNum)
				{
					LogWrite(LOG_ERROR, "call reach max ip to ip resource at line %d!,nCurRes=%d,max=%d!",
						__LINE__,nCurRes,g_nIPtoIPMaxChNum);
					bNoResource = TRUE;
				}

			#endif

			if (bNoResource == TRUE || nIsForbidden == 1 || 
				(nRouteRslt = RouteRule(nSrcGroup, bSrcIsGroup, szTmpCallerId, szTmpCalledId, szOriginalCalledID,&nDstGroup,&bDstIsGroup,LINE_TYPE_OTHER,&nRstFlg)) == -1)
			{//路由失败
				pgwCh->nBlkFinInfo = nRstFlg;

				//数字网关加入sbc功能需设置ip to ip路由优先还是ip to pstn路由优先
				if (g_globalrule.nFirstIPtoIPRoute == 1)
				{
					LogWrite(LOG_INFO,"ch(chid=%04d, chid=%04d, goto IP2PSTNROUTE line %d\n",pgwCh->nCh, pgwCh->nBindCh, __LINE__);
					goto IP2PSTNROUTE;
				}

				pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
				if (nLineType == LINE_TYPE_IP)
				{
					CalcCallCnt(__LINE__, LINE_TYPE_IP, CNT_RouteFailed, pgwCh->nCh);
				}
				else
				{
					CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_RouteFailed, pgwCh->nCh);
				}
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				if(nRouteRslt == -1)
				{
					sprintf(szWarning,"ERROR:Route failed, please check the configuration of 'IP->IP' route (remoteaddr:%s)!",pgwCh->szRemoteAddr);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
				}
				break;
			}

			//呼入成功，允许占用资源
			if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
				sprintf(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr, "[%s]:%d", g_sip4Call[pgwCh->nRemoteId].szRemoteAddr, g_sip4Call[pgwCh->nRemoteId].nRemotePort);
			else
				sprintf(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr, "%s:%d", g_sip4Call[pgwCh->nRemoteId].szRemoteAddr, g_sip4Call[pgwCh->nRemoteId].nRemotePort);
			if (g_sip4Call[pgwCh->nRemoteId].bSIPAgent)
				sprintf(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr, "%s", g_sip4Call[pgwCh->nRemoteId].szSAusername);
			if (pgwCh->bHaveSipCallInResource) //绑定通道之前已占用过一个SIP呼入资源？不太可能吧
			{
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						if (pTmp->nSipInResource > 0)
						{
							pTmp->nSipInResource--;
						}
					}
				}
				pgwCh->bHaveSipCallInResource = FALSE;
			}

#if (defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)) && !defined(SMG3064_FR) 
			//+++START+++added by ykf for DS-54799 客户对sbo改号服务器的需求变更 2017/06/26
			if (g_bEnableCvr)
			{ 
				char szOldCalledId[PHONE_NO_LENGTH];
				memcpy(szOldCalledId, pgwCh->szCalledId, PHONE_NO_LENGTH);
				LogWrite(LOG_INFO, "Change Num start!");
				for (vector<NUM_CONVER>::iterator iter = g_vNumConver.begin();iter != g_vNumConver.end();iter++)
				{
					if (strcmp(iter->old_num, pgwCh->szCalledId) == 0)
					{
						memcpy(pgwCh->szCalledId, iter->new_num, PHONE_NO_LENGTH);
						g_vNumConver.erase(iter);
						break;
					}
					else
					{//兼容: 86XXXX 和 0086XXXX 是一样的
						char *pCalledId = pgwCh->szCalledId;
						//去掉字符串前面若干个 0 
						while (*(pCalledId++) == '0');
						pCalledId--;
						if (strcmp(iter->old_num, pCalledId) == 0)
						{
							memcpy(pgwCh->szCalledId, iter->new_num, PHONE_NO_LENGTH);
							g_vNumConver.erase(iter);
							break;
						}
					}
				}
				LogWrite(LOG_INFO, "Change Num end:%s -> %s\n", szOldCalledId, pgwCh->szCalledId);
			}
			//+++END+++added by ykf for DS-54799 客户对sbo改号服务器的需求变更 2017/06/26
#endif
			
			//分配一个资源
			if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
			{
				pTmp = (PSIPRESOURCE)iter->second;
				if (pTmp)
				{
					pTmp->nSipInResource++;
				}
			}
			pgwCh->bHaveSipCallInResource = TRUE;

			int nTrunkIndex = FindSIPTrunkFromGroup(nDstGroup,szTmpCalledId);
			if(nTrunkIndex < 0)
			{				
				if (nTrunkIndex == -2)
				{
					if (g_globalrule.bEnableTrunkHeart)
					{//开启中继心跳
						pgwCh->nFinRsn = FIN_RSN_MGCF_TRUNK_NO_ANS;
						CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						break;
					}
				}
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				if (g_globalrule.nFirstIPtoIPRoute == 1)
				{
					CalcCallCnt(__LINE__,LINE_TYPE_OTHER,CNT_NoResource,pgwCh->nCh);
				}
				else
				{
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				}
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}

			int nCallOutCh;
#if (defined(SBC200) || defined(SBC60)) && defined(SH_SUPPORT)//保持原3016-sr500通道对应关系，sbc筛号修改指定前0-511为呼入，512-1024为呼出
#if defined(SBC200)
			if((nCallOutCh = CtiSearchIdleCallOutCh(0x1100,0x04000200)) == -1)//指定查找512-1024间的空闲通道			
#else
			if((nCallOutCh = CtiSearchIdleCallOutCh(0x1100,0x00800040)) == -1)//指定查找64-128间的空闲通道				
#endif
#else
			if((nCallOutCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
#endif	
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}
			pgwBindCh = GetGwCh(nCallOutCh);
			if (pgwBindCh->bHaveSipCallOutResource) //绑定通道之前占用过一个SIP外呼资源？
			{
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						if (pTmp->nSipOutResource > 0)
						{
							pTmp->nSipOutResource--;
						}

						if (pgwBindCh->nChType == CTI_SIP_CH && pTmp->nSipIptoIpOutResource > 0)
						{
							pTmp->nSipIptoIpOutResource--;
						}
					}
				}
				pgwBindCh->bHaveSipCallOutResource = FALSE;
			}
			if (IsIpv6(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr))
				sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"[%s]:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);						
			else
				sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"%s:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);						
				
			if(g_sip4Call[nTrunkIndex].bSIPAgent)
				sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"%s",g_sip4Call[nTrunkIndex].szSAusername);
			pgwBindCh->nRemoteId = nTrunkIndex;
			pgwBindCh->nDstGroup = nDstGroup;
			pgwBindCh->nInSIPTrunkIndex = nTrunkIndex;
			pgwCh->nDstGroup = nDstGroup;
		
			pgwCh->nBindCh = pgwBindCh->nCh;
			pgwBindCh->nBindCh = pgwCh->nCh;

		#ifdef B60L
			//将两个通道Talkwith
			CtiTalkWith(pgwCh->nCh, pgwCh->nBindCh);
		#endif
			CtiSetIPOctId(pgwCh->nCh, pgwCh->nBindCh);
			NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
		
			NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
			NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CALL);

			//按中继RTP加密
			CtiSetChRtpEncrypt(pgwCh->nCh, g_sip4Call[pgwCh->nInSIPTrunkIndex].bRtpEnableEncrypt);

			if(g_globalrule.nFirstRingback)
			{
				if (0 == g_globalrule.nSend183Delay)
				{
					if (pgwCh->bSend180byPrefix == TRUE)
					{
						CtiSetKB(pgwCh->nCh,4);
						LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwCh->nCh, __LINE__);
					}
					else
					{
						CtiSetKB(pgwCh->nCh,1);
						LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwCh->nCh, __LINE__);
					}
				}
			}
		}
		break;
	case GWS_WAIT_STOP_REDIAL:
		pgwBindCh = GetGwCh(pgwCh->nBindCh);
		if(pgwBindCh && pgwBindCh->nState == GWS_IDLE)
		{
			pgwCh->nBindCh = -1;
			NextStat(__LINE__,pgwCh,GWS_IN_CALL_IN);
			break;
		}
		break;
	case GWS_IN_WAIT_OUT_CALL: 
		{
			//不断查询pengding原因，防止出现真正挂机
			if (CtiGetChState(pgwCh->nCh) == CTI_CALL_PENDING)
			{
				if (CtiGetPendingReason(pgwCh->nCh) != CTI_PEND_WaitBckStpMsg)
				{
					pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
					CalcCallCnt(__LINE__, LINE_TYPE_IP, CNT_RelCall, pgwCh->nCh);
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				}
			}
			break;	
		}
	case GWS_IN_WAIT_OUT_RESOURCE:
		{
			int nCallOutCh = -1;
			//不断查询pengding原因，防止出现真正挂机
			if (CtiGetChState(pgwCh->nCh) == CTI_CALL_PENDING)
			{
				if (CtiGetPendingReason(pgwCh->nCh) != CTI_PEND_WaitBckStpMsg)
				{
					pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
					CalcCallCnt(__LINE__, LINE_TYPE_IP, CNT_RelCall, pgwCh->nCh);
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					break;
				}
			}
			if(pgwCh->dwStateLastTime > g_globalrule.dwWaitForDigitResource)	//如果超过5秒钟还找不到空闲通道，则彻底没戏了
			{
				int i = pgwCh->nDstGroup;
				while(i >= 0 && g_pcmGroup[i].nBackupGroupId >= 0)
				{
					if(g_pcmGroup[i].nBackupGroupId == pgwCh->nDstGroup || !g_pcmGroup[i].bUsed)
						break;
					if((nCallOutCh = FindPSTNChFromGroup(g_pcmGroup[i].nBackupGroupId)) >= 0)
					{					
						pgwBindCh = GetGwCh(nCallOutCh);
						pgwCh->nBindCh = pgwBindCh->nCh;
						pgwBindCh->nBindCh = pgwCh->nCh;
						pgwBindCh->nInSIPTrunkIndex = pgwCh->nInSIPTrunkIndex;
						pgwCh->nDstGroup = g_pcmGroup[i].nBackupGroupId;
						CtiSetIPOctId(pgwCh->nCh, pgwCh->nBindCh);
						strcpy(pgwBindCh->szCall_ID, pgwCh->szCall_ID);

						NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
						g_nCurUsedDGTCh++;	
						if (pgwBindCh->nState != GWS_IDLE)
						{
							NextStat(__LINE__, pgwCh, GWS_IN_WAIT_MAKE_CALL);
							break;
						}
						NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
						NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CALL);
						break;
					}
					i = g_pcmGroup[i].nBackupGroupId;
				}
				if(nCallOutCh >= 0)
					break;

#if defined(SMG3016)||defined(SMG3064_MO)||defined(SMG2060L) || defined(P1010)
				if (g_globalrule.nEnableMonthTalkTime == 1 && g_globalrule.nPcmGroupEnableTalkTime[pgwCh->nGroupIndex] == 1)
					pgwCh->nFinRsn = FIN_RSN_FIND_PORT_BY_NAME_FAILED;
				else
#endif
				{
					pgwCh->nFinRsn = FIN_RSN_DIGIT_UNAVAILABLE_CH;
				}
				
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				sprintf(szWarning,"ERROR:Can't find an idle digital channel for call-out, siptrunk(%s)!",pgwCh->szRemoteAddr);
				WriteRunInfo("ErrorData",szWarning,0);
				WriteRunInfo("warning.log",szWarning,1);
				break;
			}
			if(g_nCurUsedDGTCh >= g_nMaxDGTCh) break;
			//if(pgwCh->dwStateLastTime % 200 == 0)
			{

				if((nCallOutCh = (pgwCh->nDstPcmId==-1?FindPSTNChFromGroup(pgwCh->nDstGroup):CtiSearchIdleCallOutCh(0xc02,pgwCh->nDstPcmId))) >= 0)
				{					
					pgwBindCh = GetGwCh(nCallOutCh);
					pgwCh->nBindCh = pgwBindCh->nCh;
					pgwBindCh->nBindCh = pgwCh->nCh;
					pgwBindCh->nInSIPTrunkIndex = pgwCh->nInSIPTrunkIndex;
					CtiSetIPOctId(pgwCh->nCh, pgwCh->nBindCh);
					strcpy(pgwBindCh->szCall_ID, pgwCh->szCall_ID);

					NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
					g_nCurUsedDGTCh++;	
					if (pgwBindCh->nState != GWS_IDLE)
					{
						NextStat(__LINE__, pgwCh, GWS_IN_WAIT_MAKE_CALL);
						break;
					}

					NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
					NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CALL);
					if(g_globalrule.nFirstRingback)
					{
						if (0 == g_globalrule.nSend183Delay)
						{
							if (pgwCh->bSend180byPrefix == TRUE)
							{
								CtiSetKB(pgwCh->nCh,4);
								LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwCh->nCh, __LINE__);
							}
							else
							{
								CtiSetKB(pgwCh->nCh,1);
								LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwCh->nCh, __LINE__);
							}
						}
					}
					break;
				}
			}
			break;
		}
	case GWS_IN_WAIT_MAKE_CALL:
		pgwBindCh = GetGwCh(pgwCh->nBindCh);
		if (pgwBindCh != NULL && pgwBindCh->nState == GWS_IDLE)
		{
			NextStat(__LINE__, pgwBindCh, GWS_OUT_MAKE_CALL);
			NextStat(__LINE__, pgwCh, GWS_IN_WAIT_OUT_CALL);
		}
		break;
	case GWS_IN_SEND_RING:		//呼入端需要发送振铃消息
		{
			int nSetRslt = -1;
			//各个通道按照自己的通道类型来回复
			if (pgwCh->bCallTest || pgwCh->nCallRoleChange == 1) //mod by fangbo for OS-12553, 2018-08-03
			{
				NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
				break;
			}
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)		
			if(g_sip4Call[pgwCh->nInSIPTrunkIndex].bSend180And183 == 1 && pgwCh->bSendRingType != 0)
			{
				nSetRslt = CtiSetKB(pgwCh->nCh, 1);
			}
			
			nSetRslt = CtiSetKB(pgwCh->nCh, (pgwCh->bSendRingType == 0)?1:3);
			pgwCh->bSendRingType = 0;
#else
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}

			//mod by fangbo for OS-10940
			//满足数字通道是ISUP通道, 并且ACM消息中CPS满足 no indication 或 subscnber free 
			if (g_nEnableCpg183180 == 2 && pgwBindCh->nChType == CTI_ISUP_CH && pgwCh->nIsCPSFor180Or183 == 4)
			{
				nSetRslt = CtiSetKB(pgwCh->nCh,4);	 //180
				LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwCh->nCh, __LINE__);
			}
			else if (g_nEnableCpg183180 == 2 && pgwBindCh->nChType == CTI_ISUP_CH && pgwCh->nIsCPSFor180Or183 == 1)
			{
				nSetRslt = CtiSetKB(pgwCh->nCh,1);   //183
				LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwCh->nCh, __LINE__);
			}
			else
			{
				if (pgwCh->bSend180byPrefix == TRUE)
				{
					nSetRslt = CtiSetKB(pgwCh->nCh,4);	 //180
					LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwCh->nCh, __LINE__);
					
					if(g_globalrule.nSend180and183 > 0)
					{//DS-63537 added by zhahaobing
						CtiSetKB(pgwCh->nCh,3);	 //183
						LogWrite(LOG_INFO,"CtiSetKB 183 at line %d.",__LINE__);
					}
				}
				else
				{
					if(g_globalrule.nSend180and183 > 0)
					{//DS-63537 added by zhahaobing
						CtiSetKB(pgwCh->nCh,4);  //180
						LogWrite(LOG_INFO,"CtiSetKB 180 at line %d.",__LINE__);
					}
					nSetRslt = CtiSetKB(pgwCh->nCh,1);	 //183
					LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwCh->nCh, __LINE__);
				}
			}
#endif
			{
				if(nSetRslt == 0)
				{
					pgwCh->bSendVOS183 = TRUE;   //标记下vos软交换183已经发送了
					NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
				}
				else
				{
					pgwCh->nFinRsn = FIN_RSN_SETKB_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}

		}

		SYSTEMTIME st;
		GetLocalTime(&st);
		sprintf(pgwCh->RingTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
				st.wYear,
				st.wMonth,
				st.wDay,
				st.wHour,
				st.wMinute,
				st.wSecond,
				st.wMilliseconds);
		break;
	case GWS_FLASH_TO_NOANSWER_FWD:
		if((pgwCh->nChType != CTI_SIP_CH) || ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL))
		{
			pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
		}
		else
		{
			char szSIPCalledId[256];
			int nSrcGroup;
			bool bSrcIsGroup = false;
			int nLineType = LINE_TYPE_TDM;
			char szTmpCallerId[256];
			
			GetRemoteAddr(pgwCh->nCh,szRemoteAddr[0],&nRemotePort);
#ifndef UNIWAY_FR
			FindSIPTrunk(szRemoteAddr[0], nRemotePort, nLocalPort, &nSrcGroup);
#endif
			TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
				pgwCh->szCallerId,pgwCh->szCalledId,"",
				szTmpCallerId,DIR_CALLER,LINE_TYPE_IP,FALSE);
			if(GetSIPCalledId(pgwBindCh,szTmpCallerId,g_tdmports[pgwBindCh->nPortIndex].szNoAnswerFwd,szSIPCalledId) == -1)
			{
				pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			CtiIpInitiateTransfer(pgwCh->nCh,szSIPCalledId);
			g_tdmports[pgwBindCh->nPortIndex].nCallWaiter = -1;
			CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_CallFwd,pgwCh->nCh);
			pgwCh->nFinRsn = FIN_RSN_NO_ANSWER_TRANSFER;
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);

	case GWS_IN_WAIT_OUT_CONNECT: 
		{
			if(pgwCh->nChType != CTI_SIP_CH) break;	//SIP通道才有此功能
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL) break;
			if(pgwCh->nTone != -1 && pgwCh->bPlay_stop && CtiGetTermsState(pgwCh->nCh) == 1)
			{
				CtiStopPlay(pgwCh->nCh);
				play_voice(pgwCh, TIPELEM_EchoRing);
				pgwCh->bPlay_stop = FALSE;
			}
			//如果长时间没振铃，需要看看是否要转移
			if(strlen(g_tdmports[pgwBindCh->nPortIndex].szNoAnswerFwd) > 0 && g_tdmports[pgwBindCh->nPortIndex].nEnableFwd == 1)
			{
				if(pgwCh->dwStateLastTime > g_tdmports[pgwBindCh->nPortIndex].nTimeForNoAnswerFwd * 1000)
				{
					char szSIPCalledId[256];
					int nSrcGroup;
					bool bSrcIsGroup = false;
					int nLineType = LINE_TYPE_TDM;
					char szTmpCallerId[256];

					GetRemoteAddr(pgwCh->nCh,szRemoteAddr[0],&nRemotePort);
#ifndef UNIWAY_FR
					FindSIPTrunk(szRemoteAddr[0], nRemotePort, nLocalPort, &nSrcGroup);
#endif
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
												pgwCh->szCallerId,pgwCh->szCalledId,"",
												szTmpCallerId,DIR_CALLER,LINE_TYPE_IP,FALSE);
					if(GetSIPCalledId(pgwBindCh,szTmpCallerId,g_tdmports[pgwBindCh->nPortIndex].szNoAnswerFwd,szSIPCalledId) == -1)
					{
						pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						break;
					}
					CtiIpInitiateTransfer(pgwCh->nCh,szSIPCalledId);
					g_tdmports[pgwBindCh->nPortIndex].nCallWaiter = -1;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_CallFwd,pgwCh->nCh);
					pgwCh->nFinRsn = FIN_RSN_NO_ANSWER_TRANSFER;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}

#if defined(SBC_500)
			if (g_globalrule.nRecv180sendTone == 1)
			{
				CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwBindCh->nCh, &pgwBindCh->nRec18xCode);
				if (pgwBindCh->nRec18xCode == 180 && pgwCh->bPlayRingBackStart == false)
				{
					pgwCh->bPlayRingBackStart = false;
					if (0 != CtiStopPlay(pgwCh->nCh))
					{
						LogWrite(LOG_ERROR, "CtiStopPlay failed! line %d", __LINE__);
					}

					pgwCh->nTone = IVR_Echo_Ring;
					if (play_voice(pgwCh, TIPELEM_EchoRing))
					{
						pgwCh->bPlayRingBackStart = true;
					}
					else
					{
						LogWrite(LOG_ERROR, "play_voice failed! bPlayRingBackStart = %d, line %d", pgwCh->bPlayRingBackStart, __LINE__);
					}
					pgwCh->nTipFileType = TIPELEM_EchoRing;
				}
				else if (pgwBindCh->nRec18xCode == 183 && g_globalrule.nRecv180to183StopTone == 1 && pgwCh->bPlayRingBackStart == true)
				{//如果接收到的是183并且开启了183停止回铃音功能
					if (!CtiStopPlay(pgwCh->nCh)) //呼入侧停止回铃音
					{
						pgwCh->bPlayRingBackStart = false;
					}
					else
					{
						LogWrite(LOG_ERROR, "CtiStopPlay failed! nRec18xCode = %d, line %d", pgwBindCh->nRec18xCode, __LINE__);
					}
				}
			}
#endif
			break;	//呼出端振铃，需要通知呼入端发送振铃消息
		}
	case GWS_IN_SEND_PICKUP:	//呼入端需要发送摘机消息
		//各个通道按照自己的通道类型来回复
		//如果之前还没来得及回复振铃消息，则这里先回复
		if ((g_globalrule.nSend100rel != 0) && (CtiCheckSend100Rel(pgwCh->nCh) == 1) && (pgwCh->bRecvPrack != TRUE))
		{
			if (GetTickCount() - pgwCh->dwWaitPrackCount < 5*1000) //超时5s, 进入通话
			{
				break;	
			} 		
		}

		if (g_globalrule.nSend100rel != 0)
		{
			pgwCh->bRecvPrack = FALSE;
		}

		if(CtiGetChState(pgwCh->nCh) == CTI_CALL_PENDING)
		{
			if(CtiGetPendingReason(pgwCh->nCh) == CTI_PEND_WaitBckStpMsg)
			{
				{
					int nSetRslt = -1;
					if (g_globalrule.nDealMedia == 0)
					{//在不处理媒体流情况下，不补发180
						nSetRslt = CtiSetKB(pgwCh->nCh,5);
						pgwCh->bRecvPrack = TRUE;//不补发180就不用去等待PRACK消息了
						LogWrite(LOG_INFO,"ch(chid=%04d,chid=%04d) no reissue 180",pgwCh->nCh,pgwCh->nBindCh);
					}
					else if (pgwCh->bSend180byPrefix == TRUE)
					{
						nSetRslt = CtiSetKB(pgwCh->nCh,4);
						LogWrite(LOG_INFO, "ch=%04d send 180 line %d", pgwCh->nCh, __LINE__);
					}
					else
					{
						nSetRslt = CtiSetKB(pgwCh->nCh,1);
						LogWrite(LOG_INFO, "ch=%04d send 183 line %d", pgwCh->nCh, __LINE__);
					}
					
					if(nSetRslt == -1)
					{
						pgwCh->nFinRsn = FIN_RSN_SETKB_FAILED;
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						break;
					}
					else if (0 == nSetRslt)
					{
						pgwCh->bSendVOS183 = true;
					}
				}
			}
		}

		if(CtiGetChState(pgwCh->nCh) != CTI_CALL_TALKING)   //判断是否是通话状态下  add by fangbo for OS-10184, 2017-05-27
		{
			//除模拟通道外，其他通道调用SsmPickup即可
			if (CtiPickup(pgwCh->nCh) < 0)
			{
				pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
				NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				break;
			}
		}
		
		if(g_RadiusConfig.nEnableRadius && g_RadiusConfig.nIP2Pstn && g_RadiusConfig.nStartCall)
		{
			GetAreaCode(pgwCh->szCalledId,szAreaCode);
			nPcm = GetPcmByCh(pgwCh->nBindCh);
#ifdef MARVELL_LINUX
			ulAddr = htonl(inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr));
#else
			ulAddr = inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
#endif
			//+++START+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
			nPstnProvider = InForbiddenCustomer(pgwCh->szCalledId, NULL);//0：未知 1：电信 2：移动 3：联通
			//+++END+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
			struct tm* newptm;
			char sztmp[4096]={0};
			newptm = localtime(&pgwCh->StartTime.tv_sec);
			snprintf(sztmp,sizeof(sztmp)-1,"%04d-%02d-%02d %02d:%02d:%02d:%03d",
				newptm->tm_year + 1900,
				newptm->tm_mon + 1,
				newptm->tm_mday,
				newptm->tm_hour,
				newptm->tm_min,
				newptm->tm_sec,
				pgwCh->StartTime.tv_usec / 1000);
			sprintf(szcmd, "/usr/local/radius/sbin/radauth -T '%s' -r %s -d %s -a %s -g %d -P %d -i 0x%x -s '%s' -D %s start %s &", sztmp, pgwCh->szCallerId, pgwCh->szCalledId, szAreaCode, nPstnProvider,nPcm, ulAddr, pgwCh->szCall_ID, OUTBOUND, "smg");
			system(szcmd);
		}
		pgwCh->bTalked = TRUE;
		pgwCh->dwTalkingTime = 0;
		pgwCh->dwCallStartTime = GetRunCount();
		NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);
		//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
		if (g_bEnableCDR && !g_bCDRMode && !g_globalrule.nEnablePolicy)
		{
			BOOL bNeedInsert = FALSE;

			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				if (pCdrInfo->nState != 2)
				{
					pCdrInfo = (PCDRINFO)iter2->second;
				}
				else
				{
					pCdrInfo = new CDRINFO;
					bNeedInsert = TRUE;
				}
			}
			else
			{
				pCdrInfo = new CDRINFO;
				bNeedInsert = TRUE;
			}
			memset(pCdrInfo, 0, sizeof(PCDRINFO));

			SYSTEMTIME st;
			GetLocalTime(&st);
			sprintf(pCdrInfo->szStartTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
				st.wYear,
				st.wMonth,
				st.wDay,
				st.wHour,
				st.wMinute,
				st.wSecond,
				st.wMilliseconds);

			strncpy(pCdrInfo->szCallingNum, pgwCh->szCallerId, 31);
			strncpy(pCdrInfo->szDialedNum, pgwCh->szCalledId, 31);
			strcpy(pCdrInfo->szIncomingCallleg, "SIP/1000");
			strcpy(pCdrInfo->szOutgoingCallleg, "ZAP/444");
			strcpy(pCdrInfo->szDnis, " ");
			strcpy(pCdrInfo->szQuene, " ");
			strcpy(pCdrInfo->szCallDir,"IP->PSTN");
			if (bNeedInsert)
			{
				g_cdrInfo.insert(pair<int, PCDRINFO>(pgwCh->nCh, pCdrInfo));
			}
		}
		//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21
		
		GetLocalTime(&st);//客户需要应答时间
		sprintf(pgwCh->PickupTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
				st.wYear,
				st.wMonth,
				st.wDay,
				st.wHour,
				st.wMinute,
				st.wSecond,
				st.wMilliseconds);
		break;
	case GWS_IN_CONNECTED: 
		if (g_RadiusConfig.nEnableRadius && g_RadiusConfig.nIP2Pstn)
		{
			if ((pgwCh->dwTalkingTime / (CTI_TIME_PERIOD_S*PROCESS_COUNT)) % ((g_RadiusConfig.nAlive*1000)/(CTI_TIME_PERIOD_S*PROCESS_COUNT)) == 0 && pgwCh->dwTalkingTime > 0)
			{
#ifdef MARVELL_LINUX
				ulAddr = htonl(inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr));
#else
				ulAddr = inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
#endif
				nPcm = GetPcmByCh(pgwCh->nBindCh);
				dwCurrentTime = GetRunCount();
				dwTime = (dwCurrentTime - pgwCh->dwCallStartTime)/1000;
				if((dwCurrentTime - pgwCh->dwCallStartTime)%1000 > 0)
					dwTime++;
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x -s '%s' -t %d -D %s alive %s &", pgwCh->szCallerId, pgwCh->szCalledId, nPcm, ulAddr, pgwCh->szCall_ID, dwTime, OUTBOUND, "smg");
				system(szcmd);
			}
		}
		pgwCh->bTalked = TRUE;
		if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			pgwBindCh->bTalked = TRUE;
		break;	//通道进入通话中，此时呼入端不用干任何事
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			//如果是呼叫等待状态，则与之关联的通道不需要理它
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况

			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
			{
				//如果呼出端此时处在外呼或等待振铃的状态，则认为relcall(主叫取消)
				if((pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
					|| pgwBindCh->nState == GWS_OUT_WAIT_CALL_RESULT 
					|| pgwBindCh->nState == GWS_OUT_WAIT_SHAIHAO 
					|| pgwBindCh->nState == GWS_OUT_END_SHAIHAO
					|| pgwBindCh->nState == GWS_OUT_WAIT_HANGUP
					|| pgwBindCh->nState == GWS_OUT_WAIT_POLICY
					|| pgwBindCh->nState == GWS_OUT_WAIT_REGISTER) 
					&& pgwCh->nFinRsn != FIN_RSN_NO_ANSWER_TRANSFER
					&& pgwCh->nFinRsn != FIN_RSN_CALLER_CANCELED
					&& pgwCh->nFinRsn != FIN_RSN_SETKB_FAILED //setkb失败，已经统计过一次了
					)
				{
					nFinishReason = FIN_RSN_CALLER_CANCELED;
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RelCall,pgwCh->nCh);
					
					if(pgwBindCh->nQueryFlag)
					{//通知策略服务器未接来电
						PolicyServerQuery(pgwBindCh, POLICY_NOTIFY_MISSEDCALL);
					}
				}
			    if(pgwBindCh->nState == GWS_OUT_WAIT_SHAIHAO)
				{
 					char szShaihaoInfo[200]={0}; 
					PGLOBALCALLCOUNTSH_ITEM pCallCnt = NULL;
					int ts,pcm; 
					NextStat(__LINE__,pgwBindCh,GWS_OUT_PAUSE_SHAIHAO);		
					CtiChToPcmTs(pgwBindCh->nCh,&pcm,&ts);
					ts = ts*16 + pcm%16;
					struct sockaddr_in addr;
					int port = g_nLocalPort+4;
					addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
					addr.sin_port = htons(/*g_nLocalPort+2*/port);
					addr.sin_family = AF_INET;
#if defined(SH_SUPPORT)
					//ts使用ip通道号进行标记！
					sprintf(szShaihaoInfo, "SREL%d:%d:%d", pgwBindCh->nCh, pgwCh->nCh, pgwBindCh->nBindCh);
#else
					sprintf(szShaihaoInfo,"SREL%d:%d:%d",pgwBindCh->nCh,ts,pgwBindCh->nBindCh);
#endif
					//数据以0结尾
					sendto(g_Cmdfd, szShaihaoInfo, strlen(szShaihaoInfo)+1,
						0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));			
					pCallCnt = &g_glbcallcnt.shInfo_cnt;
					pCallCnt->unStopNum ++;
#ifdef SH_SUPPORT	//需要停止RTP转发

					LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0, __LINE__);
					SsmSetForwardFlag(pgwCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0);
#endif
				}
					
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		iter2 = g_cdrInfo.find(pgwCh->nCh);
		if (iter2 != g_cdrInfo.end())
		{
			pCdrInfo = (PCDRINFO)iter2->second;
			GetLocalTime(&st);
			sprintf(pCdrInfo->szStoptime, "%04u-%02u-%02u %02u:%02u:%02u.%03u",
				st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
			if(pgwCh->nPreState == GWS_IN_CONNECTED)
			{
				pCdrInfo->nEndReason = 0;
			}
			if((pgwCh->nFinRsn == FIN_RSN_CALLER_CANCELED || nFinishReason == FIN_RSN_CALLER_CANCELED)
				&& pCdrInfo->nEndReason != 2)
			{
				pCdrInfo->nEndReason = 0;
			}
			pCdrInfo->nEnddirection = 0;
		}
		//挂起原因
		SetSIPHangupRzn(pgwCh);
		SetSS1HangupRzn(pgwCh);
		SetISDNHangupRzn(pgwCh);
		SetISUPHangupRzn(pgwCh);
		gettimeofday(&pgwCh->EndTime, NULL);
		if(g_nIsSetCallCtl > 0)
		{
			if(strlen(pgwCh->BeginTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->BeginTime) > 0)
				{
					strcpy(pgwCh->BeginTime,pgwBindCh->BeginTime);
				}
			}
			if(strlen(pgwCh->RingTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->RingTime) > 0)
				{
					strcpy(pgwCh->RingTime,pgwBindCh->RingTime);
				}
				else
				{
					strcpy(pgwCh->RingTime,"0000-00-00 00:00:00:000");
				}
			}
			if(strlen(pgwCh->PickupTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->PickupTime) > 0)
				{
					strcpy(pgwCh->PickupTime,pgwBindCh->PickupTime);
				}
				else
				{
					strcpy(pgwCh->PickupTime,"0000-00-00 00:00:00:000");
				}
			}
		}

		if(!pgwCh->bCallTest)
		{
			RecordCallInfo(pgwCh);
		}
		
		if(g_nIsSetCallCtl > 0)
		{
			tidyCDRbuf(pgwCh);
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
		//+++STRAT+++  added by gb for DS-41330 针对某一地区的呼叫（区分区号，运营商）进行时间限制
		int nCustomer;
		int  nLeftTime;
		int nLen;
		DWORD  dwCurTime;
		//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		DWORD  dwCurTaikingTime;
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
		char szForbiddenCode[10];
		char szForbiddenInfo[64];
		char szAreacode[64];
		char szSubKey[64];
		char szValue[64];
		char *token;
		int nNum,temp,i;
		char* pSafe;

#if defined(SBC_500)
		if (g_globalrule.nRecv180sendTone == 1 && pgwCh->bPlayRingBackStart == true)
		{
			if (!CtiStopPlay(pgwCh->nCh))
				pgwCh->bPlayRingBackStart = false;
		}
#endif

		if(pgwCh != NULL )
		{
			nIPId = g_sip4Call[pgwCh->nRemoteId].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[pgwCh->nRemoteId].nIPId;
			if (g_nChNumOnEth[nIPId] > 0)
			{
				g_nChNumOnEth[nIPId]--;
			}
		}
#if !defined(SBO2000_MO) && !defined(SBO2000_FR) && !defined(SR500) 
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{
			if (g_ShaihaoConfig.nEnable && !pgwBindCh->bIsRecordszResult)
			{//在筛号状态开启并且筛号结果没有被记录的情况下处理
				memset(pgwBindCh->szResult, 0, sizeof(pgwBindCh->szResult));
				strcpy(pgwBindCh->szResult, "被中断");
				RecordCallInfoSh(pgwBindCh, false);

				LogWrite(LOG_INFO, "Shaihao is opened, and shaihao result is interrupted!  IP Ch %d line:%d", pgwCh->nCh, __LINE__);
			}
		}
#endif

		if(g_stForbiddenFlag.nCount > 0)
		{
			nCustomer = 0;
			nLen = 0 ;
			memset(szForbiddenCode,0,10);
			InForbiddenTime(pgwCh->szCalledId, szForbiddenCode, &nCustomer);
			nLen = strlen(szForbiddenCode);
			if(nCustomer != 0)
			{
				fCloseCfgA(SMG_FORBIDDENTIME_CONFIG_FILE);
				fCloseCfgA(SMG_CH_CONFIG_FILE);

				for(i = 0; i < g_stForbiddenFlag.nCount; i++)
				{
					memset(szSubKey,0,64);
					memset(szForbiddenInfo,0,64);
					wsprintf(szSubKey,"ForbiddenTimeStr%d",i);
					GetPrivateProfileString("FORBIDDENTIME",szSubKey,"",szForbiddenInfo,64,SMG_CH_CONFIG_FILE); 
					if(strlen(szForbiddenInfo) < 0)
					{
						continue;
					}
					
					token = strtok_r(szForbiddenInfo,",",&pSafe);
					if(token)
					{
						strcpy(szAreacode,token);
						nNum = atoi(token);
						token = strtok_r(NULL, ",", &pSafe);
						if (token)
						{
							temp = atoi(token);
							token = strtok_r(NULL, ",", &pSafe);
						}
					}
					if(nCustomer == temp && (strcmp(szAreacode,szForbiddenCode) == 0))
					{
					
						dwCurTime = (pgwCh->dwTalkingTime)/60000;
						if((pgwCh->dwTalkingTime) %60000 != 0)
							dwCurTime++;					
						nLeftTime = g_ForbiddenTime[nNum].dwLeftTime[temp] - dwCurTime;
						if(nLeftTime < 0)
							nLeftTime = 0;
						g_ForbiddenTime[nNum].dwLeftTime[temp] = nLeftTime;

						memset(szSubKey,0,64);
						wsprintf(szSubKey,"ForbiddenLeftTime[%d][%d]",nNum,temp);
						wsprintf(szValue,"%d",nLeftTime);
						WritePrivateProfileString("AreaConfig",szSubKey,szValue,SMG_FORBIDDENTIME_CONFIG_FILE);
						fWriteCfgA(SMG_FORBIDDENTIME_CONFIG_FILE);
						break;
					}
				}
			}
		}
		//+++END+++  added by gb for DS-41330 针对某一地区的呼叫（区分区号，运营商）进行时间限制
		//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		if(pgwCh != NULL )
		{	
			if (pgwCh->nInSIPTrunkIndex >= 0 && pgwCh->nInSIPTrunkIndex < MAX_SIP_GROUPS)
			{
				for(nLoop = 0;nLoop<g_nSipCallCntNum;nLoop++)
				{
					if (!strcmp(g_sipCallCnt[nLoop].szRemoteAddr, g_sip4Call[pgwCh->nInSIPTrunkIndex].szRemoteAddr))
					{
						if(pgwCh->bTalked)
						{
							dwCurTaikingTime = pgwCh->dwTalkingTime/1000;
							if(pgwCh->dwTalkingTime%1000 > 0)
								dwCurTaikingTime++;
							g_sipCallCnt[nLoop].dwTotalCallOutTalking += dwCurTaikingTime;
						}
						break;
					}
				}
			}
		}
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
		if(g_RadiusConfig.nEnableRadius && g_RadiusConfig.nIP2Pstn 
			&& (pgwCh->bTalked || (!pgwCh->bTalked && g_RadiusConfig.nFailedCall)))
		{//未接通时也要发计费请求
			dwCurrentTime = GetRunCount();
			dwTime = (dwCurrentTime - pgwCh->dwCallStartTime)/1000;
			if((dwCurrentTime - pgwCh->dwCallStartTime)%1000 > 0)
				dwTime++;
#ifdef MARVELL_LINUX
			ulAddr = htonl(inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr));
#else
			ulAddr = inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
#endif
			nPcm = GetPcmByCh(pgwCh->nBindCh);
			if(nPcm == -1)
				nPcm = 255;
			if(!pgwCh->bTalked && g_RadiusConfig.nFailedCall)
			{//需要先发start
				dwTime = 0;
				GetAreaCode(pgwCh->szCalledId,szAreaCode);
				//+++START+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
				nPstnProvider = InForbiddenCustomer(pgwCh->szCalledId, NULL);//0：未知 1：电信 2：移动 3：联通
				//+++END+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
				struct tm* newptm;
				char sztmp[4096]={0};
				newptm = localtime(&pgwCh->StartTime.tv_sec);
				snprintf(sztmp,sizeof(sztmp)-1,"%04d-%02d-%02d %02d:%02d:%02d:%03d",
					newptm->tm_year + 1900,
					newptm->tm_mon + 1,
					newptm->tm_mday,
					newptm->tm_hour,
					newptm->tm_min,
					newptm->tm_sec,
					pgwCh->StartTime.tv_usec / 1000);
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -T '%s' -r %s -d %s -a %s -g %d -P %d -i 0x%x -s '%s' -D %s start %s &", sztmp, pgwCh->szCallerId, pgwCh->szCalledId, szAreaCode, nPstnProvider, nPcm, ulAddr, pgwCh->szCall_ID, OUTBOUND, "smg");
				system(szcmd);
			}
			sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x -s '%s' -t %d -f %d -D %s stop %s &", pgwCh->szCallerId, pgwCh->szCalledId, nPcm, ulAddr, pgwCh->szCall_ID, dwTime, pgwCh->nFinalRsn,OUTBOUND,"smg");

			system(szcmd);
		}


		//呼叫结束了，发送停止录音命令和关闭RTP转发
		if (g_bEnableRec && pgwCh->bRecording)	//开启录音，且开启了通话时录音
		{
				//如果该通道之前的命令没有得到完整的响应，但是马上就要停录音了，放弃重发！
				pgwCh->bRecording = FALSE;
				//发送停止呼叫命令，并通知网卡驱动停止当前通道的转发
				ENDCALL_CMD endcall_cmd;
				endcall_cmd.CmdId = ID_GS_ENDCALL;
				pgwCh->dwRecCSeq = NEXTSEQ(pgwCh->dwRecCSeq);
				endcall_cmd.CSeq = pgwCh->dwRecCSeq;
				endcall_cmd.dwSerial = g_dwSerial;
				strcpy(endcall_cmd.szToken, g_szToken);
				endcall_cmd.dwSipCh = pgwCh->nCh;

				strcpy(endcall_cmd.szCallerID, pgwCh->szCallerId);
				strcpy(endcall_cmd.szCalleeID, pgwCh->szCalledId);
				
				SsmGetRTPPayload(pgwCh->nCh, &endcall_cmd.dwPayloadValue, &endcall_cmd.dwPayloadDetail);
				
				if (!pgwCh->bTalked)   //未通话
				{
					endcall_cmd.bTalked = pgwCh->bTalked;
					endcall_cmd.unMinRecTime = g_unMinRecTime;
					endcall_cmd.ullTalkTime = 0;
				}
				else
				{//通话过
					endcall_cmd.bTalked = pgwCh->bTalked;
					endcall_cmd.unMinRecTime = g_unMinRecTime;
					endcall_cmd.ullTalkTime = (GetRunCount() - pgwCh->dwTalkingStartTime)/1000;
				}
				#ifndef MARVELL_LINUX
					SMGRec_htonl((PUCHAR)&endcall_cmd, ID_GS_ENDCALL);
				#endif
				SendRecCmd((PUCHAR)&endcall_cmd, sizeof(endcall_cmd));
				LogWrite(LOG_INFO,"send ID_GS_ENDCALL ch %d line:%d",pgwCh->nCh, __LINE__);
				//通知网卡驱动，该通道进行RTP转发！
				LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 0, __LINE__);
				SsmSetForwardFlag(pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 0); //同时转发来去话

				//备份请求消息，在RecManagerTick里重发
				pgwCh->nLastCmdBufferLen = sizeof(endcall_cmd);
				memcpy(pgwCh->ucLastCmdBuffer, (PUCHAR)&endcall_cmd, pgwCh->nLastCmdBufferLen);
		}

		if (g_bEnableCDR && g_globalrule.nEnablePolicy)
		{
			PCDRINFO pCdrInfo = NULL;
			char szRemoteIP[128];
			char *ptr = NULL;
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				if(pgwCh->nInSIPTrunkIndex != -1)
				{
					if (strcmp(g_sip4Call[pgwCh->nInSIPTrunkIndex].szRemoteAddr, "0.0.0.0") == 0)  //判断呼叫方向
					{//SBC-->IMS
						pCdrInfo->nCallDir = 0;
						strcpy(pCdrInfo->szUserId,pgwCh->szCallerID);
						if(strlen(g_sip4Call[pgwCh->nRemoteId].szOutBoundAddr) == 0)
						{
							//只要IP
							ptr = strchr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,':');
							if(ptr)
								strncpy(pCdrInfo->szCalleeIP,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,ptr-g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
							else
								strcpy(pCdrInfo->szCalleeIP, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
						}
						else
						{//配了外邦地址则使用外邦地址
							strcpy(pCdrInfo->szCalleeIP,g_sip4Call[pgwCh->nRemoteId].szOutBoundAddr);
						}
					}
					else
					{//IMS-->SBC
						pCdrInfo->nCallDir = 1;
						strcpy(pCdrInfo->szUserId,pgwCh->szCalledID);
						pVos11KeyInfo = GetPVos11KeyInfo(pgwCh->szCalledID);
						if(pVos11KeyInfo != NULL/* && pVos11KeyInfo->bRegistered*/)
						{
							//只要IP
							ptr = strchr(pVos11KeyInfo->szIPAddress,':');
							if(ptr)
								strncpy(pCdrInfo->szCalleeIP,pVos11KeyInfo->szIPAddress,ptr-pVos11KeyInfo->szIPAddress);
							else
								strcpy(pCdrInfo->szCalleeIP, pVos11KeyInfo->szIPAddress);
						}
					}
				}

				strcpy(pCdrInfo->szCallere, pgwCh->szCallerID);
				//只要IP
				ptr = strchr(pgwCh->szRemoteAddr,':');
				if(ptr)
					strncpy(pCdrInfo->szCallerIP,pgwCh->szRemoteAddr,ptr-pgwCh->szRemoteAddr);
				else
					strcpy(pCdrInfo->szCallerIP, pgwCh->szRemoteAddr);
				if(pgwCh->bCallForward)
					strcpy(pCdrInfo->szCalleeIP,g_globalrule.szCallForwardIP);

				strcpy(pCdrInfo->szCalleee, pgwCh->szCalledID);
				if(pCdrInfo->nEndReason == 3 && pgwCh->nHangupRzn > 0)
				{
					pCdrInfo->nEndReason = pgwCh->nHangupRzn;
				}
				sprintf(szEndReason,"%d",pCdrInfo->nEndReason);
				if(pCdrInfo->nEndReason == 4)
					strcpy(szEndReason,"cancel");
				if(pgwCh->nFinRsn == FIN_RSN_ROUTE_FAILED || pgwCh->nFinRsn == FIN_RSN_BINDCH_FAILED
					|| pgwCh->nFinRsn == FIN_RSN_NO_IDLE_CH || pgwCh->nFinRsn == FIN_RSN_SETKB_FAILED
					|| pgwCh->nFinRsn == FIN_RSN_SIPTRUNK_NORESOURCE)
				{
					pCdrInfo->nEnddirection = 2;
				}
				char tmp[2048] = {0};
				sprintf(tmp, "\"%s\",\"%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d\"\r\n", 
					pCdrInfo->szUserId,pCdrInfo->nCallDir,pCdrInfo->szCallere,pCdrInfo->szCallerIP,
					pCdrInfo->szCallerCodec,pCdrInfo->szCalleee,pCdrInfo->szCalleeIP,pCdrInfo->szCalleeCodec,
					pCdrInfo->szStarttime,pCdrInfo->szRingtime,pCdrInfo->szAcktime,pCdrInfo->szStoptime, 
					szEndReason, pCdrInfo->nEnddirection);

				delete pCdrInfo;
				g_cdrInfo.erase(iter2);

				string tmpCdr = tmp;
				g_cdrbuf.push_back(tmpCdr);
			}
		}

		pgwCh->dwCallStartTime = 0;
		pgwCh->dwTalkingTime = 0;
		pgwCh->bTalked = FALSE;
		pgwCh->bSend180byPrefix = FALSE;
		pgwCh->dwSend183Start = -1;
		pgwCh->nIsCPSFor180Or183 = -1;
		pgwCh->bSendVOS183 = FALSE;
		if (pgwCh->nBindCh != -1)
		{
			CtiStopTalkWith(pgwCh->nCh,pgwCh->nBindCh);
			pgwCh->nBindCh = -1;
		}
		pgwCh->nTone = -1;
		pgwCh->bPlay_stop = TRUE;
		pgwCh->nCallDir = -1;
		pgwCh->nDstGroup = -1;
		pgwCh->nDstPcmId = -1;
		pgwCh->nFinalRsn = CNT_NorStit;
		pgwCh->nCallRoleChange = 0;
		pgwCh->bIsRefer = false;
		pgwCh->bCallForward = FALSE;
#ifdef OLD_SESSION_MACHINE
		pgwCh->bGetActive = FALSE;
#else
		pgwCh->nSessionState = 0;
#endif
		pgwCh->bRecvPrack = FALSE;
		pgwCh->dwWaitPrackCount = 0;
		if (pgwCh->bHaveSipCallInResource)
		{
			if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
			{
				pTmp = (PSIPRESOURCE)iter->second;
				if (pTmp)
				{
					if (pTmp->nSipInResource > 0)
					{
						pTmp->nSipInResource--;
					}
				}
			}
			pgwCh->bHaveSipCallInResource = FALSE;
		}
		ClearMatchStat(pgwCh->nCh);
		memset(pgwCh->szUsertoUserInfo,0,sizeof(pgwCh->szUsertoUserInfo));
		CtiStopPlay(pgwCh->nCh);
		memset(&pgwCh->StartTime,0,sizeof(struct timeval));
		memset(&pgwCh->EndTime,0,sizeof(struct timeval));
		memset(pgwCh->PickupTime,0,sizeof(pgwCh->PickupTime));
		memset(pgwCh->RingTime,0,sizeof(pgwCh->RingTime));
		memset(pgwCh->BeginTime,0,sizeof(pgwCh->BeginTime));
		memset(pgwCh->postRes,0,sizeof(pgwCh->postRes));
		pgwCh->nIsLoadCallCtl = 0;
		memset(&pgwCh->stShStartTime,0,sizeof(struct timeval));
		memset(&pgwCh->stShEndTime,0,sizeof(struct timeval));
		if(pgwCh->nHangupRzn != 0)
			CtiSetHangupRzn(pgwCh->nCh, pgwCh->nHangupRzn, pgwCh->nShaihaoResult);
		CtiHangup(pgwCh->nCh);
		pgwCh->nHangupRzn = 0;
		pgwCh->nShaihaoResult = 0;
		pgwCh->nPendingReason = -1;
		pgwCh->nAutoDialFailureReason = -1;
		pgwCh->nBlkFinInfo = 0;
		
		NextStat(__LINE__,pgwCh,GWS_WAIT_TO_IDLE);
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		memset(pgwCh->szCall_ID, 0, sizeof(pgwCh->szCall_ID));
		memset(pgwCh->szOriginalCallerID,0,sizeof(pgwCh->szOriginalCallerID));
		memset(pgwCh->szOriginalCalledID,0,sizeof(pgwCh->szOriginalCalledID));
		memset(pgwCh->szCallerID,0,sizeof(pgwCh->szCallerID));
		memset(pgwCh->szCalledID,0,sizeof(pgwCh->szCalledID));

		//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
		if (g_bEnableCDR && !g_bCDRMode && !g_globalrule.nEnablePolicy)
		{
			PCDRINFO pCdrInfo = NULL;
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				SYSTEMTIME st;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szEndTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond,
					st.wMilliseconds);
				char tmp[256] = { 0 };
#if !defined(SBC_500)
				if(hasHangupDir > 0 && addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(hasHangupDir > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir,pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir, pCdrInfo->szHangupReason);
				}
#else
				if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1],pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szHangupReason);
				}
#endif
				delete pCdrInfo;
				g_cdrInfo.erase(iter2);

#ifdef SMG3064_MO
				struct sockaddr_in addr;
				char tmpCdr[1024] ={0};
				memset(&addr, 0, sizeof(addr));
				addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
				addr.sin_port = htons(g_nLocalPort); //服务端口
				addr.sin_family = AF_INET;
				snprintf(tmpCdr, sizeof(tmpCdr), "%s:%s",CDRFLG,tmp);
				sendto(g_skCtrl, tmpCdr, strlen(tmpCdr)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
				string tmpCdr = tmp;
				g_cdrbuf.push_back(tmpCdr);
#endif

			}
		}
		//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21

		break;

	case GWS_WAIT_TO_TRANSFER:
		if (pgwCh->dwStateLastTime >= CTI_TIME_PERIOD_S * PROCESS_COUNT * 50)
		{
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
		}
		break;
	case GWS_IP_CALLIN_HOLD:
		//既然是hold状态恢复过来 那么就不计数了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
		{//啥情况？
			pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			break;
		}

		if (g_RadiusConfig.nEnableRadius && g_RadiusConfig.nIP2Pstn)
		{
			if ((pgwCh->dwTalkingTime / (CTI_TIME_PERIOD_S*PROCESS_COUNT)) % 1872 == 0 && pgwCh->dwTalkingTime > 0)
			{
#ifdef MARVELL_LINUX
				ulAddr = htonl(inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr));
#else
				ulAddr = inet_addr(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
#endif
				nPcm = GetPcmByCh(pgwCh->nBindCh);
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x -s '%s' -t %d -D %s alive %s &", pgwCh->szCallerId, pgwCh->szCalledId, nPcm, ulAddr, pgwCh->szCall_ID, pgwCh->dwTalkingTime / 1000, OUTBOUND, "smg");
				system(szcmd);
			}
		}

		break;
	case GWS_IN_WAIT_HTTPPOST_SERVER:
	{//客户业务系统要控制呼叫，added by zhahaobing for DS-57810

		pgwCh->nIsLoadCallCtl = 1;
		if(!strncasecmp(pgwCh->postRes,"yes",3))
		{
			NextStat(__LINE__, pgwCh, GWS_IN_CALL_IN);
			break;
		}
		else if(!strncasecmp(pgwCh->postRes,"no",2))
		{
			NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
			break;
		}
		else
		{
			NextStat(__LINE__, pgwCh, GWS_IN_WAIT_HTTPPOST_SERVER);
			break;
		}
		break;
	}
	default:
		break;
	}
	
}

//IP呼入测试
void IPHandleCallInTest(int nIndex,char* pCallerId,char* pCalledId,char *pOriCalledId)
{
	PGWCH pgwCh = NULL;
	PGWCH pgwBindCh = NULL;
	bool bDstIsGroup = FALSE;
	int nDstGroup;
	int nSrcGroup;
	bool bSrcIsGroup;
	int nLineType = LINE_TYPE_TDM;
	char szTmpCallerId[256];
	char szTmpCalledId[256];
	int nRouteRslt = -1;
	int nRsult =0;
	int nIsForbidden = 0;
	int nIsSipForbidden = 0;
	int nFirstRule;
	int nCh = -1;
	char szInfo[256] = {0};
	map<string,PSIPRESOURCE>::iterator iter;
	PSIPRESOURCE pTmp = NULL;
	int nTrunkIndex = FindSIPTrunkFromGroup(nIndex);
	if(nTrunkIndex < 0)
	{
		WriteCallTestInfo("Can't find siptrunk from group, call test is over!\n---------------------------------------------------\n");
		return;
	}
	sprintf(szInfo,"Find siptrunk %d from group.",nTrunkIndex);
	WriteCallTestInfo(szInfo);
	if((nCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
	{
		WriteCallTestInfo("Can't find idle ip ch, call test is over!\n---------------------------------------------------\n");
		return;	
	}
	sprintf(szInfo,"Find idle ip ch %d.",nCh);
	WriteCallTestInfo(szInfo);
	pgwCh = GetGwCh(nCh);
	pgwCh->bCallTest = TRUE;

	gettimeofday(&pgwCh->StartTime, NULL);
	
	//获取主叫号码
	strcpy(pgwCh->szCallerId,pCallerId);

	//获取被叫号码			
	strcpy(pgwCh->szCalledId,pCalledId);

	//获取原被叫号码
	memset(pgwCh->szOriCalledID,0,sizeof(pgwCh->szOriCalledID));
	strcpy(pgwCh->szOriCalledID,pOriCalledId);

#ifndef UNIWAY_FR
	pgwCh->nRemoteId = FindSIPTrunk(g_sip4Call[nTrunkIndex].szRemoteAddr, g_sip4Call[nTrunkIndex].nRemotePort, 0, &nSrcGroup);
#endif
	if (pgwCh->nRemoteId == -1 || nSrcGroup == -1)
	{
		WriteCallTestInfo("Can't find siptrunk, call test is over!\n---------------------------------------------------\n");
		pgwCh->bCallTest = FALSE;
		return;
	}
	if(g_nGatewayType == GATEWAY_TYPE_ANALOG)
		bSrcIsGroup = false;
	else
		bSrcIsGroup = true;
	nLineType = LINE_TYPE_IP;
	nFirstRule = g_globalrule.nIPToTelFirstRule;

	//路由规则与号码变换规则，按配置顺序执行
	if(nFirstRule == ROUTE_FIRST)
	{
		strcpy(szTmpCallerId,pgwCh->szCallerId);
		strcpy(szTmpCalledId,pgwCh->szCalledId);
	}
	else
	{
		TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwCh->szCallerId,pgwCh->szCalledId,"",
								szTmpCallerId,DIR_CALLER,nLineType,FALSE);
		TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwCh->szCallerId,pgwCh->szCalledId,"",
								szTmpCalledId,DIR_CALLEE,nLineType,FALSE);
		sprintf(szInfo,"TranselatePhoneNo, CallerId: %s-->%s, CalledId: %s-->%s",pgwCh->szCallerId,szTmpCallerId,pgwCh->szCalledId,szTmpCalledId);
		WriteCallTestInfo(szInfo);
	}
	nRouteRslt = RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,"",&nDstGroup,&bDstIsGroup,nLineType, NULL);
	if(nRouteRslt  != -1)
	{
		//++start++ add by fangbo for DS-51830, 2017-02-15
		if (g_nEnableAreaCodePriority == 0)      //默认 号码变换后添加区号
		{
			nIsForbidden = InForbiddenArea(szTmpCalledId);   //禁呼也为变换后的号码做判断
		}
		else
		{//号码变换前添加区号
			nIsForbidden = InForbiddenArea(pgwCh->szCalledId);
		}
		//++end++ add by fangbo for DS-51830, 2017-02-15
		if(nIsForbidden != 1)
		{
			if(nSrcGroup < MAX_SIP_GROUPS  &&  nSrcGroup > -1) //合法的sip中继组编号
			{
				//判断某个sip 中继组是否开启禁呼功能，并添加了禁呼规则
				if(g_SipGroupForbiddenInfo.nSipGroupForbidden[nSrcGroup])
				{
					if((pgwCh->szCalledId  != NULL)  && (pgwCh->szCallerId  != NULL)) 
					{
						if(g_SipGroupForbiddenInfo.nSipGroupForbiddenCunt[nSrcGroup] > 0)
						{
							nIsForbidden = InForbiddenSipGroup(pgwCh->szCalledId,nSrcGroup,0);
						}
						if(nIsForbidden != 1)
						{
							if(g_SipGroupForbiddenInfo.nSipGroupForbiddenCallerCunt[nSrcGroup] > 0)
							{
								nIsForbidden = InForbiddenSipGroup(pgwCh->szCallerId,nSrcGroup,1);
							}
						}
					}
				}
			}
			if(nIsSipForbidden != 1)
				nRsult = IPHandleCallInTimeCheck(pgwCh->szCalledId);
		}
	}
	
	if(nRouteRslt == -1 || nIsForbidden == 1 || nIsSipForbidden == 1  ||  nRsult == 1 )
	{//路由失败
		if(nRsult == 1)
		{
			sprintf(szInfo,"CallerId: %s, CalledId: %s  This is time over !!",pgwCh->szCallerId,pgwCh->szCalledId);
			WriteCallTestInfo(szInfo);
		}
		if(nIsSipForbidden == 1)
		{
			sprintf(szInfo,"CallerId: %s, CalledId: %s  This is sip group forbidden !!",pgwCh->szCallerId,pgwCh->szCalledId);
			WriteCallTestInfo(szInfo);
		}
		if(nIsForbidden == 1)
		{
			sprintf(szInfo,"CallerId: %s, CalledId: %s  This is  forbidden !!",pgwCh->szCallerId,pgwCh->szCalledId);
			WriteCallTestInfo(szInfo);
		}
		if(g_nGatewayType == GATEWAY_TYPE_ANALOG)
		{
			pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
			CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
			NextCallDir(__LINE__,pgwCh,CALL_OUT);
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			pgwCh->bCallTest = FALSE;
			return;
		}
		else
		{//数字通道没有直接对应关系
			//所有的对应全靠路由表实现
			pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
			if(nLineType == LINE_TYPE_IP)
			{
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
			}
			else
			{
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
			}
			NextCallDir(__LINE__,pgwCh,CALL_OUT);
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			WriteCallTestInfo("Route failed, call test is over!\n---------------------------------------------------\n");
			pgwCh->bCallTest = FALSE;
			return;
		}
		
	}
	sprintf(szInfo,"Route successed,the PSTN DstGroup is %d,",nDstGroup);
	WriteCallTestInfo(szInfo);
	if(g_nGatewayType == GATEWAY_TYPE_DIGIT)
	{//数字网关，IP
		pgwCh->nGroupIndex = nSrcGroup;
		int nCallOutCh;
		{
			if((nCallOutCh = FindPSTNChFromGroup(nDstGroup)) == -1)
			{
				pgwCh->nDstGroup = nDstGroup;
				NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_RESOURCE);
				WriteCallTestInfo("Can't search idle PSTN callout ch, call test is over!\n---------------------------------------------------\n");
				pgwCh->bCallTest = FALSE;
				return;	
			}
			pgwBindCh = GetGwCh(nCallOutCh);
		}
		sprintf(szInfo,"Search idle PSTN callout ch %d",nCallOutCh);
		WriteCallTestInfo(szInfo);
		g_nCurUsedDGTCh++;	
		pgwCh->nBindCh = pgwBindCh->nCh;
		pgwBindCh->nBindCh = pgwCh->nCh;
		CtiSetIPOctId(pgwCh->nCh, pgwCh->nBindCh);
		pgwBindCh->bCallTest = TRUE;
		NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
	}
	NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
}

//IP通道外呼测试
void IPHandleCallOutTest(int nIndex, char* pCallerId, char* pCalledId, char *pOriCalledId, char *pSiptrunkaddr)
{
	PGWCH pgwCh = NULL;
	PGWCH pgwBindCh = NULL;
	int nCh = -1;
	char szInfo[256] = { 0 };

#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
	//先搜索一个空闲的IP通道
	if ((nCh = CtiSearchIdleCallOutCh(0x100, 0)) == -1)
	{
		WriteCallTestInfo("Can't find idle ip ch, call test is over!\n---------------------------------------------------\n");
		return;
	}
	sprintf(szInfo, "Find idle ip ch %d.", nCh);
	WriteCallTestInfo(szInfo);
#else
	//先搜索一个PCM的空闲通道
	for (int i = 0; i < g_nMaxPcmNum; i++)
	{
		nCh = CtiSearchIdleCallOutCh(0xc02, i);
		if (nCh != -1)
		{
			break;
		}
	}
	if (nCh == -1)
	{
		WriteCallTestInfo("Can't find idle pstn ch, call test is over!\n---------------------------------------------------\n");
		return;
	}

	sprintf(szInfo, "Find idle pstn ch %d.", nCh);
	WriteCallTestInfo(szInfo);
#endif

	pgwCh = GetGwCh(nCh);
	pgwCh->bCallTest = TRUE;

	//获取主叫号码
	strcpy(pgwCh->szCallerId, pCallerId);

	//获取被叫号码			
	strcpy(pgwCh->szCalledId, pCalledId);



#if defined (SBO2000_MO)
	int nTrunkIndex = 0;
#else
	int nTrunkIndex = FindSIPTrunkFromGroup(nIndex);
	if (nTrunkIndex < 0)
	{
		WriteCallTestInfo("Can't find sip trunk from group, call test is over!\n---------------------------------------------------\n");
		pgwCh->bCallTest = FALSE;
		return;
	}
	sprintf(szInfo, "Find sip trunk %d from group.", nTrunkIndex);
	WriteCallTestInfo(szInfo);
#endif

	//查找外呼的IP通道
	int nCallOutCh;
	if ((nCallOutCh = CtiSearchIdleCallOutCh(0x100, 0)) == -1)
	{
		WriteCallTestInfo("Can't search idle IP callout ch, call test is over!\n---------------------------------------------------\n");
		pgwCh->bCallTest = FALSE;
		return;
	}
	sprintf(szInfo, "Search idle IP callout ch %d.", nCallOutCh);
	WriteCallTestInfo(szInfo);
	pgwBindCh = GetGwCh(nCallOutCh);

	if (IsIpv6(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr))
		sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"[%s]:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);						
	else
		sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"%s:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);

	pgwBindCh->nRemoteId = nTrunkIndex;
	pgwBindCh->nDstGroup = nIndex;
	
#if defined (SBO2000_MO)
	sprintf(pgwBindCh->szCallTestDstSipTrkIp, "%s", pSiptrunkaddr);
#endif

	pgwCh->nBindCh = pgwBindCh->nCh;
	pgwBindCh->nBindCh = pgwCh->nCh;
	CtiSetIPOctId(pgwCh->nBindCh, pgwCh->nCh);
	pgwBindCh->bCallTest = TRUE;

	NextCallDir(__LINE__, pgwCh, CALL_IN);
	NextCallDir(__LINE__, pgwBindCh, CALL_OUT);
	NextStat(__LINE__, pgwBindCh, GWS_OUT_MAKE_CALL);

}

//IP通道测试DTMF(带内) 
void IPHandleSendDt(int nIndex,char * szDt)
{
	int nCallOutCh = 0; 
	char szInfo[256] = {0};
	PGWCH pgwCh = NULL;
	
	//查找外呼测试中的IP通道
	for (nCallOutCh = 0; nCallOutCh <= g_nMaxCh; nCallOutCh++)
	{
		pgwCh = GetGwCh(nCallOutCh);
		if (pgwCh&&pgwCh->nChType != CTI_SIP_CH)
		{
			break;
		}
		
		if (pgwCh&&pgwCh->bCallTest == TRUE&&pgwCh->nState == GWS_OUT_CONNECTED)
		{
			break;
		}
	}

	if (!pgwCh || pgwCh->nChType != CTI_SIP_CH || nCallOutCh == g_nMaxCh)
	{
		sprintf(szInfo,"Can't find IP ch in testing, send dtmf is over!\n---------------------------------------------------\n");
		WriteCallTestInfo(szInfo);
		return;
	}

	if (-1 == CtiTxDtmf(nCallOutCh,szDt,-1))
	{
		sprintf(szInfo,"ch %d send dtmf(%s)  failed!",nCallOutCh,szDt);
		WriteCallTestInfo(szInfo);
		sprintf(szInfo,"CtiTxDtmf(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCallOutCh,szDt,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
		WriteCallTestInfo(szInfo);
		WriteCallTestInfo("---------------------------------------------------\n");
		return;
	}
	sprintf(szInfo,"ch %d send dtmf(%s)  finish!",nCallOutCh,szDt);
	WriteCallTestInfo(szInfo);
}


BYTE GetSIPRejectReason(int ch, int nChType)
{
  	BYTE aIsupBtSigKB[300];
	BYTE aIsdnBtSigKB[300];
	BYTE aSs1BtSigKB[300];
	int nFailReason = 0;
	int nSipReason = 0;
	int nbtSigKB = 5;

	memset(aIsupBtSigKB, 5, 300);
	memset(aIsdnBtSigKB, 5, 300);
	memset(aSs1BtSigKB, 4, 300);
	//now isup can support default aBtSigKB value
	aIsupBtSigKB[1] = 10;
	aIsupBtSigKB[17] = 2;
	aIsupBtSigKB[18] = 5;
	aIsupBtSigKB[20] = 9;
	aIsupBtSigKB[21] = 4;
	aIsupBtSigKB[28] = 3;

	//now isdn can support default aBtSigKB value
	aIsdnBtSigKB[17] = 2;
	aIsdnBtSigKB[18] = 5;
	aIsdnBtSigKB[21] = 4;
	aIsdnBtSigKB[1] = 6; //gb
	aIsdnBtSigKB[2] = 7;
	aIsdnBtSigKB[3] = 8;
	aIsdnBtSigKB[26] = 9;
	aIsdnBtSigKB[16] = 10;

	//now isdn can support default aBtSigKB value
	aSs1BtSigKB[86] = 2;
	aSs1BtSigKB[103] = 4;
	aSs1BtSigKB[4] = 7;
	aSs1BtSigKB[10] = 3;

	//find to btSigKB value
	nFailReason=SsmGetAutoDialFailureReason(ch); //sip nFailReason's value of range from 400 to 606

	if(nFailReason >=400 && nFailReason <=606)
	{
		if(nChType == CTI_SS1_CH)
		{
			nbtSigKB = aSs1BtSigKB[nFailReason-400]; 
		}
		else
		{
			nSipReason = g_aSIPReason[nFailReason-400]; //55
			if(nSipReason>=0 && nSipReason<SIP_REASON_MAX)
			{	
				//fetch nbtSigKB accordding the SipReason of value 
				if(nChType == CTI_ISUP_CH)
				{
					nbtSigKB = aIsupBtSigKB[nSipReason];
				}
				else if(nChType == CTI_ISDN_USER_CH || nChType == CTI_ISDN_NET_CH)
				{
				 	nbtSigKB = aIsdnBtSigKB[nSipReason];
				}
			}
		}
	}
	else
	{
		if(nChType == CTI_SS1_CH)
			nbtSigKB = 4;
	}
	return nbtSigKB;
}

//IP处理呼出通道
void IPHandleCallOutCh(PGWCH pgwCh)
{
	int ActiveSession;
	PGWCH pgwBindCh = NULL;
	map<string,PSIPRESOURCE>::iterator iter;
	map<int, PCDRINFO>::iterator iter2;
	map<string,PUSERINFO>::iterator iter3;
	PSIPRESOURCE pTmp = NULL;
	PVos11KeyInfo pVos11KeyInfo = NULL;
	PCDRINFO pCdrInfo = NULL;
	SYSTEMTIME st;
	int nCntType = 0;
	char szInfo[256] = {0};
	char szcmd[256] = {0};
	char szFrDstSiptrunkAddr[MAX_REMOTE_ADDRESS_LENGTH] = "";
	int nLength = 0;
	char szRegAddr[MAX_REMOTE_ADDRESS_LENGTH];
	int nRegisterPort = 5060;
	int i = 0;
	int nIPId = 0;
	int nCallTime = 0;
	map<string,regInfoSetting>::iterator callerIter;
	struct timeval stLastCallTime;
	int nCallerCount = 0;
	int nEmCh = -1;
	DWORD  dwLastCallTime = 0;
	DWORD  dwCurCallTime = 0;

	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:	break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_OUT_MAKE_CALL:	//呼出阶段，进行拨号

		{
			int nSrcGroup;
			bool bSrcIsGroup;
			bool bExistSecId = FALSE;
			int nLineType = LINE_TYPE_TDM;
			char szCallerId[256];
			char szTmpCallerId[256] = {0};
			char szTmpCalledId[256] = {0};
			char szTmpOriginalCalledId[256] = {0};
			char szRegisterAddr[512] = "\0";
			char szSecondCallerID[256] = "\0";
			char szOriginalCalledInfo[256] = "\0";
			char szRemoteAddr[512];
			int nRemotePort;
			int nRegId = -1;
			int nMatchPrefix;
			char szP_Asserted_Identity[256] = "\0";
			pgwCh->nTmpModifyCallerpool = nIsModifyCallerpool;
			char szTmpCallNum[256] = "\0";//DS-63197,每通通话最多占用一个号码资源
			pgwCh->nSizeCalleridpool = 0;
			
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}	
			pgwBindCh->nsrcsiptrunkgroup = getSrcsiptrunkgroup(pgwBindCh->nCh);
			AnalyzeCallInInfo(pgwBindCh,&nSrcGroup,&bSrcIsGroup);

			SIPTRUNKPARAM stSipTrunkParam;
			memset(&stSipTrunkParam, 0, sizeof(SIPTRUNKPARAM));
			stSipTrunkParam.bSendRel = g_sip4Call[pgwCh->nRemoteId].bSendRel;
			stSipTrunkParam.bEnableSipSessionExpires = g_sip4Call[pgwCh->nRemoteId].bEnableSipSessionExpires;
			stSipTrunkParam.nSipSessionExpiresMin = g_sip4Call[pgwCh->nRemoteId].nSipSessionExpiresMin;
			stSipTrunkParam.nSipSessionExpires = g_sip4Call[pgwCh->nRemoteId].nSipSessionExpires;
			stSipTrunkParam.bInviteAddToContent = g_sip4Call[pgwCh->nRemoteId].bInviteAddToContent;
			strncpy(stSipTrunkParam.szSipInviteToContent, g_sip4Call[pgwCh->nRemoteId].szSipInviteToContent, MAX_NAME_LENGTH);
			CtiSetParam(pgwCh->nCh, g_sip4Call[pgwCh->nRemoteId].nIndex, g_sip4Call[pgwCh->nRemoteId].nSendDTMFType, g_sip4Call[pgwCh->nRemoteId].nFaxMode, (void *)&stSipTrunkParam);
#ifdef SBO2000_MO
			if (CtiIpGetMessageFieldA(pgwCh->nBindCh,"Sbo2000dsttrunkip",szFrDstSiptrunkAddr,&nLength) >= 0)
			{
				if(nLength-2 >= 0 && szFrDstSiptrunkAddr[nLength-2] == '\r')
					szFrDstSiptrunkAddr[nLength-2] = '\0';
				for(int i=0; i<MAX_SIP_TRUNKS; i++)
				{
					if(strcmp(g_szFrSipTrunkAddr[i],szFrDstSiptrunkAddr) == 0)
					{
						CtiSetParam(pgwCh->nCh, g_sip4Call[pgwCh->nRemoteId].nIndex, g_sip4Call[pgwCh->nRemoteId].nSendDTMFType, g_nFrFaxmode[i], (void *)&stSipTrunkParam);
						break;
					}
				}
			}
#endif		
			//按照呼入方决定线路类型
			if(pgwCh->nChType != CTI_SIP_CH) nLineType = LINE_TYPE_IP;
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
			nLineType = LINE_TYPE_OTHER;
#endif	
			if (g_nMaxPcmNum > 0 && pgwBindCh->nChType == CTI_SIP_CH) nLineType = LINE_TYPE_IP;
			
			nIPId = g_sip4Call[pgwCh->nRemoteId].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[pgwCh->nRemoteId].nIPId;
			g_nChNumOnEth[nIPId]++;
			if (g_globalrule.bEthResource && g_nChNumOnEth[nIPId]>g_globalrule.nEthResourceNum)
			{
				pgwCh->nFinRsn = FIN_RSN_SIPTRUNK_NORESOURCE;
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}

			if (pgwCh->nChType == CTI_SIP_CH)
			{
				if (g_nGatewayType == GATEWAY_TYPE_DIGIT)
				{
						if(!pgwCh->bCallTest)
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
							CtiGetPhoNumStr(pgwBindCh->nCh,szSecondCallerID,!g_globalrule.nSIPCalledIdPalce);
#else
							//数字网关增加SBC功能
							if (g_nMaxPcmNum > 0 && pgwBindCh->nChType == CTI_SIP_CH)
							{
								CtiGetPhoNumStr(pgwBindCh->nCh,szSecondCallerID,!g_globalrule.nSIPCalledIdPalce);
							}
							else
							{
								//strcpy(szSecondCallerID, CtiGet1stPhoNumStrA(pgwBindCh->nCh));
								strcpy(szSecondCallerID, pgwBindCh->szCalledId);
							}
							
#endif
						else
							strcpy(szSecondCallerID, pgwBindCh->szOriCalledID);
						if (strlen(szSecondCallerID) > 0 && strcmp(szSecondCallerID,pgwBindCh->szCalledId))
						{
							LogWrite(LOG_INFO,"The SecondCallerID is %s, szCalledId %s, line %d",szSecondCallerID, pgwBindCh->szCalledId, __LINE__);
							bExistSecId = TRUE;
							TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwBindCh->szCallerId,pgwBindCh->szCalledId,szSecondCallerID,
										szTmpOriginalCalledId,DIR_ORICALLEE,nLineType,bExistSecId);
							strcpy(szSecondCallerID,szTmpOriginalCalledId);
#if !defined(SBC_500) && !defined(SBC_1000)  && !defined(SBC60)
							if(pgwCh->nChType == CTI_ISUP_CH || pgwBindCh->nChType == CTI_ISUP_CH)
							{//	原被叫号码设置在to字段,OS-12193
								if(g_isupParam.bSetToPhoNumStr)
								{
									LogWrite(LOG_INFO,"enter CtiSipSetInviteInfoat line %d\n", __LINE__);
									CtiSipSetInviteInfo(pgwCh->nCh,"to->username",szSecondCallerID);
								}
							}
							else
							{
								CtiSipSetInviteInfo(pgwCh->nCh,"to->username",szSecondCallerID);
							}
#endif
						}
				}
			}
#if defined(SBC_500)||defined(SBC_1000) ||defined(SBC60)
			nLineType = LINE_TYPE_OTHER;
			GetRemoteAddr(pgwCh->nBindCh,szRemoteAddr,&nRemotePort);

	#if defined(SBO2000_MO)
			if (pgwCh->bCallTest)
			{
				nSrcGroup = 0;
			}
	#else
		#ifndef UNIWAY_FR

			if (1 == g_globalrule.nEnablePolicy)
			{
				nSrcGroup = GetVosGroupIndex();
			}
			else
			{
				if(FindSIPTrunk(szRemoteAddr,nRemotePort,0,&nSrcGroup) == -1)
					nSrcGroup = GetGroupIndex(pgwBindCh->szCallerId);
			}	
		#endif
	#endif
#endif

#ifndef UNIWAY_FR
			//数字网关增加SBC功能
			if (g_nMaxPcmNum > 0 && pgwBindCh->nChType == CTI_SIP_CH)
			{
				GetRemoteAddr(pgwCh->nBindCh,szRemoteAddr,&nRemotePort);
				if(FindSIPTrunk(szRemoteAddr,nRemotePort,0,&nSrcGroup) == -1)
					nSrcGroup = GetGroupIndex(pgwBindCh->szCallerId);
			}
#endif			
			////////////////////////////////////////
			if (g_AreaCodeWith0)    //PSTN->IP主叫变换，主叫先添加区号后再进行号码变换 DS-46046
			{
				char callerBuf[PHONE_NO_LENGTH] = {0};
				char calledBuf[PHONE_NO_LENGTH] = {0};

				strncpy(callerBuf, pgwBindCh->szCallerId, PHONE_NO_LENGTH);
				strncpy(calledBuf, pgwBindCh->szCalledId, PHONE_NO_LENGTH);

				//start add by fangbo for DS-46046, 2016-05-23
				//加区号的座机号 重新赋值, 改为去0区号+号码
				if ((12 == strlen(callerBuf) && ((strncmp(callerBuf, "013", 3)) && (strncmp(callerBuf, "014", 3)) && 
										(strncmp(callerBuf, "015", 3)) && (strncmp(callerBuf, "016", 3)) && (strncmp(callerBuf, "017", 3)) && 
										(strncmp(callerBuf, "018", 3)) && (strncmp(callerBuf, "019", 3)))) || 
					(11 == strlen(callerBuf) && ((!strncmp(callerBuf, "01", 2)) || (!strncmp(callerBuf, "02", 2))))) 
				{
					sprintf(callerBuf, "%s", callerBuf+1);
				}
				//end add by fangbo for DS-46046, 2016-05-23

				/* 主叫先添加区号再进行号码变换 */
				if(g_Pstn2IPCallerAddCode) //主叫自动添加
				{
					InAddCallAreaNumber(callerBuf, DIR_CALLER);
				}

				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								callerBuf,pgwBindCh->szCalledId,"",
								szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);

				//++start++ add by fangbo for DS-51830, 2017-02-15
				if (g_nEnableAreaCodePriority == 0)    //默认号码变换后添加区号
				{
					/** 被叫 **/
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
									pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
									szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
					if(g_Pstn2IPCalledAddCode) //被叫自动添加
					{
						InAddCallAreaNumber(szTmpCalledId, DIR_CALLEE);
					}
				}
				else
				{//号码变换前添加区号
					if(g_Pstn2IPCalledAddCode) //被叫自动添加
					{
						InAddCallAreaNumber(calledBuf, DIR_CALLEE);
					}
					
					/** 被叫 **/
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
									pgwBindCh->szCallerId,calledBuf,"",
									szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
				}
				//++end++ add by fangbo for DS-51830, 2017-02-15
			}
			else     //原先的功能
			{
				//+++start+++ mod by fangbo for DS51830, 2017-02-15
				if (g_nEnableAreaCodePriority == 0)    //默认号码变换后添加区号
				{
#if defined(SBO2000_MO)
					TranselatePhoneNo(pgwBindCh->nsrcsiptrunkgroup,bSrcIsGroup,
												pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
												szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
#else
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
							pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
							szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
#endif
					if (g_globalrule.nPSTNCallForWarding == 3 && pgwCh->nGroupIndex == g_globalrule.nPSTNCallFWDRMTSipTrunkGId)
					{
						strcpy(szTmpCalledId, pgwBindCh->szCalledId);					
					}
					else
					{
#if defined(SBO2000_MO)
						TranselatePhoneNo(pgwBindCh->nsrcsiptrunkgroup,bSrcIsGroup,
												pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
												szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
#else
						TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
											pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
											szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
#endif
					}

		            //+++START+++added by gb for DS-44436 实现支持PSTN->IP主/被可选择的自动加区号功能
					if(g_Pstn2IPCallerAddCode) //主叫自动添加
					{
						InAddCallAreaNumber(szTmpCallerId, DIR_CALLER);
					}
					if(g_Pstn2IPCalledAddCode) //被叫自动添加
					{
						InAddCallAreaNumber(szTmpCalledId, DIR_CALLEE);
					}
					//+++END+++added by gb for DS-44436 实现支持PSTN->IP主/被可选择的自动加区号功能
				}
				else
				{//号码变换前添加区号
					char szTemCallerId[256] = {0};
					char szTemCalledId[256] = {0};

					strncpy(szTemCallerId, pgwBindCh->szCallerId, sizeof(szTemCallerId));
					strncpy(szTemCalledId, pgwBindCh->szCalledId, sizeof(szTemCalledId));

		            //+++START+++added by gb for DS-44436 实现支持PSTN->IP主/被可选择的自动加区号功能
					if(g_Pstn2IPCallerAddCode) //主叫自动添加
					{
						InAddCallAreaNumber(szTemCallerId, DIR_CALLER);
					}
					if(g_Pstn2IPCalledAddCode) //被叫自动添加
					{
						InAddCallAreaNumber(szTemCalledId, DIR_CALLEE);
					}
					//+++END+++added by gb for DS-44436 实现支持PSTN->IP主/被可选择的自动加区号功能

					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
												szTemCallerId,szTemCalledId,"",
												szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);			
					if (g_globalrule.nPSTNCallForWarding == 3 && pgwCh->nGroupIndex == g_globalrule.nPSTNCallFWDRMTSipTrunkGId)
					{
						strcpy(szTmpCalledId, pgwBindCh->szCalledId);					
					}
					else
					{
						TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
												szTemCallerId,szTemCalledId,"",
												szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
					}
				}
				//+++end+++ mod by fangbo for DS51830, 2017-02-15				
			}

			//++start++ add by fangbo for DS-52475, 2017-03-20
#if defined(SBC_500) ||defined(SBC60)
			AreaCodeSet(szTmpCalledId);
#endif
			//++end++ add by fangbo for DS-52475, 2017-03-20
			
			//数字网关增加SBC功能
			if (g_nMaxPcmNum > 0 && pgwBindCh->nChType == CTI_SIP_CH)
			{
				AreaCodeSet(szTmpCalledId);
			}

#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SBC60)
			if(!g_globalrule.nSIPCalledIdPalce)
			{//to=>被叫，request=>原被叫			
				if(pgwCh->nChType == CTI_ISUP_CH || pgwBindCh->nChType == CTI_ISUP_CH)
				{// 原被叫号码设置在to字段,OS-12193
					if(g_isupParam.bSetToPhoNumStr)
					{
						LogWrite(LOG_INFO,"enter CtiSipSetInviteInfoat line %d\n", __LINE__);
						CtiSipSetInviteInfo(pgwCh->nCh,"to->username",szTmpCalledId);
					}
				}
				else
				{
					CtiSipSetInviteInfo(pgwCh->nCh,"to->username",szTmpCalledId);
				}
				if(strlen(szSecondCallerID) > 0)
					strcpy(szTmpCalledId,szSecondCallerID);
			}
#endif
			
			if (pgwCh->bCallTest && g_globalrule.nTelToIPFirstRule == ROUTE_FIRST)
			{
				sprintf(szInfo,"TranselatePhoneNo, CallerId: %s-->%s, CalledId: %s-->%s",pgwBindCh->szCallerId,szTmpCallerId,pgwBindCh->szCalledId,szTmpCalledId);
				WriteCallTestInfo(szInfo);
			}

			strcpy(szCallerId,pgwBindCh->szCallerId);

//only 3016 2060l 2120 2120s
#if defined(SMG3016) || defined(SMG2060L) || defined(P1010)

			/* start add by fangbo for OS-9364, 2016-12-27 */
			if (g_CallerInfo_Tel2IP.nEnableChCaller == 1)
			{
				SetCallerIDFromChcaller(szCallerId, &g_CallerInfo_Tel2IP, pgwBindCh);
				strcpy(szTmpCallerId,szCallerId);
			}
			else  /* end add by fangbo for OS-9364, 2016-12-27 */
#endif
			{
				//数字网关增加SBC功能
				if (g_nMaxPcmNum > 0 && pgwBindCh->nChType == CTI_SIP_CH)	//add by fangbo for SMG2180-2 bug64
				{
					;
				}
				else
				{
					nMatchPrefix = SetCallerIDFromList(szCallerId,&g_CallerInfo_Tel2IP,ROUTE_FIRST,pgwBindCh->nPCMIndex, CALL_PSTNTOIP);
					if(nMatchPrefix >= 0)
					{
						strcpy(szTmpCallerId,szCallerId);
						pgwCh->nCallerPoolPos = nMatchPrefix;
					}
				}
			}

			strcpy(pgwCh->sztmpCallerId,szTmpCallerId);
			strcpy(pgwCh->szCalledID,szTmpCalledId);
			strcpy(pgwCh->szCallerID,szTmpCallerId);
			strcpy(pgwBindCh->szCalledID,szTmpCalledId);
			strcpy(pgwBindCh->szCallerID,szTmpCallerId);
			LogWrite(LOG_INFO,"sztmpCallerId %s, line:%d",pgwCh->sztmpCallerId, __LINE__);
			if(pgwCh->nChType == CTI_SIP_CH)
			{//如果是SIP通道外呼，则呼入端可能为模拟，也可能为数字

				if(g_nGatewayType == GATEWAY_TYPE_ANALOG)
				{
					nRegId = g_tdmports[pgwBindCh->nPortIndex].nRegId;
					//先给他赋上主被叫号码
					if(nRegId == -1 || pgwCh->nRemoteId != -1)
					{//这里分组其实就是点对点
						if(g_globalrule.dwSipPortArray[g_sip4Call[pgwCh->nRemoteId].nIPId] == 5060)
							wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@%s>",
								g_tdmports[pgwBindCh->nPortIndex].szDisplayName,
								szTmpCallerId,
								g_globalrule.szLocalAddr);
						else
							wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@%s:%d>",
									g_tdmports[pgwBindCh->nPortIndex].szDisplayName,
									szTmpCallerId,
									g_globalrule.szLocalAddr,
									g_globalrule.dwSipPortArray[g_sip4Call[pgwCh->nRemoteId].nIPId]);
						if(g_sip4Call[pgwCh->nRemoteId].nRemotePort == 5060)
							wsprintf(pgwCh->szCalledId,"%s@%s",
													szTmpCalledId,
													g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
						else
							wsprintf(pgwCh->szCalledId,"%s@%s:%d",
													szTmpCalledId,
													g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,
													g_sip4Call[pgwCh->nRemoteId].nRemotePort);

						//先设置本端号码
						CtiSetTxCallerId(pgwCh->nCh,g_tdmports[pgwBindCh->nPortIndex].szDisplayName,szTmpCallerId);

						//进行远端呼叫
						if(CtiAutoDial(pgwCh->nCh,pgwCh->szCalledId) == -1)
						{//呼叫失败，啥原因？
							pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
							CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
							break;
						}
					}
					else
					{//通过服务器进行呼叫
						if(g_globalrule.sipRegister.nRemotePort == 5060)
							wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@%s>",
								g_tdmports[pgwBindCh->nPortIndex].szDisplayName,
								szTmpCallerId,
								g_globalrule.sipRegister.szRemoteAddr);
						else
							wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@%s:%d>",
								g_tdmports[pgwBindCh->nPortIndex].szDisplayName,
								szTmpCallerId,
								g_globalrule.sipRegister.szRemoteAddr,
								g_globalrule.sipRegister.nRemotePort);
						strcpy(pgwCh->szCalledId,szTmpCalledId);


						//先设置本端号码
						CtiSetTxCallerId(pgwCh->nCh,szTmpCallerId,szTmpCallerId);

						//进行远端呼叫
						if(CtiAutoDialEx(pgwCh->nCh,pgwCh->szCalledId,nRegId) == -1)
						{//呼叫失败，啥原因？
							pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
							CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
							break;
						}
					}
				}
				else
				{//数字网关的情况下
					//先设置本端号码
					if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
					{
						wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@[%s]:%d>", szTmpCallerId, szTmpCallerId, 
							g_globalrule.szLocalIpV6Array[g_sip4Call[pgwCh->nRemoteId].nIPId],
							g_globalrule.dwSipPortArray[g_sip4Call[pgwCh->nRemoteId].nIPId]);
					}
 					else
					{
					   	wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@%s:%d>", szTmpCallerId, szTmpCallerId,
							g_globalrule.szLocalIpArray[g_sip4Call[pgwCh->nRemoteId].nIPId],
							g_globalrule.dwSipPortArray[g_sip4Call[pgwCh->nRemoteId].nIPId]);
					}

#if defined(SMG3064_MO)
					if (pgwCh->nDstPcmId != -1)
					{
						char szDstPcmId[10];
						sprintf(szDstPcmId,"%d",pgwCh->nDstPcmId);
						CtiSipMsgSetHeaderA(pgwCh->nCh, "dstpcmid", szDstPcmId);
					}
#endif			
					dwCurCallTime = pgwBindCh->StartTime.tv_sec*1000 + pgwBindCh->StartTime.tv_usec/1000;
					//进行远端呼叫
					if(!strcmp(g_sip4Call[pgwBindCh->nInSIPTrunkIndex].szRemoteAddr,"0.0.0.0")
						|| (pgwCh->bCallTest && pgwCh->nRemoteId == g_globalrule.nIMSSipTrunkIndex))
					{//APP-->IMS，或者呼叫测试并且外呼至IMS方向
						pVos11KeyInfo = GetPVos11KeyInfo(szTmpCallerId);
						if(pVos11KeyInfo != NULL)
						{
							strcpy(szRegAddr,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
							nRegisterPort = g_sip4Call[pgwCh->nRemoteId].nRemotePort;
							nRegId = pVos11KeyInfo->nRegID;
						}
					}
					else if(g_sip4Call[pgwCh->nRemoteId].bRegister)
					{
						strcpy(szRegAddr,g_sip4Call[pgwCh->nRemoteId].szRegisterAddr);
						nRegisterPort = g_sip4Call[pgwCh->nRemoteId].nRegisterPort;
						nRegId = g_sip4Call[pgwCh->nRemoteId].nRegId;
					}
					if(!strcmp(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,"0.0.0.0"))
					{//标记一下呼叫方向
						pgwCh->nCallDirection = 1;
					}
					if(g_sip4Call[pgwCh->nRemoteId].bRegister
						|| !strcmp(g_sip4Call[pgwBindCh->nInSIPTrunkIndex].szRemoteAddr,"0.0.0.0")
						|| (pgwCh->bCallTest && pgwCh->nRemoteId == g_globalrule.nIMSSipTrunkIndex))
					{//注册情况下的呼叫方法，呼叫测试并且外呼至IMS方向
						if (IsIpv6(szRegAddr))
						{
							if(nRegisterPort != 5060)
								wsprintf(pgwCh->szCalledId,"%s@[%s]:%d",
										szTmpCalledId,szRegAddr,nRegisterPort);
							else
								wsprintf(pgwCh->szCalledId,"%s@[%s]",
										szTmpCalledId,szRegAddr);
							sprintf(szRegisterAddr,"[%s]:%d",szRegAddr,nRegisterPort);
							sprintf(pgwCh->szRemoteAddr,"[%s]:%d",szRegAddr,nRegisterPort);
						}
						else
						{
							if(nRegisterPort != 5060)
								wsprintf(pgwCh->szCalledId,"%s@%s:%d",
										szTmpCalledId,szRegAddr,nRegisterPort);
							else
								wsprintf(pgwCh->szCalledId,"%s@%s",
										szTmpCalledId,szRegAddr);
							sprintf(szRegisterAddr,"%s:%d",szRegAddr,nRegisterPort);
							sprintf(pgwCh->szRemoteAddr,"%s:%d",szRegAddr,nRegisterPort);
						}

#if !defined(SMG3064_MO) && !defined(SBO2000_MO) 						
						BOOL bFlg = true;
						int nCallCnt = 0;
						DWORD dwLastCallTime = 0;
						DWORD dwCurCallTime = GetTickCount();
						if (g_globalrule.bCallTimeFlag)
						{//能走到这里代表注册账号肯定存在并且注册成功
							bFlg = false;
							BOOL bSipSend = false;
							int nUseWho = 0;
							int nCallTime = 0;
							
							vector<SIPACCOUNT>::iterator iterSave;
							if (!g_globalrule.bRegUserRoundFlag)
							{//如果号码轮询没有开启
								nUseWho = 0;
								if (0 == strcmp(szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szUserName))
								{
									if (!g_sip4Call[pgwCh->nRemoteId].bByUsed)
									{//号码没有被使用
										bFlg = true;
										nUseWho = 2;
										nCallTime = g_sip4Call[pgwCh->nRemoteId].nCallTime;
										nCallCnt = g_sip4Call[pgwCh->nRemoteId].nCallCnt;
										dwLastCallTime = g_sip4Call[pgwCh->nRemoteId].dwLastCallTime;
									}
								}
								else
								{
									SmartLock smtLock(&g_csConfigLock);
									smtLock.SLock();
									for (vector<SIPACCOUNT>::iterator iter2=g_vSipAccount.begin(); iter2!=g_vSipAccount.end(); iter2++)
									{
										if (iter2->nSipTrunkIndex==pgwCh->nRemoteId && !strcmp(iter2->szUserName, szTmpCallerId))
										{
											if (iter2->bByUsed)
											{
												break;
											}
											bFlg = true;
											nUseWho = 1;
											nCallTime = iter2->nCallTime;
											nCallCnt = iter2->nCallCnt;
											dwLastCallTime = iter2->dwLastCallTime;
											iterSave = iter2;
											break;
										}
									}
									smtLock.SUnLock();
								}
								if (g_globalrule.nMaxCallTime != 0 && nCallTime >= g_globalrule.nMaxCallTime)
								{//超额
									bFlg = false;
								}
								else if (g_globalrule.bOverClockingEnable 
									&& (nCallCnt>=g_globalrule.nOverClockingValueSet
										|| dwCurCallTime-dwLastCallTime<g_globalrule.nCallerInterval))
								{//超额次数 或者 间隔的时间不足
									bSipSend = true;
									bFlg = false;
								}
							}
							else
							{//如果开启了号码轮询
								int i = 0;
								nUseWho = 0;

								//通过比较总的通话时长或次数，选择剩余通话时间或次数最多的号码呼出
								int nSaveCallTime = g_globalrule.nMaxCallTime + 1;
								int nSaveCallCnt = g_globalrule.nOverClockingValueSet + 1;

								SmartLock smtLock(&g_csConfigLock);
								smtLock.SLock();
								for (vector<SIPACCOUNT>::iterator iter2 = g_vSipAccount.begin(); iter2 != g_vSipAccount.end(); iter2++, i++)
								{//先查看注册账号
									if (iter2->nRegId == -1 || (CtiSipGetRegStatus(iter2->nRegId) < 0) || (g_globalrule.nAllowFailedCnt!=0 && iter2->nCallFalseCnt >= g_globalrule.nAllowFailedCnt))
									{//账号不可用
										continue;
									}
									if(iter2->nSipTrunkIndex == pgwCh->nRemoteId && !iter2->bByUsed)
									{
										if (g_globalrule.bCallerPrefixGroping && strcmp("*", iter2->szCallerPrefix) != 0)
										{
											if (strncmp(pgwCh->sztmpCallerId, iter2->szCallerPrefix, strlen(iter2->szCallerPrefix)) != 0)
											{//先匹配主叫前缀，如果前缀不符合就查找下一个， *表示任何号码
												continue;
											}
										}

										if (g_globalrule.nMaxCallTime == 0)
										{//额定时间(关)
											if (!g_globalrule.bOverClockingEnable)

											{//次数(关)
												iterSave = iter2;
												nUseWho = 1;
												bFlg = true;
											}
											else
											{//次数(开)
												bSipSend = true;
												nCallCnt = iter2->nCallCnt;
												dwLastCallTime = iter2->dwLastCallTime;
												if (nCallCnt<g_globalrule.nOverClockingValueSet 
													&& nSaveCallCnt>nCallCnt
													&& dwCurCallTime-dwLastCallTime>=g_globalrule.nCallerInterval)
												{
													iterSave = iter2;
													nSaveCallCnt = nCallCnt;
													nUseWho = 1;
													bFlg = true;
												}
											}
										}

										if (g_globalrule.nMaxCallTime != 0)
										{//额定时间(开)
											if (!g_globalrule.bOverClockingEnable)

											{//次数(关)
												nCallTime = iter2->nCallTime;
												if (nCallTime<g_globalrule.nMaxCallTime && nSaveCallTime>nCallTime)
												{//是不是时间短
													iterSave = iter2;
													nSaveCallTime = nCallTime;
													nUseWho = 1;
													bFlg = true;
												}
											}
											else
											{//次数(开)   次数优先级高
												nCallTime = iter2->nCallTime;
												if (nCallTime < g_globalrule.nMaxCallTime)
												{//还有时间
													bSipSend = true;
													nCallCnt = iter2->nCallCnt;
													dwLastCallTime = iter2->dwLastCallTime;
													if (nCallCnt<g_globalrule.nOverClockingValueSet 
														&& nSaveCallCnt>nCallCnt 
														&& dwCurCallTime-dwLastCallTime>=g_globalrule.nCallerInterval)
													{
														iterSave = iter2;
														nSaveCallCnt = nCallCnt;
														nUseWho = 1;
														bFlg = true;
													}
												}
											}
										}
									}
								}
								smtLock.SUnLock();
								//在查看中继账号
								bool bFindNextReg = true;							
								if (-1 != g_sip4Call[pgwCh->nRemoteId].nRegId && !(CtiSipGetRegStatus(g_sip4Call[pgwCh->nRemoteId].nRegId) < 0) && !g_sip4Call[pgwCh->nRemoteId].bByUsed && 
										(g_globalrule.nAllowFailedCnt==0 || g_sip4Call[pgwCh->nRemoteId].nCallFalseCnt < g_globalrule.nAllowFailedCnt))
								{
									if (g_globalrule.bCallerPrefixGroping && strcmp("*", g_sip4Call[pgwCh->nRemoteId].szCallerPrefix) != 0)
									{
	               						if (strncmp(pgwCh->sztmpCallerId, g_sip4Call[pgwCh->nRemoteId].szCallerPrefix, strlen(g_sip4Call[pgwCh->nRemoteId].szCallerPrefix)) != 0)
										{//先匹配主叫前缀，如果前缀不符合就查找下一个， *表示任何号码
											bFindNextReg = false;
										}
									}
									if (bFindNextReg)
									{
										if (g_globalrule.nMaxCallTime == 0)
										{//额定时间(关)
											if (!g_globalrule.bOverClockingEnable)

											{//次数(关)
												nUseWho = 2;
												bFlg = true;
											}
											if (g_globalrule.bOverClockingEnable)
											{//次数(开)
												bSipSend = true;
												nCallCnt = g_sip4Call[pgwCh->nRemoteId].nCallCnt;
												dwLastCallTime = g_sip4Call[pgwCh->nRemoteId].dwLastCallTime;
												if (nCallCnt<g_globalrule.nOverClockingValueSet
													&& nSaveCallCnt>nCallCnt
													&& dwCurCallTime-dwLastCallTime>=g_globalrule.nCallerInterval)
												{
													nUseWho = 2;
													bFlg = true;
												}
											}
										}

										if (g_globalrule.nMaxCallTime != 0)
										{//额定时间(开)
											if (!g_globalrule.bOverClockingEnable)
											{//次数(关)
												nCallTime = g_sip4Call[pgwCh->nRemoteId].nCallTime;
												if (nCallTime<g_globalrule.nMaxCallTime && nSaveCallTime>nCallTime)
												{//是不是时间短
													nUseWho = 2;
													bFlg = true;
												}
											}
											if (g_globalrule.bOverClockingEnable)
											{//次数(开)   次数优先级高
												nCallTime = g_sip4Call[pgwCh->nRemoteId].nCallTime;
												if (nCallTime < g_globalrule.nMaxCallTime)
												{//还有时间
													bSipSend = true;
													nCallCnt = g_sip4Call[pgwCh->nRemoteId].nCallCnt;
													dwLastCallTime = g_sip4Call[pgwCh->nRemoteId].dwLastCallTime;
													if (nCallCnt<g_globalrule.nOverClockingValueSet 
														&& nSaveCallCnt>nCallCnt
														&& dwCurCallTime-dwLastCallTime>=g_globalrule.nCallerInterval)
													{
														nUseWho = 2;
														bFlg = true;
													}
												}
											}
										}
									}
								}
							}
							if (bFlg)
							{
								if (nUseWho == 1)
            					{//使用注册
            						memcpy(szTmpCallerId, iterSave->szUserName, sizeof(szTmpCallerId));
									memcpy(pgwCh->sztmpCallerId, szTmpCallerId, sizeof(pgwCh->sztmpCallerId));
									iterSave->bByUsed = true;
									++ iterSave->nCallCnt;
									bFlg = true;
            					}
            					else if (nUseWho == 2)
            					{//使用中继
            						memcpy(szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szUserName, sizeof(szTmpCallerId));
									memcpy(pgwCh->sztmpCallerId, szTmpCallerId, sizeof(pgwCh->sztmpCallerId));
									g_sip4Call[pgwCh->nRemoteId].bByUsed = true;
									++ g_sip4Call[pgwCh->nRemoteId].nCallCnt;
									bFlg = true;
            					}
							}
							else if (!(g_globalrule.bRegUserRoundFlag && g_globalrule.bCallerPrefixGroping))
							{//如果开启了分组模式，即使匹配失败也不会直接拒绝，而是走原来的流程，看是否能匹配相同的SIP账号，如果匹配上还是能成功外呼
								if (bSipSend)
								{
									pgwCh->nFinRsn = FIN_RSN_OVERCLOCKING;
								}
								else
								{
									pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
								}
								if (pgwCh->bCallTest)
								{
									sprintf(szInfo,"username not regist(%d,%s,%d) failed.",pgwCh->nCh,pgwCh->szCalledId,nRegId);
									WriteCallTestInfo(szInfo);
								}
								LogWrite(LOG_INFO,"not find sip count, ch %d line:%d",pgwCh->nCh, __LINE__);
								CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
								NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
								break;
							}
						}
#endif
						if(g_sip4Call[pgwCh->nRemoteId].bRegister 
							&& strcmp(szTmpCallerId,g_sip4Call[pgwCh->nRemoteId].szUserName))
						{//如果主叫号码和SIP中继用户名不同，需要从SIP账户中查找对应用户名
							SmartLock smtLock(&g_csConfigLock);
							smtLock.SLock();
							for (vector<SIPACCOUNT>::iterator iter2 = g_vSipAccount.begin();iter2 != g_vSipAccount.end();iter2++)
							{
								if(iter2->nSipTrunkIndex == pgwCh->nRemoteId && !strcmp(iter2->szUserName,szTmpCallerId))
								{
									nRegId = iter2->nRegId;
									break;
								}
							}
							smtLock.SUnLock();
						}
						CtiSipSetRegInfo(pgwCh->nCh,szRegisterAddr,nRegId);
						if(g_globalrule.nEnablePAID && g_globalrule.nKeepFromNumber)
						{
							if(dwIP2IPRangeCount > 0)
							{
								if(strlen(szTmpCallNum) > 0)
								{
									strcpy(pgwBindCh->szCallerId,szTmpCallNum);
								}
								else
								{
									pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
									if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], pgwBindCh->szCallerId)) != -1)
									{
										operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
										strcpy(szTmpCallNum,pgwBindCh->szCallerId);
										pgwCh->nSizeCalleridpool++;
									}
								}
								strcpy(g_pchmng[pgwCh->nCh].szCallerId, pgwBindCh->szCallerId);
							}
							CtiSetTxCallerId(pgwCh->nCh,pgwBindCh->szCallerId,pgwBindCh->szCallerId);
						}
                        else
						{
							if(!g_globalrule.nEnablePAID && dwIP2IPRangeCount > 0)
							{
								if(strlen(szTmpCallNum) > 0)
								{
									strcpy(szTmpCallerId,szTmpCallNum);
								}
								else
								{
									pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
									if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], szTmpCallerId)) != -1)
									{
										operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
										strcpy(szTmpCallNum,szTmpCallerId);
										pgwCh->nSizeCalleridpool++;
									}
								}
								strcpy(g_pchmng[pgwCh->nCh].szCallerId, szTmpCallerId);
							}
							CtiSetTxCallerId(pgwCh->nCh, pgwBindCh->szCallerId, szTmpCallerId);
                        }
                                
						if (g_globalrule.nEnableDiversion && strlen(szSecondCallerID) > 0)
						{//diversion,，呼转原因unconditional
							if (IsIpv6(szRegAddr))
							{
								if(g_sip4Call[pgwCh->nRemoteId].nRegisterPort != 5060)
									sprintf(szOriginalCalledInfo,"<sip:%s@[%s]:%d>;reason=unconditional",
										szSecondCallerID,szRegAddr,nRegisterPort);
								else
									sprintf(szOriginalCalledInfo,"<sip:%s@[%s]>;reason=unconditional",
										szSecondCallerID,szRegAddr);
							}
							else
							{
								if(g_sip4Call[pgwCh->nRemoteId].nRegisterPort != 5060)
									sprintf(szOriginalCalledInfo,"<sip:%s@%s:%d>;reason=unconditional",
										szSecondCallerID,szRegAddr,nRegisterPort);
								else
									sprintf(szOriginalCalledInfo,"<sip:%s@%s>;reason=unconditional",
										szSecondCallerID,szRegAddr);
							}
							CtiSipMsgSetHeaderA(pgwCh->nCh,"Diversion",szOriginalCalledInfo);
						}
						//所有呼叫都加上这两个字段，如果对方不认识也不会有什么影响！
						//if (g_sip4Call[pgwCh->nRemoteId].bIms)
						{
							//+++start+++modified by lqf for DS-47632 增加早期媒体 早期会话配置项
							memset(szInfo, 0, sizeof(szInfo));
							if (g_globalrule.bSupported100rel)
							{
								strcpy(szInfo, "100rel");
							}
							if (g_globalrule.nEnableEarlySession)
							{
								if (strlen(szInfo) > 0)
									strcpy(szInfo+strlen(szInfo), ",early-session");
								else
									strcpy(szInfo, "early-session");
							}
							if(g_globalrule.nSessionExpires)
							{
								if (strlen(szInfo) > 0)
									strcpy(szInfo+strlen(szInfo), ",timer");
								else
									strcpy(szInfo, "timer");
							}
							
							if (szInfo[0] != '\0')
							{
								CtiSipMsgSetHeaderA(pgwCh->nCh,"Supported", szInfo);
							}
							
							if(g_globalrule.nEnableEarlyMedia)
							{
								CtiSipMsgSetHeaderA(pgwCh->nCh, "P-Early-Media", "supported");
							}
							//+++end+++modified by lqf for DS-47632 增加早期媒体 早期会话配置项
							if(g_globalrule.nEnablePAID)
							{
								if(dwIP2IPRangeCount > 0)
								{
									if(strlen(szTmpCallNum) > 0)
									{
										strcpy(szTmpCallerId,szTmpCallNum);
									}
									else
									{
										pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
										if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], szTmpCallerId)) != -1)
										{
											operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
											strcpy(szTmpCallNum,szTmpCallerId);
											pgwCh->nSizeCalleridpool++;
										}
									}
									strcpy(g_pchmng[pgwCh->nCh].szCallerId, szTmpCallerId);
								}
								
								if(pVos11KeyInfo == NULL)
								{
									if (IsIpv6(szRegAddr))
										sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@[%s];user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szRegisterAddr);
									else
										sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@%s;user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szRegisterAddr);
								}
								else
								{
									if (IsIpv6(szRegAddr))
										sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@[%s];user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
									else
										sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@%s;user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
								}
							
								if (g_globalrule.nEnablePAID == 1)
								{
									CtiSipMsgSetHeaderA(pgwCh->nCh, "P-Asserted-Identity", szP_Asserted_Identity);
								}
								else
								{
									CtiSipMsgSetHeaderA(pgwCh->nCh, "P-Preferred-Identity", szP_Asserted_Identity);
								}
							}
						}


						if (g_globalrule.nPrivacyMode == 1)
						{
							CtiSipMsgSetHeaderA(pgwCh->nCh, "Privacy", "id");
						}

						//将isup消息中的usertouser信息填到invite消息中
						if (g_globalrule.bEnableUUI && pgwBindCh != NULL 
							&& (pgwBindCh->nChType == CTI_ISUP_CH || pgwBindCh->nChType == CTI_ISDN_USER_CH || pgwBindCh->nChType == CTI_ISDN_NET_CH)
							&& strlen(pgwBindCh->szUsertoUserInfo) > 0)
						{
							CtiSipMsgSetHeaderA(pgwCh->nCh, "User-to-User", pgwBindCh->szUsertoUserInfo);
						}
						

						//对方收费电话，根据配置ADD x-BRCollectCall: 1
						unsigned char ucContent[512] = {0};
						WORD BytesWritten = 0;
						if ((g_isdnParam.nCollectCall == 2) && (CtiGetIsdnParameter(pgwBindCh->nCh, 0x05, 0x4A, 0x0, ucContent, 512, &BytesWritten) >= 0))
						{
							if ((BytesWritten > 0) && (ucContent[0]&0x01 > 0))
							{
								LogWrite(LOG_WARNING, "ISDN Reverse Charging Indication! ADD x-BRCollectCall: 1 !");
								CtiSipMsgSetHeaderA(pgwCh->nCh, "x-BRCollectCall", "1");
							}	
						}

						//+++START+++added by ym for DS-42042  ims外呼测试中加类似SsmSipMsgSetHeader功能，方便调试。 2015/12/21
						if (pgwCh->bCallTest)
						{
							for (i = 0; i < IP_CALL_OUT_INVITE_FIELD_NUM; i++)
							{
								if (g_ipCallOutTestInviteField[i].bEnable &&
									strcmp(g_ipCallOutTestInviteField[i].szFiledName, "") != 0 &&
									strcmp(g_ipCallOutTestInviteField[i].szFieldContact, "") != 0)
								{
									g_ipCallOutTestInviteField[i].bEnable = FALSE;
									CtiSipMsgSetHeaderA(pgwCh->nCh, g_ipCallOutTestInviteField[i].szFiledName, g_ipCallOutTestInviteField[i].szFieldContact);
								}
							}
						}
						//+++END+++added by ym for DS-42042  ims外呼测试中加类似SsmSipMsgSetHeader功能，方便调试。 2015/12/21
						nIPId = g_sip4Call[pgwCh->nRemoteId].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[pgwCh->nRemoteId].nIPId;
						CtiSetChIPId(pgwCh->nCh, nIPId, g_sip4Call[pgwCh->nInSIPTrunkIndex].nPortId, g_sip4Call[pgwCh->nRemoteId].nSipTransportProtocol, g_sip4Call[pgwCh->nRemoteId].bUseSrtpInOffer, 
							g_sip4Call[pgwCh->nRemoteId].bIms, g_sip4Call[pgwCh->nRemoteId].szOutBoundAddr,g_sip4Call[pgwCh->nRemoteId].nOutBoundPort);
						if(CtiAutoDialEx(pgwCh->nCh,pgwCh->szCalledId,nRegId) == -1)
						{//呼叫失败，啥原因？
							pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
							if (pgwCh->bCallTest)
							{
								sprintf(szInfo,"CtiAutoDialEx(%d,%s,%d) failed.",pgwCh->nCh,pgwCh->szCalledId,nRegId);
								WriteCallTestInfo(szInfo);
							}
							CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
							break;
						}
						if (pgwCh->bCallTest)
						{
							sprintf(szInfo,"CtiAutoDialEx(%d,%s,%d) successed.",pgwCh->nCh,pgwCh->szCalledId,nRegId);
							WriteCallTestInfo(szInfo);
						}
					}
					else
					{
						if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
						{
							if(g_sip4Call[pgwCh->nRemoteId].nRemotePort != 5060)
							{	
								wsprintf(pgwCh->szCalledId,"%s@[%s]:%d",
									szTmpCalledId,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);			
							}
							else
							{
								wsprintf(pgwCh->szCalledId,"%s@[%s]",
									szTmpCalledId,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);		
							}
 							
							sprintf(pgwCh->szRemoteAddr,"[%s]:%d",g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
							//先设置本端号码
							if(g_globalrule.nEnablePAID && g_globalrule.nKeepFromNumber, pgwBindCh->szCallerId)
							{
								if(dwIP2IPRangeCount > 0)
								{
									if(strlen(szTmpCallNum) > 0)
									{
										strcpy(pgwBindCh->szCallerId,szTmpCallNum);
									}
									else
									{
										pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
										if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], pgwBindCh->szCallerId)) != -1)
										{
											operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
											strcpy(szTmpCallNum,pgwBindCh->szCallerId);
											pgwCh->nSizeCalleridpool++;
										}
									}
									strcpy(g_pchmng[pgwCh->nCh].szCallerId, pgwBindCh->szCallerId);
								}
								CtiSetTxCallerId(pgwCh->nCh,pgwBindCh->szCallerId,pgwBindCh->szCallerId);
							}
							else
							{
								if(!g_globalrule.nEnablePAID && dwIP2IPRangeCount > 0)
								{
									if(strlen(szTmpCallNum) > 0)
									{
										strcpy(szTmpCallerId,szTmpCallNum);
									}
									else
									{
										pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
										if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], szTmpCallerId)) != -1)
										{
											operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
											strcpy(szTmpCallNum,szTmpCallerId);
											pgwCh->nSizeCalleridpool++;
										}
									}
									strcpy(g_pchmng[pgwCh->nCh].szCallerId, szTmpCallerId);
								}
								CtiSetTxCallerId(pgwCh->nCh, pgwBindCh->szCallerId, szTmpCallerId);
							}
							if (g_globalrule.nEnableDiversion && strlen(szSecondCallerID) > 0)
							{//diversion,，呼转原因unconditional
								if(g_sip4Call[pgwCh->nRemoteId].nRemotePort != 5060)
									sprintf(szOriginalCalledInfo,"<sip:%s@[%s]:%d>;reason=unconditional",
										szSecondCallerID,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
								else
									sprintf(szOriginalCalledInfo,"<sip:%s@[%s]>;reason=unconditional",
										szSecondCallerID,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
								CtiSipMsgSetHeaderA(pgwCh->nCh,"Diversion",szOriginalCalledInfo);
							}
						}
						else
						{
							if(!g_sip4Call[pgwCh->nRemoteId].bSIPAgent
							|| !g_sip4Call[pgwCh->nRemoteId].bRegistered)
							{
								if(g_sip4Call[pgwCh->nRemoteId].nRemotePort != 5060)
								{	
									wsprintf(pgwCh->szCalledId,"%s@%s:%d",
										szTmpCalledId,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
								}
								else
								{
									wsprintf(pgwCh->szCalledId,"%s@%s",
										szTmpCalledId,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
								}
								sprintf(pgwCh->szRemoteAddr,"%s:%d",g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
							}
							else
							{
								wsprintf(pgwCh->szCalledId,"%s@%s",
									szTmpCalledId,g_sip4Call[pgwCh->nRemoteId].szIPAddress);
								sprintf(pgwCh->szRemoteAddr,"%s",g_sip4Call[pgwCh->nRemoteId].szIPAddress);
							}
							if(!strcmp(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,"0.0.0.0") && !pgwCh->bCallForward)
							{//IMS=>APP
								pVos11KeyInfo = GetPVos11KeyInfo(szTmpCalledId);
								if(pVos11KeyInfo != NULL && pVos11KeyInfo->bRegistered)
								{
									wsprintf(pgwCh->szCalledId,"%s@%s",szTmpCalledId,pVos11KeyInfo->szIPAddress);
									sprintf(pgwCh->szRemoteAddr,"%s",pVos11KeyInfo->szIPAddress);
								}
								else if(pVos11KeyInfo != NULL && !pVos11KeyInfo->bRegistered)
								{//客户端离线，则直接向策略服务器查询
									CtiSipMsgSetHeaderA(pgwCh->nCh,NULL,NULL);
									pgwCh->nQueryFlag = 1;
									if(PolicyServerQuery(pgwCh,POLICY_QUERY_STATUS) == -1)
									{//策略服务器不可用，播放提示
										NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_HANGUP);
										pgwBindCh->nTone = IVR_Unavailable;
										
										iter2 = g_cdrInfo.find(pgwBindCh->nCh);
										if (iter2 != g_cdrInfo.end())
										{
											pCdrInfo = (PCDRINFO)iter2->second;
											pCdrInfo->nEndReason = 2;
										}
									}
									else
									{//等待策略服务器回复，播放回铃音
										pVos11KeyInfo->bRegistered = FALSE;
										pVos11KeyInfo->bUpdateClientInfo = TRUE;
										pgwCh->bNeedMakeCall = TRUE;
										NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_POLICY);
										pgwBindCh->nTone = IVR_Echo_Ring;
										
									}
									NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_RING);
									break;
								}
							}
							if(!strcmp(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,"0.0.0.0") && pgwCh->bCallForward)
							{//需要呼叫转接至GWC
								if(g_globalrule.nCallForwardPort != 5060)
								{	
									wsprintf(pgwCh->szCalledId,"%s@%s:%d",
										szTmpCalledId,g_globalrule.szCallForwardIP,g_globalrule.nCallForwardPort);
								}
								else
								{
									wsprintf(pgwCh->szCalledId,"%s@%s",
										szTmpCalledId,g_globalrule.szCallForwardIP);
								}
								sprintf(pgwCh->szRemoteAddr,"%s:%d",g_globalrule.szCallForwardIP,g_globalrule.nCallForwardPort);

								if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
								{
									wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@[%s]:%d>", szTmpCallerId, szTmpCallerId,
										g_globalrule.szLocalIpV6Array[g_globalrule.nCallForwardLAN],
		 								g_globalrule.dwSipPortArray[g_globalrule.nCallForwardLAN]);
								}
			 					else
		 						{
		 						   	wsprintf(pgwCh->szCallerId,"\"%s\"<sip:%s@%s:%d>", szTmpCallerId, szTmpCallerId,
										g_globalrule.szLocalIpArray[g_globalrule.nCallForwardLAN],
										g_globalrule.dwSipPortArray[g_globalrule.nCallForwardLAN]);
		 						}
							}
 							
							//先设置本端号码
							if(g_globalrule.nEnablePAID && g_globalrule.nKeepFromNumber)
							{
								if(dwIP2IPRangeCount > 0)
								{
									if(strlen(szTmpCallNum) > 0)
									{
										strcpy(pgwBindCh->szCallerId,szTmpCallNum);
									}
									else
									{
										pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
										if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], pgwBindCh->szCallerId)) != -1)
										{
											operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
											strcpy(szTmpCallNum,pgwBindCh->szCallerId);
											pgwCh->nSizeCalleridpool++;
										}
									}
									strcpy(g_pchmng[pgwCh->nCh].szCallerId, pgwBindCh->szCallerId);
								}
	
								CtiSetTxCallerId(pgwCh->nCh,pgwBindCh->szCallerId,pgwBindCh->szCallerId);
							}
							else
							{								
								if(!g_globalrule.nEnablePAID && dwIP2IPRangeCount > 0)
								{
									if(strlen(szTmpCallNum) > 0)
									{
										strcpy(szTmpCallerId,szTmpCallNum);
									}
									else
									{
										pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
										if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], szTmpCallerId)) != -1)
										{
											operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
											strcpy(szTmpCallNum,szTmpCallerId);
											pgwCh->nSizeCalleridpool++;
										}
									}
									strcpy(g_pchmng[pgwCh->nCh].szCallerId, szTmpCallerId);
								}
								CtiSetTxCallerId(pgwCh->nCh,pgwBindCh->szCallerId,szTmpCallerId);
							}
							if (g_globalrule.nEnableDiversion && strlen(szSecondCallerID) > 0)
							{//diversion,，呼转原因unconditional
								if(g_sip4Call[pgwCh->nRemoteId].nRemotePort != 5060)
									sprintf(szOriginalCalledInfo,"<sip:%s@%s:%d>;reason=unconditional",
										szSecondCallerID,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].nRemotePort);
								else
									sprintf(szOriginalCalledInfo,"<sip:%s@%s>;reason=unconditional",
										szSecondCallerID,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
								CtiSipMsgSetHeaderA(pgwCh->nCh,"Diversion",szOriginalCalledInfo);
							}
						}
						//所有呼叫都加上这两个字段，如果对方不认识也不会有什么影响！
						//if (g_sip4Call[pgwCh->nRemoteId].bIms)
						{
							//+++start+++modified by lqf for DS-47632 增加早期媒体 早期会话配置项
							memset(szInfo, 0, sizeof(szInfo));
							if (g_globalrule.bSupported100rel)
							{
								strcpy(szInfo, "100rel");
							}
							if (g_globalrule.nEnableEarlySession)
							{
								if (strlen(szInfo) > 0)
									strcpy(szInfo+strlen(szInfo), ",early-session");
								else
									strcpy(szInfo, "early-session");
							}
							if(g_globalrule.nSessionExpires)
							{
								if (strlen(szInfo) > 0)
									strcpy(szInfo+strlen(szInfo), ",timer");
								else
									strcpy(szInfo, "timer");
							}
							
							if (szInfo[0] != '\0')
							{
								CtiSipMsgSetHeaderA(pgwCh->nCh,"Supported", szInfo);
							}

							if(g_globalrule.nEnableEarlyMedia)
							{
								CtiSipMsgSetHeaderA(pgwCh->nCh, "P-Early-Media", "supported");
							}
							//+++end+++modified by lqf for DS-47632 增加早期媒体 早期会话配置项
							if(g_globalrule.nEnablePAID)
							{
								if(dwIP2IPRangeCount > 0)
								{
									if(strlen(szTmpCallNum) > 0)
									{
										strcpy(szTmpCallerId,szTmpCallNum);
									}
									else
									{
										pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool] = nSrcGroup;
										if( (pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool] = maxResourceCallerid(&g_CallerInfo_IP2IP_list, &pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], szTmpCallerId)) != -1)
										{
											operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[pgwCh->nSizeCalleridpool], pgwCh->nGroupCalleridpool[pgwCh->nSizeCalleridpool], -1);
											strcpy(szTmpCallNum,szTmpCallerId);
											pgwCh->nSizeCalleridpool++;
										}
									}
									strcpy(g_pchmng[pgwCh->nCh].szCallerId, szTmpCallerId);
								}
								
								if(pVos11KeyInfo == NULL)
								{
									if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
										sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@[%s];user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
									else
									    sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@%s;user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwCh->nRemoteId].szRemoteAddr);
								}
								else
								{
									if (IsIpv6(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
										sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@[%s];user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwBindCh->nInSIPTrunkIndex].szRemoteAddr);
									else
									    sprintf(szP_Asserted_Identity, "\"%s\"<sip:%s@%s;user=phone>", szTmpCallerId, szTmpCallerId, g_sip4Call[pgwBindCh->nInSIPTrunkIndex].szRemoteAddr);
								}
								
								if (g_globalrule.nEnablePAID == 1)
								{
									CtiSipMsgSetHeaderA(pgwCh->nCh, "P-Asserted-Identity", szP_Asserted_Identity);
								}
								else
								{
									CtiSipMsgSetHeaderA(pgwCh->nCh, "P-Preferred-Identity", szP_Asserted_Identity);
								}
							}
						}
						
						if (g_globalrule.nPrivacyMode == 1)
						{
							CtiSipMsgSetHeaderA(pgwCh->nCh, "Privacy", "id");
						}

						//将isup消息中的usertouser信息填到invite消息中
						if (g_globalrule.bEnableUUI && pgwBindCh != NULL 
							&& (pgwBindCh->nChType == CTI_ISUP_CH || pgwBindCh->nChType == CTI_ISDN_USER_CH || pgwBindCh->nChType == CTI_ISDN_NET_CH)
							&& strlen(pgwBindCh->szUsertoUserInfo) > 0)
						{
							CtiSipMsgSetHeaderA(pgwCh->nCh, "User-to-User", pgwBindCh->szUsertoUserInfo);
						}

						//对方收费电话，根据配置ADD x-BRCollectCall: 1
						unsigned char ucContent[512] = {0};
						WORD BytesWritten = 0;
						if ((g_isdnParam.nCollectCall == 2) && (CtiGetIsdnParameter(pgwBindCh->nCh, 0x05, 0x4A, 0x0, ucContent, 512, &BytesWritten) >= 0))
						{
							if ((BytesWritten > 0) && (ucContent[0]&0x01 > 0))
							{
								LogWrite(LOG_WARNING, "ISDN Reverse Charging Indication! ADD x-BRCollectCall: 1 !");
								CtiSipMsgSetHeaderA(pgwCh->nCh, "x-BRCollectCall", "1");
							}	
						}

						//+++START+++added by ym for DS-42042  ims外呼测试中加类似SsmSipMsgSetHeader功能，方便调试。 2015/12/21
						if (pgwCh->bCallTest)
						{
							for (i = 0; i < IP_CALL_OUT_INVITE_FIELD_NUM; i++)
							{
								if (g_ipCallOutTestInviteField[i].bEnable &&
									strcmp(g_ipCallOutTestInviteField[i].szFiledName, "") != 0 &&
									strcmp(g_ipCallOutTestInviteField[i].szFieldContact, "") != 0)
								{
									g_ipCallOutTestInviteField[i].bEnable = FALSE;
									CtiSipMsgSetHeaderA(pgwCh->nCh, g_ipCallOutTestInviteField[i].szFiledName, g_ipCallOutTestInviteField[i].szFieldContact);
								}
							}

#if defined(SBO2000_MO)
							if (pgwCh->bCallTest)
							{
								CtiSipMsgSetHeaderA(pgwCh->nCh, "sbo2000dsttrunkip", pgwCh->szCallTestDstSipTrkIp);
							}
#endif
						}
						//+++END+++added by ym for DS-42042  ims外呼测试中加类似SsmSipMsgSetHeader功能，方便调试。 2015/12/21
#if !defined(SMG3064_MO) && !defined(SBO2000_MO)
						pthread_mutex_lock(&g_overClockingFileMutex);
						if (g_globalrule.bOverClockingEnable)
				 		{//主叫超频
				 			callerIter = g_overClockingMap.find(pgwCh->sztmpCallerId);
							if (callerIter == g_overClockingMap.end())
							{//map中没有该key
								nCallerCount = 0;
								dwLastCallTime = 0;
							}
							else
							{//map中存在该key
								nCallerCount = callerIter->second.nCallerTimes;
								dwLastCallTime = callerIter->second.dwLastCallTime;
							}
							if (nCallerCount>=g_globalrule.nOverClockingValueSet || dwCurCallTime-dwLastCallTime<g_globalrule.nCallerInterval)
							{
								pgwCh->nFinRsn = FIN_RSN_OVERCLOCKING;
								if (pgwCh->bCallTest)
								{
									sprintf(szInfo,"OverClocking2(%d,%s,%d) failed.",pgwCh->nCh,pgwCh->sztmpCallerId,nRegId);
									WriteCallTestInfo(szInfo);
								}
								CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
								NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
								pthread_mutex_unlock(&g_overClockingFileMutex);
								break;
							}
				 		}
				 		pthread_mutex_unlock(&g_overClockingFileMutex);
#endif			 		
						nIPId = g_sip4Call[pgwCh->nRemoteId].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[pgwCh->nRemoteId].nIPId;
						if(!strcmp(g_sip4Call[pgwCh->nRemoteId].szRemoteAddr,"0.0.0.0") && pgwCh->bCallForward)
							nIPId = g_globalrule.nCallForwardLAN;
						CtiSetChIPId(pgwCh->nCh, nIPId, g_sip4Call[pgwCh->nInSIPTrunkIndex].nPortId, g_sip4Call[pgwCh->nRemoteId].nSipTransportProtocol, g_sip4Call[pgwCh->nRemoteId].bUseSrtpInOffer, 
							g_sip4Call[pgwCh->nRemoteId].bIms, g_sip4Call[pgwCh->nRemoteId].szOutBoundAddr, g_sip4Call[pgwCh->nRemoteId].nOutBoundPort);
						if(CtiAutoDial(pgwCh->nCh,pgwCh->szCalledId) == -1)
						{//呼叫失败，啥原因？
							pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
							if (pgwCh->bCallTest)
							{
								sprintf(szInfo,"CtiAutoDial(%d,%s) failed.",pgwCh->nCh,pgwCh->szCalledId);
								WriteCallTestInfo(szInfo);
							}
							CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
							NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
							break;
						}
						if (pgwCh->bCallTest)
						{
							sprintf(szInfo,"CtiAutoDial(%d,%s) successed.",pgwCh->nCh,pgwCh->szCalledId);
							WriteCallTestInfo(szInfo);
						}
					}
				}
				

			}
			
			pgwBindCh = GetGwCh(pgwCh->nBindCh);

#if defined(SBC_500)|| defined(SBC_1000) ||defined(SBC60)
			//外呼成功，允许占用资源
			if (pgwCh->bHaveSipCallOutResource) //绑定通道之前已占用过一个SIP外呼资源？不太可能吧
			{
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						if (pTmp->nSipOutResource > 0)
						{
							pTmp->nSipOutResource--;
						}
					}
				}
				pgwCh->bHaveSipCallOutResource = FALSE;
			}

			//分配一个资源
			if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
			{
				pTmp = (PSIPRESOURCE)iter->second;
				if (pTmp)
				{
					pTmp->nSipOutResource++;
				}
			}
			pgwCh->bHaveSipCallOutResource = TRUE;
#else
			if (pgwBindCh != NULL && pgwCh->nChType == CTI_SIP_CH && pgwBindCh->nChType == CTI_SIP_CH)
			{
				//外呼成功，允许占用资源
				if (pgwCh->bHaveSipCallOutResource) //绑定通道之前已占用过一个SIP外呼资源？不太可能吧
				{
					if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
					{
						pTmp = (PSIPRESOURCE)iter->second;
						if (pTmp)
						{
							if (pTmp->nSipOutResource > 0)
							{
								pTmp->nSipOutResource--;
							}

							if (pTmp->nSipIptoIpOutResource > 0)
							{
								pTmp->nSipIptoIpOutResource--;
							}
						}
					}
					pgwCh->bHaveSipCallOutResource = FALSE;
				}

				//分配一个资源
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						pTmp->nSipOutResource++;
						pTmp->nSipIptoIpOutResource++;
						pgwCh->bIPToIP = TRUE;
					}
				}

				pgwCh->bHaveSipCallOutResource = TRUE;
				
			}
#endif
			if (g_globalrule.nPSTNCallForWarding == 3)
			{
				//外呼成功，允许占用资源
				if (pgwCh->bHaveSipCallOutResource) //绑定通道之前已占用过一个SIP外呼资源？不太可能吧
				{
					if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
					{
						pTmp = (PSIPRESOURCE)iter->second;
						if (pTmp)
						{
							if (pTmp->nSipOutResource > 0)
							{
								pTmp->nSipOutResource--;
							}
						}
					}
					pgwCh->bHaveSipCallOutResource = FALSE;
				}

				//分配一个资源
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						pTmp->nSipOutResource++;
					}
				}
				pgwCh->bHaveSipCallOutResource = TRUE;
			}

			strcpy(pgwCh->szCall_ID, CtiIPGetCallerId(pgwCh->nCh));
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if (pgwBindCh != NULL)
			{
				strcpy(pgwBindCh->szCall_ID, pgwCh->szCall_ID);
			}
			pgwCh->dwInviteSendTime = GetRunCount();
			NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CALL_RESULT);

			//按中继RTP加密
			CtiSetChRtpEncrypt(pgwCh->nCh, g_sip4Call[pgwCh->nRemoteId].bRtpEnableEncrypt);
		}
		break;
	case GWS_OUT_WAIT_CALL_RESULT: 
		if(pgwCh->nCallDirection == 1 && !pgwCh->nQueryFlag 
			&& (GetRunCount() - pgwCh->dwInviteSendTime >= g_globalrule.nWaitCallResultTimeout*1000))
		{//对端超时未回应，则向策略服务器查询
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			{
				pgwCh->nQueryFlag = 1;
				if(PolicyServerQuery(pgwCh,POLICY_QUERY_STATUS) == -1)
				{//策略服务器不可用，播放提示音
					CtiSipMsgSetHeaderA(pgwCh->nCh,NULL,NULL);
					CtiHangup(pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_HANGUP);
					pgwBindCh->nTone = IVR_Unavailable;
				}
				else
				{//等待策略服务器回复，播放回铃音
					pVos11KeyInfo = GetPVos11KeyInfo(pgwCh->szCalledID);
					if(pVos11KeyInfo != NULL)
					{
						pVos11KeyInfo->bRegistered = FALSE;
						pVos11KeyInfo->bUpdateClientInfo = TRUE;
					}
					NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_POLICY);
					pgwBindCh->nTone = IVR_Echo_Ring;
				}
				NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_RING);
			}
		}
		break;	//呼出端等待呼叫结果，此时呼出端不用干任何事
	case GWS_OUT_WAIT_REDIAL:
		nEmCh = pgwCh->nBindCh - MAX_IP_CH;
		if(nEmCh >= 0 && pgwCh->dwRecv4xxTime != 0
			&& (GetRunCount() - pgwCh->dwRecv4xxTime >= g_emParam.nRedialIntval[nEmCh]*1000))
		{
			NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
		}
		else if(nEmCh >= 0 && pgwCh->dwRecvByeTime != 0
			&& (GetRunCount() - pgwCh->dwRecvByeTime >= g_emParam.nRedialIntval[nEmCh]*1000))
		{
			NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
		}
		break;
	case GWS_OUT_WAIT_HANGUP:
		if(pgwCh->bCallTest)
		{
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
		}
		break;
	case GWS_OUT_WAIT_POLICY:
		if(pgwCh->nQueryResult == -1 
			&& (GetRunCount() - pgwCh->dwQuerySendTime >= g_globalrule.nWaitQueryResultTimeout*1000))
		{//超过2秒还没收到回复
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			{
				CtiStopPlay(pgwBindCh->nCh);
				pgwBindCh->nTone = IVR_Unavailable;
				NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_HANGUP);
				iter2 = g_cdrInfo.find(pgwBindCh->nCh);
				if (iter2 != g_cdrInfo.end())
				{
					pCdrInfo = (PCDRINFO)iter2->second;
					pCdrInfo->nEndReason = 2;
				}
			}
		}
		if(pgwCh->nQueryResult == 0)
		{//等待app重新注册
			pgwCh->dwWaitRegisterTime = GetRunCount();
			NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_REGISTER);
		}
		else if(pgwCh->nQueryResult == 1)
		{//转接呼叫至GWC
			CtiSipMsgSetHeaderA(pgwCh->nCh,NULL,NULL);
			CtiHangup(pgwCh->nCh);
			if(g_globalrule.bEnableCallForward)
			{
				pgwCh->bCallForward = TRUE;
				if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
				{
					pgwBindCh->bCallForward = TRUE;
				}
				NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
			}
			else
			{
				NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_HANGUP);
			}
		}
		break;
	case GWS_OUT_WAIT_REGISTER:
		pVos11KeyInfo = GetPVos11KeyInfo(pgwCh->szCalledID);
		if(pVos11KeyInfo != NULL)
		{
			if(pVos11KeyInfo->bRegistered == TRUE)
			{//1)app离线状态下重新注册上来，2)在线状态下APP重新注册并且IP或者端口改变了，
			//则呼出端重新发起invite
				if(pgwCh->bNeedMakeCall || strcmp(pgwCh->szRemoteAddr,pVos11KeyInfo->szIPAddress) != 0)
				{
					CtiSipMsgSetHeaderA(pgwCh->nCh,NULL,NULL);
					CtiHangup(pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
				}
				else
					NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CALL_RESULT);//不用发起新的呼叫，继续之前的呼叫即可
				break;
			}
		}
		if(GetRunCount()-pgwCh->dwWaitRegisterTime >= g_globalrule.nWaitRegisterTimeout*1000)
		{
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			{
				CtiStopPlay(pgwBindCh->nCh);
				pgwBindCh->nTone = IVR_NotAnswer;
				NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_HANGUP);
				iter2 = g_cdrInfo.find(pgwBindCh->nCh);
				if (iter2 != g_cdrInfo.end())
				{
					pCdrInfo = (PCDRINFO)iter2->second;
					pCdrInfo->nEndReason = 2;
				}
			}
		}
		break;
	case GWS_OUT_WAIT_CONNECT:
		break;	//呼出端振铃，需要通知呼入端发送振铃消息
	case GWS_OUT_CONNECTED: break;	//通道进入通话中，此时呼出端不用干任何事
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if( (pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE)
				|| pgwBindCh->bCallTest
			  )
			{
				if (pgwBindCh->nChType != CTI_SIP_CH && pgwBindCh->nState == GWS_IN_WAIT_OUT_CALL)
				{
					int nSetRslt = -1;
					if(pgwBindCh->nChType == CTI_SS1_CH)
					{
					      BYTE btSigKB = 4;
						if(g_mfcr2_Protocol == 5)  //MFCR2_PROT_BRAZIL = 5
						{
							btSigKB = GetSIPRejectReason(pgwCh->nCh, pgwBindCh->nChType);
						}
						nSetRslt = CtiSetKB(pgwBindCh->nCh,btSigKB);
					}
					else if( pgwBindCh->nChType == CTI_ISUP_CH
						     || pgwBindCh->nChType == CTI_ISDN_USER_CH || pgwBindCh->nChType == CTI_ISDN_NET_CH)
					{
					       BYTE btSigKB = 5;
					       btSigKB = GetSIPRejectReason(pgwCh->nCh, pgwBindCh->nChType);	
					 	nSetRslt = CtiSetKB(pgwBindCh->nCh,btSigKB);
					}
					else if(pgwBindCh->nChType == CTI_TUP_CH)
						nSetRslt = CtiSetKB(pgwBindCh->nCh,17);//是7还是1？
					else //SIP通道，没有4这个值啊，晕！
						nSetRslt = CtiSetKB(pgwBindCh->nCh,2);
				}
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}	
		//无应答
		if(pgwCh->nPreState == GWS_OUT_WAIT_CALL_RESULT
			|| pgwCh->nPreState == GWS_OUT_WAIT_CONNECT
			|| pgwCh->nPreState == GWS_OUT_WAIT_POLICY
			|| pgwCh->nPreState == GWS_OUT_WAIT_REGISTER
			|| pgwCh->nPreState == GWS_OUT_WAIT_HANGUP)
		{
			if(pgwCh->nChType == CTI_SIP_CH)
			{
				int nPendingReason = CtiGetPendingReason(pgwCh->nCh);
				if(72 == nPendingReason)//IP_REMOTE_REJECTED
				{
#if defined(SMG3064_MO) || defined(SBO2000_MO)
					if (CtiGetAutoDialFailureReason(pgwCh->nCh) != 488 && CtiGetAutoDialFailureReason(pgwCh->nCh) != 503)	//3064前置路由不通过，则这里不进行统计。
					{
						CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
					}
#else
					CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_DialFailed, pgwCh->nCh);
#endif
				}
				else
				{
					nCntType = CNT_NoAnswer;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoAnswer,pgwCh->nCh);
					if(pgwCh->nQueryFlag)
					{//通知策略服务器未接来电
						PolicyServerQuery(pgwCh, POLICY_NOTIFY_MISSEDCALL);
					}
				}
			}
			else
			{
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
			}
		}
		if(pgwCh->nPreState == GWS_OUT_CONNECTED)	//pstn->ip,ip侧先挂机
		{
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NorStit,pgwCh->nCh);
		}
		if(pgwBindCh != NULL)
		{
			iter2 = g_cdrInfo.find(pgwBindCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szStoptime, "%04u-%02u-%02u %02u:%02u:%02u.%03u",
					st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,st.wMilliseconds);
				if(pgwCh->nPreState == GWS_OUT_CONNECTED)
				{
					pCdrInfo->nEndReason = 1;
				}
				if(nCntType == CNT_NoAnswer)
				{
					pCdrInfo->nEndReason = 403;
					pCdrInfo->nEnddirection = 2;
				}
				else	
				{
					pCdrInfo->nEnddirection = 1;
				}
			}
		}
		//挂起原因
		SetSIPHangupRzn(pgwCh);
		SetSS1HangupRzn(pgwCh);
		SetISDNHangupRzn(pgwCh);
		SetISUPHangupRzn(pgwCh);
		if (pgwBindCh != NULL)
		{
			memcpy(&pgwCh->StartTime, &pgwBindCh->StartTime, sizeof(struct timeval));
		}
		else
		{
			gettimeofday(&pgwCh->StartTime, NULL);
		}
		if(g_nIsSetCallCtl > 0)
		{
			if(strlen(pgwCh->BeginTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->BeginTime) > 0)
				{
					strcpy(pgwCh->BeginTime,pgwBindCh->BeginTime);
				}
			}
			if(strlen(pgwCh->RingTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->RingTime) > 0)
				{
					strcpy(pgwCh->RingTime,pgwBindCh->RingTime);
				}
				else
				{
					strcpy(pgwCh->RingTime,"0000-00-00 00:00:00:000");
				}
			}
			if(strlen(pgwCh->PickupTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->PickupTime) > 0)
				{
					strcpy(pgwCh->PickupTime,pgwBindCh->PickupTime);
				}
				else
				{
					strcpy(pgwCh->PickupTime,"0000-00-00 00:00:00:000");
				}
			}
		}

		gettimeofday(&pgwCh->EndTime, NULL);
		if(!pgwCh->bCallTest)
		{
			RecordCallInfo(pgwCh);
		}
		
		if(g_nIsSetCallCtl > 0)
		{
			tidyCDRbuf(pgwCh);
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
	//+++START+++added by gb for DS-41134 增加平均通话时长，invite速率
		int nLoop;
		DWORD dwCurTaikingTime;

		if ((pgwCh->bIsRefer && g_globalrule.nPlayMusicToE1Enable == 1) || 
			(g_globalrule.nPlayHoldMusicToE1Enable == 1))  //
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if (pgwBindCh != NULL)
			{
				CtiStopPlay(pgwBindCh->nCh);
				pgwBindCh->bPlay_start = false;
			}

			if (g_globalrule.nPlayHoldMusicToE1Enable != 1)
				pgwCh->bIsRefer = false;
		}

		if(pgwCh != NULL )
		{
			nIPId = g_sip4Call[pgwCh->nRemoteId].nIPId==20?g_globalrule.nDefaultGwNum:g_sip4Call[pgwCh->nRemoteId].nIPId;
			if (g_nChNumOnEth[nIPId] > 0)
			{
				g_nChNumOnEth[nIPId]--;
			}
			if(pgwCh->nRemoteId >=0 && pgwCh->nRemoteId < MAX_SIP_GROUPS)
			{
				for(nLoop = 0;nLoop<g_nSipCallCntNum;nLoop++)
				{
					if(!strcmp(g_sipCallCnt[nLoop].szRemoteAddr,g_sip4Call[pgwCh->nRemoteId].szRemoteAddr))
					{
						if(pgwCh->bTalked)
						{
							dwCurTaikingTime = pgwCh->dwTalkingTime/1000;
							if(pgwCh->dwTalkingTime%1000 > 0)
								dwCurTaikingTime++;
							g_sipCallCnt[nLoop].dwTotalCallInTalking += dwCurTaikingTime;
						}
						break;
					}
				}
			}
		}

		//呼叫结束了，发送停止录音命令和关闭RTP转发
		if (g_bEnableRec && pgwCh->bRecording)	//开启录音，且开启了通话时录音
		{
			//如果该通道之前的命令没有得到完整的响应，但是马上就要停录音了，放弃重发！
			pgwCh->bRecording = FALSE;
			//发送停止呼叫命令，并通知网卡驱动停止当前通道的转发
			ENDCALL_CMD endcall_cmd;
			endcall_cmd.CmdId = ID_GS_ENDCALL;
			pgwCh->dwRecCSeq = NEXTSEQ(pgwCh->dwRecCSeq);
			endcall_cmd.CSeq = pgwCh->dwRecCSeq;
			endcall_cmd.dwSerial = g_dwSerial;
			strcpy(endcall_cmd.szToken, g_szToken);
			endcall_cmd.dwSipCh = pgwCh->nCh;

			
			strcpy(endcall_cmd.szCallerID, pgwCh->szCallerId);
			strcpy(endcall_cmd.szCalleeID, pgwCh->szCalledId);
			SsmGetRTPPayload(pgwCh->nCh, &endcall_cmd.dwPayloadValue, &endcall_cmd.dwPayloadDetail);

			if (!pgwCh->bTalked)   //未通话
			{
				endcall_cmd.ullTalkTime = 0;
				endcall_cmd.bTalked = pgwCh->bTalked;
				endcall_cmd.unMinRecTime = g_unMinRecTime;
			}
			else
			{//通话过
				endcall_cmd.ullTalkTime = (GetRunCount() - pgwCh->dwTalkingStartTime)/1000;
				endcall_cmd.bTalked = pgwCh->bTalked;
				endcall_cmd.unMinRecTime = g_unMinRecTime;
			}

			#ifndef MARVELL_LINUX
					SMGRec_htonl((PUCHAR)&endcall_cmd, ID_GS_ENDCALL);
			#endif
			SendRecCmd((PUCHAR)&endcall_cmd, sizeof(endcall_cmd));
			LogWrite(LOG_INFO,"send ID_GS_ENDCALL ch %d line:%d",pgwCh->nCh, __LINE__);
			//通知网卡驱动，该通道进行RTP转发！
			LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
					pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 0, __LINE__);
			SsmSetForwardFlag(pgwCh->nCh, g_ucRecRemoteMac, g_RTPTrPort, g_szRecRemoteIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, g_szRecLocalIP, g_dwRcvStartPort + pgwCh->nCh * 4, g_dwRcvStartPort + pgwCh->nCh * 4 + 2, 0); //同时转发来去话

			//备份请求消息，在RecManagerTick里重发
			pgwCh->nLastCmdBufferLen = sizeof(endcall_cmd);
			memcpy(pgwCh->ucLastCmdBuffer, (PUCHAR)&endcall_cmd, pgwCh->nLastCmdBufferLen);
		}
		//+++END+++added by gb for DS-41134 增加平均通话时长，invite速率
#if !defined(SMG3064_MO) && !defined(SBO2000_MO)
		pthread_mutex_lock(&g_overClockingFileMutex);
		if (!g_sip4Call[pgwCh->nRemoteId].bRegister && g_globalrule.bOverClockingEnable)
 		{//主叫超频
 			gettimeofday(&stLastCallTime, NULL);
 			callerIter = g_overClockingMap.find(pgwCh->sztmpCallerId);
 			if (g_overClockingMap.end() == callerIter)
 			{
 				regInfoSetting stRegInfoSetting;
 				memset(&stRegInfoSetting, 0, sizeof(stRegInfoSetting));
 				stRegInfoSetting.nCallerTimes = 1;
 				if (pgwCh->nFinRsn != FIN_RSN_OVERCLOCKING)
 				{//呼叫失败不计时间， 但是记录次数
 					stRegInfoSetting.dwLastCallTime = stLastCallTime.tv_sec*1000 + stLastCallTime.tv_usec/1000;
 				}
 				g_overClockingMap[pgwCh->sztmpCallerId] = stRegInfoSetting;
 			}
 			else
 			{
 				callerIter->second.nCallerTimes++;
 				if (pgwCh->nFinRsn != FIN_RSN_OVERCLOCKING)
 				{
 					callerIter->second.dwLastCallTime = stLastCallTime.tv_sec*1000 + stLastCallTime.tv_usec/1000;
				}
 			}
 		}
 		pthread_mutex_unlock(&g_overClockingFileMutex);

		if (g_sip4Call[pgwCh->nRemoteId].bRegister && g_globalrule.bCallTimeFlag)
		{
			if(pgwCh->dwTalkingTime  > 0)
			{
				if (dwCurTaikingTime%60 > 0)
				{
					nCallTime = dwCurTaikingTime/60 + 1;
				}
				else if (dwCurTaikingTime%60 == 0)
				{// 正好打了N分钟
					nCallTime = dwCurTaikingTime/60;
				}
			}

			INT nFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);
			if (0 == strcmp(pgwCh->sztmpCallerId, g_sip4Call[pgwCh->nRemoteId].szUserName))
			{
				if(pgwCh->dwTalkingTime  > 0)
				{
					g_sip4Call[pgwCh->nRemoteId].nCallTime += nCallTime;
				}
				g_sip4Call[pgwCh->nRemoteId].bByUsed = false;
				g_sip4Call[pgwCh->nRemoteId].dwLastCallTime = GetTickCount();
				if (nFailureReason > 299 && nFailureReason < 600)
				{
					++ g_sip4Call[pgwCh->nRemoteId].nCallFalseCnt;
					g_sip4Call[pgwCh->nRemoteId].dwCallLimitTime = time(NULL);
				}
				printf("sztmpCallerId:%s, nFailureReason:%d, nCallFalseCnt:%d\n", pgwCh->sztmpCallerId, nFailureReason, g_sip4Call[pgwCh->nRemoteId].nCallFalseCnt);
			}
			else
			{
				SmartLock smtLock(&g_csConfigLock);
				smtLock.SLock();
				for (vector<SIPACCOUNT>::iterator iter2=g_vSipAccount.begin(); iter2!=g_vSipAccount.end(); iter2++)
				{//先查看注册账号
					if (iter2->nSipTrunkIndex==pgwCh->nRemoteId && !strcmp(iter2->szUserName, pgwCh->sztmpCallerId))
					{
						iter2->nCallTime += nCallTime;
						iter2->bByUsed = false;
						iter2->dwLastCallTime = GetTickCount();
						if (nFailureReason > 299 && nFailureReason < 600)
						{
							++ iter2->nCallFalseCnt;
							iter2->dwCallLimitTime = time(NULL);
						}
						printf("sztmpCallerId:%s, nFailureReason:%d, nCallFalseCnt:%d\n", pgwCh->sztmpCallerId, nFailureReason, iter2->nCallFalseCnt);
						break;
					}
				}
				smtLock.SUnLock();
			}
		}
#endif		
		pgwCh->nDstGroup = -1;
#ifdef OLD_SESSION_MACHINE
		pgwCh->bGetActive = FALSE;
#else
		pgwCh->nSessionState = 0;
#endif
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		memset(pgwCh->szCall_ID, 0, sizeof(pgwCh->szCall_ID));
		memset(pgwCh->szUsertoUserInfo,0,sizeof(pgwCh->szUsertoUserInfo));
		memset(&pgwCh->StartTime,0,sizeof(struct timeval));
		memset(&pgwCh->EndTime,0,sizeof(struct timeval));
		memset(pgwCh->PickupTime,0,sizeof(pgwCh->PickupTime));
		memset(pgwCh->RingTime,0,sizeof(pgwCh->RingTime));
		memset(pgwCh->BeginTime,0,sizeof(pgwCh->BeginTime));
		memset(pgwCh->postRes,0,sizeof(pgwCh->postRes));
		pgwCh->nIsLoadCallCtl = 0;
		memset(&pgwCh->stShStartTime,0,sizeof(struct timeval));
		memset(&pgwCh->stShEndTime,0,sizeof(struct timeval));		
		//释放呼出资源，sbo500的主叫号码池功能,DS-63197
		if(pgwCh->nTmpModifyCallerpool == nIsModifyCallerpool)
		{
			for(int i = 0;i < pgwCh->nSizeCalleridpool;i++)
			{
				operateResource(&g_CallerInfo_IP2IP_list, pgwCh->nIndexCalleridpool[i], pgwCh->nGroupCalleridpool[i], 1);			
			}
		}
		pgwCh->nSizeCalleridpool = 0;
		if(pgwCh->nHangupRzn != 0)
			CtiSetHangupRzn(pgwCh->nCh, pgwCh->nHangupRzn, pgwCh->nShaihaoResult);
		CtiSipMsgSetHeaderA(pgwCh->nCh,NULL,NULL);
		CtiHangup(pgwCh->nCh);
		if(pgwCh->nPreState == GWS_OUT_CONNECTED)	//pstn->ip,pstn侧先挂机
		{
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NorStit,pgwCh->nCh);
		}
		pgwCh->bTalked =  FALSE;
		pgwCh->dwTalkingTime = 0;
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		pgwCh->nHangupRzn = 0;
		pgwCh->nDstPcmId = -1;
		pgwCh->nShaihaoResult = 0;
		pgwCh->nPendingReason = -1;
		pgwCh->nAutoDialFailureReason = -1;
		pgwCh->nFinalRsn = CNT_NorStit;
		pgwCh->nCallRoleChange = 0;
		pgwCh->nBlkFinInfo = 0;
		pgwCh->nQueryResult = -1;
		pgwCh->nRedialTimes_4xx = 0;
		pgwCh->nRedialTimes_bye = 0;
		pgwCh->bRedialState = FALSE;
		if(pgwCh->bCallForward)
		{
			pVos11KeyInfo = GetPVos11KeyInfo(pgwCh->szCalledID);
			if(pVos11KeyInfo != NULL)
			{
				pVos11KeyInfo->bRegistered = FALSE;
				pVos11KeyInfo->nNeedRegister = 1;
				if(pVos11KeyInfo->pstRegisterMessage != NULL)
					pVos11KeyInfo->pstRegisterMessage->expires = 0;
			}
		}
		pgwCh->nCallDirection = 0;
		pgwCh->bCallForward = FALSE;
		pgwCh->bNeedMakeCall = FALSE;
		pgwCh->nQueryFlag = 0;
		ClearMatchStat(pgwCh->nCh);
		pgwCh->bRecvPrack = FALSE;
		pgwCh->dwWaitPrackCount = 0;
		if (pgwCh->bHaveSipCallOutResource)
		{
			if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
			{
				pTmp = (PSIPRESOURCE)iter->second;
				if (pTmp)
				{
					if (pTmp->nSipOutResource > 0)
					{
						pTmp->nSipOutResource--;
					}

					if (pgwCh->bIPToIP == TRUE && pTmp->nSipIptoIpOutResource > 0)
					{
						pTmp->nSipIptoIpOutResource--;
						pgwCh->bIPToIP = FALSE;
					}
				}
			}
			pgwCh->bHaveSipCallOutResource = FALSE;
		}
		if(pgwCh->nCallerPoolPos != -1)
		{
			ReleaseCallerIDResource(pgwCh->sztmpCallerId,&g_CallerInfo_Tel2IP,-1,pgwCh->nCallerPoolPos);
			pgwCh->nCallerPoolPos = -1;
		}
		memset(pgwCh->sztmpCallerId,0,sizeof(pgwCh->sztmpCallerId));
		memset(pgwCh->szOriginalCallerID,0,sizeof(pgwCh->szOriginalCallerID));
		memset(pgwCh->szOriginalCalledID,0,sizeof(pgwCh->szOriginalCalledID));
		memset(pgwCh->szCallerID,0,sizeof(pgwCh->szCallerID));
		memset(pgwCh->szCalledID,0,sizeof(pgwCh->szCalledID));
		NextStat(__LINE__,pgwCh,GWS_WAIT_TO_IDLE);

		//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
		if (g_bEnableCDR && !g_bCDRMode && !g_globalrule.nEnablePolicy)
		{
			PCDRINFO pCdrInfo = NULL;
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				SYSTEMTIME st;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szEndTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond,
					st.wMilliseconds);
				char tmp[256] = { 0 };
#if !defined(SBC_500)
				if(hasHangupDir > 0 && addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(hasHangupDir > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir,pCdrInfo->HangupDir, pCdrInfo->szHangupReason);
				}
				else if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir, pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir, pCdrInfo->szHangupReason);
				}
#else
				if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szHangupReason);
				}
#endif
				delete pCdrInfo;
				g_cdrInfo.erase(iter2);

#ifdef SMG3064_MO
				struct sockaddr_in addr;
				char tmpCdr[1024] ={0};
				memset(&addr, 0, sizeof(addr));
				addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
				addr.sin_port = htons(g_nLocalPort); //服务端口
				addr.sin_family = AF_INET;
				snprintf(tmpCdr, sizeof(tmpCdr), "%s:%s",CDRFLG,tmp);
				sendto(g_skCtrl, tmpCdr, strlen(tmpCdr)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
				string tmpCdr = tmp;
				g_cdrbuf.push_back(tmpCdr);
#endif

			}
		}
		//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21
		break;
	default:
		break;
	}	
}

void EMChStateChange(int nCh,int nDriverState)
{
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
	PGWCH pgwBindCh = NULL;
	int nEmCh = nCh - MAX_IP_CH;
	char szDTMF[2] = "";

	
	if(pgwCh == NULL) 
		return ;

	LogWrite(LOG_INFO, "EMChStateChange ch %d nDriverState %d nState %d", nCh, nDriverState, pgwCh->nState);
	if(nDriverState == 1)
	{
		//send warning tone to ip ch
		if(pgwCh->nState == GWS_IN_CONNECTED || pgwCh->nState == GWS_OUT_CONNECTED)
		{
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			{
				if(g_emParam.nCorReceiveTone[nEmCh] >= 0 && g_emParam.nCorReceiveTone[nEmCh] <= 11)
				{
					if(g_emParam.nCorReceiveTone[nEmCh] == 10)
						strcpy(szDTMF,"*");
					else if(g_emParam.nCorReceiveTone[nEmCh] == 11)
						strcpy(szDTMF,"#");
					else
						sprintf(szDTMF,"%d",g_emParam.nCorReceiveTone[nEmCh]);
					CtiTxDtmf(pgwBindCh->nCh, szDTMF, g_emParam.nDtmfType[nEmCh]);
				}
				else if(g_emParam.nCorReceiveTone[nEmCh] == 20)
				{
					pgwBindCh->nTone = IVR_Forbidden;
					if(pgwBindCh->bPlay_start == true)
						CtiStopPlay(pgwBindCh->nCh);
					pgwBindCh->bPlay_start = play_voice(pgwBindCh, TIPELEM_Forbidden);
				}
			}
			CtiTxInfo(pgwBindCh->nCh, 1);
			//COR优先配置开启
			if(pgwCh->bSetPTT && g_emParam.bCorFirstForce[nEmCh])
			{
				CtiSetPTT(pgwCh->nCh, 0);
				pgwCh->bSetPTT = FALSE;
			}
		}
		//end
		
		if(pgwCh->nCallDir == -1 
			&& pgwCh->nState != GWS_OUT_CONNECTED 
			&& pgwCh->nState != GWS_IN_CONNECTED)
		{
			NextCallDir(__LINE__,pgwCh,CALL_IN);
			NextStat(__LINE__,pgwCh,GWS_IN_CALL_IN);
			HandleCallInCh(pgwCh);
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
				HandleCallOutCh(pgwBindCh);
		}
		g_wCorStatus[nEmCh] = 1;
	}
	else
	{
		//send warning tone to ip ch
		if(pgwCh->nState == GWS_IN_CONNECTED || pgwCh->nState == GWS_OUT_CONNECTED)
		{
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			{
				if(g_emParam.nCorFinishTone[nEmCh] >= 0 && g_emParam.nCorFinishTone[nEmCh] <= 11)
				{
					if(g_emParam.nCorFinishTone[nEmCh] == 10)
						strcpy(szDTMF,"*");
					else if(g_emParam.nCorFinishTone[nEmCh] == 11)
						strcpy(szDTMF,"#");
					else
						sprintf(szDTMF,"%d",g_emParam.nCorFinishTone[nEmCh]);
					CtiTxDtmf(pgwBindCh->nCh, szDTMF, g_emParam.nDtmfType[nEmCh]);
				}
				else if(g_emParam.nCorFinishTone[nEmCh] == 20)
				{
					pgwBindCh->nTone = IVR_Forbidden;
					if(pgwBindCh->bPlay_start == true)
						CtiStopPlay(pgwBindCh->nCh);
					pgwBindCh->bPlay_start = play_voice(pgwBindCh, TIPELEM_Forbidden);
				}
				CtiTxInfo(pgwBindCh->nCh, 0);
			}
		}
		//end
		
		g_wCorStatus[nEmCh] = 0;
	}
}

//驱动上报数字通道状态改变
void DGTChStateChange(int nCh,int nDriverState)
{
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
	PGWCH pgwBindCh = NULL;
	if(pgwCh == NULL) return ;
	char szShaihaoInfo[200]={0};
	int ts,pcm,nPcm;
	struct sockaddr_in addr;
	int port = g_nLocalPort+4;
	switch(nDriverState)
	{
	case CTI_CALL_UNAVAILABLE:	//通道状态不可用
	case CTI_CALL_VOIP_REG_ING:	//IP通道注册中
	case CTI_CALL_VOIP_REG_FAILED:	//IP通道注册失败
	case CTI_CALL_VOIP_CHANNEL_UNUSABLE:
		//pgwCh->nState = GWS_UNUSABLE;	//以上情况通道都不可用
		if (pgwCh->nCallDir != -1)
		{
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
		}
		else
		{
			NextStat(__LINE__,pgwCh,GWS_UNUSABLE);
		}
		//这一步不进入到GWS_IN_CALL_FINISHED是因为通道已经不可用了
		//没有跳转功能

		//do 通道状态清理
		//...
		//绑定通道跑到需要清理的状态
		if(pgwCh->nBindCh != -1)
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh != NULL)
			{
				if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
				{
					pgwCh->nBindCh = -1;
					NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
					break;
				}
				//pgwBindCh->nState = GWS_CALL_CLEAR;
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		break;
	case CTI_CALL_PENDING:	//通道挂起，需要判断原因
	
		if(-1 == pgwCh->nCallDir &&	//只有空闲状态的通道才有这可能
			CtiGetPendingReason(nCh) == CTI_PEND_WaitBckStpMsg && pgwCh->nState == GWS_IDLE)	//通道必须是idle才允许进行呼叫！
		{//如果是处在等待回复的状态，
		 //那就是有电话呼入，且状态需要切换到GWS_IN_CALL_IN状态
			if (g_globalrule.nEnableLock && g_globalrule.nLockStatus) //如果设备被锁定，直接拒绝呼叫	
			{
				LogWrite(LOG_ERROR,"This device had locked!");
				NextCallDir(__LINE__,pgwCh,CALL_IN);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}

			//对方收费电话，根据配置拒接
			unsigned char ucContent[512] = {0};
			WORD BytesWritten = 0;
			if ((g_isdnParam.nCollectCall == 1) && (CtiGetIsdnParameter(nCh, 0x05, 0x4A, 0x0, ucContent, 512, &BytesWritten) >= 0))
			{
				if ((BytesWritten > 0) && (ucContent[0]&0x01 > 0))
				{
					LogWrite(LOG_WARNING, "ISDN Reverse Charging Indication! FINISHED CALL!");
					NextCallDir(__LINE__,pgwCh,CALL_IN);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;	
				}	
			}
			
			g_nCurUsedDGTCh++;
			NextCallDir(__LINE__,pgwCh,CALL_IN);
			NextStat(__LINE__,pgwCh,GWS_IN_CALL_IN);
			break;
		}
		else if (pgwCh->nState == GWS_IN_CALL_IN || pgwCh->nState == GWS_IN_WAIT_OUT_CONNECT || pgwCh->nState == GWS_IN_WAIT_OUT_CALL)
		{//该Pending只是一个事件，底层并没进入pending!提前进入该状态，只是为了判断号码规则
			//do nothing
		}
		else if (pgwCh->nState == GWS_WAIT_TO_IDLE)	//在等待空闲事件，pending事件不处理！
		{
			//do nothing
		}
		else if(-1 != pgwCh->nCallDir)	//被用的通道才需要清理，否则通道状态应该会自动恢复
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh != NULL)
			{	
				if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
				{
					pgwCh->nBindCh = -1;
					NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
					break;
				}
			}
			//其他状态的通道挂起，需要到CALL_FINISHED状态，
			//看看是否有绑定的通道也需要清理
			pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
 			if(pgwCh->nState == GWS_OUT_WAIT_SHAIHAO)//刚开始筛号就挂机，需要通知筛号程序停止筛号,
			{
				PGLOBALCALLCOUNTSH_ITEM pCallCnt = NULL;
				NextStat(__LINE__,pgwCh,GWS_OUT_PAUSE_SHAIHAO);
 				CtiChToPcmTs(nCh,&pcm,&ts);
				ts = ts*16 + pcm%16;
				addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
				addr.sin_port = htons(port);
				addr.sin_family = AF_INET;
#ifdef SH_SUPPORT //ts也使用ip通道号！
				sprintf(szShaihaoInfo, "SREL%d:%d:%d", nCh, pgwCh->nBindCh, pgwCh->nBindCh);
#else
				sprintf(szShaihaoInfo,"SREL%d:%d:%d",nCh,ts,pgwCh->nBindCh);
#endif
				//数据以0结尾
				sendto(g_Cmdfd, szShaihaoInfo, strlen(szShaihaoInfo)+1,
					0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
				pCallCnt = &g_glbcallcnt.shInfo_cnt;
				pCallCnt->unStopNum ++;
#ifdef SH_SUPPORT	//需要停止RTP转发
				LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0, __LINE__);

				SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0);
#endif
			}
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			break;	
		}
	case CTI_CALL_VOIP_SESSION_PROCEEDING:
	case CTI_CALL_WAIT_REMOTE_PICKUP:
	case CTI_ISDN_CHPREFERENCE:
	//case ...:	//其他表示回铃的状态
		if (nDriverState == CTI_ISDN_CHPREFERENCE)
		{
			pgwCh->bChPreferenced = TRUE;
		}

		//毫无疑问这是呼出端的状态
		if(pgwCh->nCallDir != CALL_OUT)
		{
			//is something wrong?
			//补救
			break;
		}
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
		{//啥情况？
			pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			break;
		}

		if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
		{
			pgwCh->nBindCh = -1;
			NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
			break;
		}

		if (pgwCh->nState == GWS_OUT_WAIT_CALL_RESULT ||
			pgwCh->nState == GWS_OUT_START_SHAIHAO ||
			pgwCh->nState == GWS_OUT_WAIT_SHAIHAO)	//在筛号过程中收到acm消息
		{
			if (nDriverState == CTI_CALL_WAIT_REMOTE_PICKUP)	//开启了向IP侧反向发送回铃音
			{
				if (g_globalrule.bTdmSideRingBackEnable)
				{
					CtiSendTone(pgwCh->nCh, 5);//数字端向IP方发送回铃音，类型为5
				}
			}

			//++start++ add by fangbo for OS-10940   ACM消息 CPS subscnber free 发送180, no indication 发送183
			//获取ISUP ACM消息BCI字段
			if (pgwCh->nChType == CTI_ISUP_CH)
			{
				int nChargeInd = SsmGetKB(pgwCh->nCh);
				int nHex = (nChargeInd & 0xc) >> 2;

				LogWrite(LOG_INFO, "chid=%04d get acm bci charge indicator=0x%02x, CPS=0x%02x, g_nEnableCpg183180=%d\n", 
					pgwCh->nCh, nChargeInd, nHex, g_nEnableCpg183180);

				if (g_nEnableCpg183180 == 2)   //在模式2条件下处理
				{
					if (nHex == 0)	 //CPS no indication  10
					{
						pgwBindCh->nIsCPSFor180Or183 = 1;	//发送183
					}
					else if (nHex == 1)   //CPS subscnber free	16
					{  
						pgwBindCh->nIsCPSFor180Or183 = 4;  //发送180
					}
					else
					{
						pgwBindCh->nIsCPSFor180Or183 = -1;
					}
				}
			}
			//++end++ add by fangbo for OS-10940

			//对接vos软交换，
			//延时发送183"模式1"(0)时,收到vos的invite消息之后，在PSTN侧发送IAM消息，然后等待ACM消息，如果在设定的时间之内没有收到ACM消息，则在sip侧回复183消息，如果之后收到了PSTN侧的ACM消息，则在sip侧再发送一次183消息；如果在设定的时间之内收到ACM消息，则回复183消息，之后也不再发送183消息
			//延时发送183"模式2"(1)时,只在超时时发送一个183，在超时时间内收到acm不发送183
			if (g_globalrule.nFirstRingback && g_globalrule.nSend183DelayMode == 1)
			{
				break;
			}

			/*+++start+++ add by fangbo for DS-56310, 2017-08-30 */
			if (pgwCh->nChType == CTI_ISUP_CH)
			{
				int ret = CtiGetIsupParameter(pgwCh->nCh, 0x06, 0x12, pgwCh->ucACMContent, sizeof(pgwCh->ucACMContent), &(pgwCh->nLength));
				if (-1 == ret)
					pgwCh->nLength = 0;
			
				char szIsupReason[32] = {0};
				if (pgwCh->nLength > 0)
				{
					UCHAR ucACMResaon = 0;
					ucACMResaon = pgwCh->ucACMContent[1] & 0x7f;    // 01111111
					sprintf(szIsupReason, "IsupReason:%d,%x", pgwCh->nLength, ucACMResaon);
					CtiSetSipPara(szIsupReason);
				}
				else
				{
				
					sprintf(szIsupReason, "IsupReason:0,0");
					CtiSetSipPara(szIsupReason);
				}
			}
			/*+++end+++ add by fangbo for DS-56310, 2017-08-30 */
			
			NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_RING);
			
			if(!pgwCh->bCallTest && g_ShaihaoConfig.nEnable)
			{
				//NextStat(__LINE__,pgwCh,GWS_OUT_START_SHAIHAO); //筛号已经提前启动了
			}
			else
			{
				if (pgwCh->bChPreferenced == TRUE)
				{
					int nRmtCh = CtiGetIsdnRmtChNo(pgwCh->nCh);
					LogWrite(LOG_INFO, "CTI_ISDN_CHPREFERENCE CtiGetIsdnRmtChNo %d old %d\n", nRmtCh, pgwCh->nCh);
					if (nRmtCh != -1 && pgwCh->nBindCh != -1 && nRmtCh != pgwCh->nCh)
					{	
						PGWCH pgwRmtCh = GetGwCh(nRmtCh);
						if (pgwRmtCh == NULL)
						{
							break;
						}
						memcpy(pgwRmtCh, pgwCh, sizeof(struct _tagGWCH));
						pgwRmtCh->nCh = nRmtCh;
						pgwBindCh->nBindCh = nRmtCh;

						pgwRmtCh->bChPreferenced = FALSE;

						CtiSetIPOctId(pgwRmtCh->nBindCh, pgwRmtCh->nCh);
						NextStat(__LINE__, pgwCh, GWS_IDLE);
						NextStat(__LINE__, pgwRmtCh, GWS_OUT_WAIT_CONNECT);
					}
				}
				else
				{
					NextStat(__LINE__, pgwCh, GWS_OUT_WAIT_CONNECT);
				}
			}
		}
		break;
	case CTI_CALL_TALKING:	//进入通话中
		if(pgwCh->nCallDir == CALL_OUT)
		{
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{//啥情况？
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}

			if (pgwBindCh->nBindCh != pgwCh->nCh)	//绑定通道的绑定通道不是自己，出问题啦！
			{
				pgwCh->nBindCh = -1;
				NextStat(__LINE__, pgwCh, GWS_CALL_CLEAR);
				break;
			}

			if (g_globalrule.bTdmSideRingBackEnable)
			{
				CtiStopSendTone(pgwCh->nCh);//数字端停止向对方发送回铃音
			}
			NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_PICKUP);
			//如果开启发送100rel 需要设置等待Prack超时
			if (g_globalrule.nSend100rel != 0)
			{
				pgwBindCh->dwWaitPrackCount = GetTickCount();
			}
 			if(pgwCh->nState == GWS_OUT_WAIT_SHAIHAO)//刚开始筛号就进入通话，需要通知筛号程序停止筛号，
			{
				PGLOBALCALLCOUNTSH_ITEM pCallCnt = NULL;
				NextStat(__LINE__,pgwCh,GWS_OUT_PAUSE_SHAIHAO);
 				CtiChToPcmTs(nCh,&pcm,&ts);
				ts = ts*16 + pcm%16;
				addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
				addr.sin_port = htons(port);
				addr.sin_family = AF_INET;
#ifdef SH_SUPPORT //ts也使用ip通道号！
				sprintf(szShaihaoInfo, "SREL%d:%d:%d", nCh, pgwCh->nBindCh, pgwCh->nBindCh);
#else
				sprintf(szShaihaoInfo,"SREL%d:%d:%d",nCh,ts,pgwCh->nBindCh);
#endif
				//数据以0结尾
				sendto(g_Cmdfd, szShaihaoInfo, strlen(szShaihaoInfo)+1,
					0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
				pCallCnt = &g_glbcallcnt.shInfo_cnt;
				pCallCnt->unStopNum ++;
#ifdef SH_SUPPORT	//需要停止RTP转发
				LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
						pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0, __LINE__);

				SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0);
#endif
			}
			NextStat(__LINE__,pgwCh,GWS_OUT_CONNECTED);

		}
		else if((pgwCh->nCallDir == CALL_IN) && (pgwCh->nCallinHold))
		{
			NextStat(__LINE__,pgwCh,GWS_IP_CALLIN_HOLD);
		}
		else if (pgwCh->nCallDir == CALL_IN)
		{
			/**++start++ add by fangbo for OS-12416 PSTN呼入时 回铃音自定义设置 **/
			/** 这里驱动上报数字侧进入到通话状态, 也需要再关闭一次声音 **/
			if (g_globalrule.bPstnToIpCustomRingBack && pgwCh->bPlayRingBackStart)
			{
				if (!CtiStopPlay(pgwCh->nCh))
					pgwCh->bPlayRingBackStart = false;
			}
			/**++end++ add by fangbo for OS-12416 **/
		}
		break;
	case CTI_ISUP_LocallyBlocked:  //在呼叫挂起以后，让本端闭塞通道也进入空闲，因为它还应能呼出
	case CTI_CALL_STANDBY:	//空闲
		//如果是呼入端进入空闲，也有可能是因为主叫挂机造成的
		//if(pgwCh->nCallDir == CALL_IN)
		//{
			pgwCh->bNoHangupInClear = TRUE;
			if(pgwCh->nState != GWS_IDLE
				&& pgwCh->nState != GWS_WAIT_TO_IDLE
				&& pgwCh->nState != GWS_CALL_CLEAR
				&& pgwCh->nState != GWS_CALL_FINISHED
				&& pgwCh->nState != GWS_UNUSABLE
				//&& pgwCh->nState != GWS_OUT_MAKE_CALL			//通道准备外呼，收到空闲消息不予处理！是上一次呼叫的空闲事件！
				//&& pgwCh->nState != GWS_OUT_WAIT_CALL_RESULT	//通道已经在外呼中，收到空闲消息不予处理！是上一次呼叫的空闲事件！
				&& pgwCh->nState != GWS_OUT_WAIT_RADIUS_AUTH
				)
			{
				if (g_globalrule.nPSTNCallForWarding == 1) //根据条件自动呼转
				{
					if (g_globalrule.nRemoteSipHeartBeat == 0)
					{
						if(pgwCh->nState == GWS_IN_WAIT_OUT_CALL && g_sip4Call[pgwCh->nRemoteId].nSipCallOutFailedCount < g_globalrule.nInviteNoResponseTime)
						{
							g_sip4Call[pgwCh->nRemoteId].nSipCallOutFailedCount++;
							printf("g_sip4Call[%d].nSipCallOutFailedCount(PCM) = %d\n", pgwCh->nRemoteId, g_sip4Call[pgwCh->nRemoteId].nSipCallOutFailedCount);
						}
					}
				}
				if (pgwCh->bCallTest)
				{
					memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
					memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
					memset(pgwCh->szUsertoUserInfo,0,sizeof(pgwCh->szUsertoUserInfo));
				}
				pgwCh->nFinRsn = FIN_RSN_STATE_IDLE;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				//执行finish
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);

				//执行clear
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);
				
		}
		else if (pgwCh->nState == GWS_CALL_FINISHED)	//已经是finish，也需要执行掉
		{
			//执行finish
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);

				//执行clear
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);
		}
		//}
		else if (pgwCh->nState == GWS_CALL_CLEAR) //已经是clear需要执行掉。
		{
				//执行clear
				if (pgwCh->nCallDir == CALL_IN)
					HandleCallInCh(pgwCh);
				else if (pgwCh->nCallDir == CALL_OUT)
					HandleCallOutCh(pgwCh);
		}
		//DS-58621 这里要释放占有的主叫号码池资源		
		nPcm = GetPcmByCh(pgwCh->nCh);
		if(pgwCh->nCallerPoolPos != -1)
		{
			ReleaseCallerIDResource(pgwCh->sztmpCallerId,&g_CallerInfo_IP2Tel,nPcm,pgwCh->nCallerPoolPos);
			pgwCh->nCallerPoolPos = -1;
		}
		//其他通道，不管出于何种状态，都要切到idle！
		CtiSetBindFlag(pgwCh->nCh, FALSE);		
		NextStat(__LINE__, pgwCh, GWS_IDLE);	
		pgwCh->bNoHangupInClear = FALSE;
		//被叫端进入空闲只能是自己调用hangup，不用处理

		if (g_nListenCh == pgwCh->nCh)	//数字通道被监听状态，检查是否为被通道空闲了，如果已空闲，那么重新监听。
		{
		#ifdef P1010
			int nlistener_port = 60002;
			int slotNum = CtiGetSlotNum();
			if (slotNum >= 0 && slotNum < 8)
				nlistener_port = 14192;
			else
				nlistener_port = 60002;
		#else
			int nlistener_port = LISTENER_PORT;
		#endif
			CtiSetListener(g_nListenCh, FALSE, "", nlistener_port, g_callMonitorConditons.nMonitorEth);
			//+++START+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
			g_nListenCh = -1;
			//发个停止监听命令给客户端，让客户端退出
			struct sockaddr_in addr_listen;
			memset(&addr_listen, 0, sizeof(addr_listen));
			addr_listen.sin_family = AF_INET;
			addr_listen.sin_addr.s_addr = inet_addr(g_szListenAddr);
			addr_listen.sin_port = htons(nlistener_port);
			char data[4];
			memset(data, 0, sizeof(data));
			data[0] = 0x15;
			data[1] = 0x16;
			data[2] = 0x17;
			if (sendto(g_skSendData, data, 3, 0, (struct sockaddr*)&addr_listen, sizeof(struct sockaddr_in)) < 0)
			{
				LogWrite(LOG_WARNING, "send data to %s failed,ErrCode = %d!", g_szListenAddr, WSAGetLastError());
			}
			//+++END+++added by ym for DS-39811 监听的通道信息在服务中维护，不在WEB中维护 2015/08/24
		}

		break;
	case CTI_CALL_VOIP_CALL_ON_HOLD:
		pgwCh->nCallinHold = 1;
		NextStat(__LINE__,pgwCh,GWS_HOLD_ON); 
		break;
	case CTI_CALL_RINGING:	//振铃，说明有呼入
		if(pgwCh->nCallDir == CALL_IN)
		{
			if (pgwCh->nRcv183Msg == 1 && g_globalrule.bIpSideRingBackEnable)
			{
				CtiSendTone(pgwCh->nCh,2);//数字端向对方发送回铃音
			}
			else if (g_globalrule.bPstnToIpCustomRingBack)//PSTN->IP呼叫方向 自定义回铃音 add by fangbo for OS-12416, 2018-07-25
			{
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
				if (NULL == pgwBindCh) break;

				if (pgwBindCh->nRec18xCode == 180)
				{
					pgwCh->nTone = IVR_Echo_Ring;
					if (play_voice(pgwCh, TIPELEM_EchoRing))
					{
						LogWrite(LOG_INFO, "play_voice start! bPlayRingBackStart = %d, line %d", pgwCh->bPlayRingBackStart, __LINE__);
						pgwCh->bPlayRingBackStart = true;
					}
					else
					{
						LogWrite(LOG_ERROR, "play_voice failed! bPlayRingBackStart = %d, line %d", pgwCh->bPlayRingBackStart, __LINE__);
					}
					pgwCh->nTipFileType = TIPELEM_EchoRing;
				}
				else
				{
					LogWrite(LOG_INFO, "rec %d, no play_voice! line %d", pgwBindCh->nRec18xCode, __LINE__);
				}
			}
			else if (g_globalrule.bSmgPstn2IpRecv180to183StopTone)
			{
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
				if (NULL == pgwBindCh)
				{
					pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					break;
				}

				CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwBindCh->nCh, &pgwBindCh->nRec18xCode);
				if (pgwBindCh->nRec18xCode == 180)   //180才开始播放回铃音
				{
					CtiSendTone(pgwCh->nCh, 2);
					pgwCh->bPlayRingBackStart = true;  //用bPlayRingBackStart变量记录下回铃音是否在发送
				}
			}
			
			//+++START+++added by ym for DS-37669 数字网关呼入过一段时间自动挂断 2015/5/12
			//SS1作为入中继，若sip侧快速摘机，导致tdm侧在setkb还没有进入振铃，导致pickup失败，需要在这里再pickup下。
			if (pgwCh->nChType == CTI_SS1_CH && pgwCh->nState == GWS_IN_CONNECTED)
			{
				CtiPickup(pgwCh->nCh);
			}
			//+++END+++added by ym for DS-37669 数字网关呼入过一段时间自动挂断 2015/5/12

		
		}
		break;
	default:
		break;
	}

}
//数字处理呼入的通道
void DGTHandleCallInCh(PGWCH pgwCh)
{
	int nActiveState;
	int ActiveSession ;
	PGWCH pgwBindCh = NULL;
	char szcmd[256] = {0};
	char szCallerID[PHONE_NO_LENGTH] = {0};
	DWORD dwTime = 0;
	DWORD dwCurrentTime = 0;
	PGWCH pgwBindCh2 = NULL;
	int nPcm = -1;
	int nPstnProvider = 0;	//电话运营商 
	int nDialRslt = 0;
	DWORD ulAddr;
	char szWarning[256] = {0};
	char szAreaCode[64];
	char szMatchDial[256] = {0};
	map<string,PSIPRESOURCE>::iterator iter;
	map<int, PCDRINFO>::iterator iter2;
	PSIPRESOURCE pTmp = NULL;
	struct matching_message dial_match_msg;
	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_IN_WAIT_RADIUS_AUTH:	break;
	case GWS_IN_CALL_IN:	//有呼叫呼入，需要绑定呼出通道呼出
		{
			bool bDstIsGroup = FALSE;
			int nDstGroup;
			int nDstPort;
			int PortsNum;
			char szRemoteAddr[128];
			int nRemotePort;
			int nSrcGroup;
			bool bSrcIsGroup;
			int nLineType = LINE_TYPE_TDM;
			char szCallerId[256];
			char szTmpCallerId[256];
			char szTmpCalledId[256];
			int nRouteRslt = -1;
			int nFirstRule;
			char szSecondCallerID[256] = {0};
			char szOriginalCalledID[256] = {0};
			char szTmpOriginalCalledId[256] = {0};
			BOOL bExistSecId = FALSE;
			//+++START+++added by gb for DS-40287 实现sip中继组的并发限制
			int nForbidden = 0;
			int nCallOutResource = 0;
			memset(&dial_match_msg, 0, sizeof(struct matching_message));
#if defined(SMG2060L) || defined(P1010) || defined(SMG3016)
			int nPcm = GetPcmByCh(pgwCh->nCh);
			if((nPcm >= 0 && nPcm < MAX_PCM_NUM && g_pcmTrunk[nPcm].bAuthorizationState == FALSE))
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			
				sprintf(szWarning,"ERROR:PSTN Call IN, PCM%d NO Authorization", nPcm);
				WriteRunInfo("ErrorData",szWarning,0);
				WriteRunInfo("warning.log",szWarning,1);
				break;
			}			
#else
			if(g_bTrialVer && g_nExpireTime <= 0)
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				strcpy(szWarning,"ERROR:Authorization has expired!");
				WriteRunInfo("ErrorData",szWarning,0);
				WriteRunInfo("warning.log",szWarning,1);
				break;
			}
#endif			
			gettimeofday(&pgwCh->StartTime, NULL);
			pgwCh->nGroupIndex = 0;
			nSrcGroup = pgwCh->nGroupIndex;
			bSrcIsGroup = true;
			nFirstRule = g_globalrule.nTelToIPFirstRule;
			//收号
			if(g_nDeviceModel == UMG_EM && g_emParam.nReceiveNumber[pgwCh->nCh-MAX_IP_CH])
			{
				if(strlen(pgwCh->szCalledId) > 0)	//收到号码了才计算是否超时
				{
					pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
				}
				else
				{
					if(pgwCh->dwStateLastTime < g_globalrule.nDialTimeout*1000)
					{
						break;
					}
					else
					{
						pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;
						CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						sprintf(szWarning,"ERROR:Number-receiving timeout!");
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
						break;
					}
					
				}
				nDialRslt = CheckDialDigit(pgwCh,pgwCh->szCalledId,pgwCh->nDialTime,szMatchDial,&dial_match_msg);
				//printf("called=%s,result=%d,type=%d,index=%d\n",pgwCh->szCalledId,nDialRslt,dial_match_msg.type,dial_match_msg.index);
				if(nDialRslt <= 0)
				{
					pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					sprintf(szWarning,"ERROR:Number-receiving failed,calledid=%s, please check the configuration!",pgwCh->szCalledId);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					break;
				}
				else if(nDialRslt == 1)
					break;
				if(dial_match_msg.index == FUNCTION_CODE_HANGUP && g_emParam.nEnableFunctionCode[pgwCh->nCh-MAX_IP_CH])
				{
					LogWrite(LOG_INFO, "ch %d receive function code: hangup",pgwCh->nCh);
					pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}
				//收号规则过滤
				char* pstr = strstr(pgwCh->szCalledId,"#");
				if(pstr != NULL)
				{
					pgwCh->szCalledId[pstr-pgwCh->szCalledId] = '\0';
				}
			}
			/*if (pgwCh->nDstGroup == -1 || pgwCh->nRemoteId == -1)	//sip中继功能会重新进来，此时不需要再获取主被叫号码和收号过滤
			{
				//modify by fangbo for OS-9275. 2016-12-16
				if (g_globalrule.nEnableSs1HotLine == 1)
				{
					sprintf(pgwCh->szCallerId, "%d", pgwCh->nCh);
					sprintf(pgwCh->szCalledId, "%d", pgwCh->nCh);
				}
				else
				{
					CtiGetCallerId(pgwCh->nCh,pgwCh->szCallerId,0);	//获取主叫号码
					CtiGetPhoNumStr(pgwCh->nCh,pgwCh->szCalledId,g_globalrule.nSIPCalledIdPalce);	//获取被叫号码			
				}
				
				CtiGetUsertoUserInfo(pgwCh->nCh,pgwCh->szUsertoUserInfo);	//获取UsertoUserInfo

				if (pgwCh->nChType == CTI_SS1_CH)
				{
					if (strlen(pgwCh->szCalledId) != 1)
					{
						pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;		
					}
				}
				else
				{
					pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;	
				}
				//收号规则过滤
				char* pstr = strstr(pgwCh->szCalledId,"#");
				if(pstr != NULL)
				{
					pgwCh->szCalledId[pstr-pgwCh->szCalledId] = '\0';
				}

				//*++start++ add by fangbo for OS-10204, 2017-05-25 
				int nCalledIdLen = strlen(pgwCh->szCalledId);
				if (nCalledIdLen == 0 && pgwCh->bsTone != true)
				{
					CtiSendTone(pgwCh->nCh, 0);
					pgwCh->bsTone = true;
				}

				if (nCalledIdLen > 0 && pgwCh->bsTone == true && pgwCh->beTone != true)
				{
					CtiStopSendTone(pgwCh->nCh);
					pgwCh->beTone == true;
				}
				//++end++ add by fangbo for OS-10204, 2017-05-25 
				
				if((pgwCh->nFinishRcvNum == 0 || pgwCh->nFinishRcvNum == 2)
				&& ((nDialRslt = CheckDialDigit(pgwCh,pgwCh->szCalledId,pgwCh->nDialTime,szMatchDial)) <= 0)
				) 
				{
					pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					sprintf(szWarning,"ERROR:Number-receiving failed,calledid=%s, please check the configuration!",pgwCh->szCalledId);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					break;
				}
				if (pgwCh->nChType == CTI_SS1_CH)
				{
					if (g_globalrule.bDefaultRcvCallerID)
					{//上层一号信令设置:先接收一位被叫号码，在接收主叫，然后在继续接收主叫
						if(nDialRslt == 1 && (pgwCh->nFinishRcvNum == 0 || pgwCh->nFinishRcvNum == 2))
						{
							if (pgwCh->nPrePhoNumLen < strlen(pgwCh->szCalledId))
							{//接收到新号码发送，
								if (pgwCh->nFinishRcvNum == 0)
								{//如果接收到的是第一位被叫号码，则发送表示请求主叫的信号
									CtiPhoSendR2(pgwCh->nCh, 2);
									pgwCh->nFinishRcvNum = 2;
								}
								else
								{//如果接收到的后面的被叫号码,则发送表示请求下一位被叫的信号
									CtiPhoSendR2(pgwCh->nCh, 1);							
								}
							}	
							pgwCh->nPrePhoNumLen = strlen(pgwCh->szCalledId);
							break;
						}
						else if(nDialRslt == 2)
						{//如果接收被叫超时，则发送A3p信号，让对端进入发送KD等待KB的状态
							CtiPhoSendR2(pgwCh->nCh, 3);
							pgwCh->nFinishRcvNum = 1;
							break;
						}
						else
						{//号码接收完毕发送0X3
							pgwCh->nFinishRcvNum = 1;
							if(CtiGetChState(pgwCh->nCh) == S_CALL_Ss1InWaitPhoNum) 
							{
								CtiPhoSendR2(pgwCh->nCh, 2);
							}

							if(CtiGetChState(pgwCh->nCh) != S_CALL_PENDING)
							{//等待进入状态机进入PENDING状态(接收到对端的KD)以后，在发送KB
								break;
							}
						}
					}
					else
					{//如果不接收主叫
						//如果匹配，但还没收全
						if(nDialRslt == 1 && pgwCh->nFinishRcvNum == 0)
						{//还没接收完成发送R2信号(0X1类型)	
							if (pgwCh->nPrePhoNumLen < strlen(pgwCh->szCalledId))
							{//接收到新号码发送0X1
								CtiPhoSendR2(pgwCh->nCh, 1);
							}
							pgwCh->nPrePhoNumLen = strlen(pgwCh->szCalledId);
							break;
						}
						else if(nDialRslt == 2)
						{//如果超时，号码还未接收完全，则发送
							CtiPhoSendR2(pgwCh->nCh, 3);
							pgwCh->nFinishRcvNum = 1;
							break;
						}
						else
						{//号码接收完毕发送0X3
							pgwCh->nFinishRcvNum = 1;
							if(CtiGetChState(pgwCh->nCh) == S_CALL_Ss1InWaitPhoNum) 
							{
								CtiPhoSendR2(pgwCh->nCh, 2);
							}

							if(CtiGetChState(pgwCh->nCh) != S_CALL_PENDING)
							{
								break;
							}
						}
					}
				}
				else
				{
					if(nDialRslt == 1) break;
				}
				
				if (pgwCh->bsTone)
				{
					CtiStopSendTone(pgwCh->nCh);
					pgwCh->bsTone = false;
					pgwCh->beTone = false;
				}	
			}*/
			//目前只考虑IP卡进来的，只有匹配或不匹配的情况，没其他的

			//查找跟通道绑定的SIP账号
			nRouteRslt = GetSipAccountInfoByCh(pgwCh,dial_match_msg.index);
			if(nRouteRslt == -1)
			{
				pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				sprintf(szWarning,"ERROR:ch %d can not find sip account or sip account is not registered!",pgwCh->nCh);
				WriteRunInfo("ErrorData",szWarning,0);
				WriteRunInfo("warning.log",szWarning,1);
				break;
			}

			//记录未变换的主被叫号码
			strcpy(pgwCh->szOriginalCallerID,pgwCh->szCallerId);
			strcpy(pgwCh->szOriginalCalledID,pgwCh->szCalledId);
			//路由规则与号码变换规则，按配置顺序执行
			if(nFirstRule == ROUTE_FIRST)
			{
				strcpy(szTmpCallerId,pgwCh->szCallerId);
				strcpy(szTmpCalledId,pgwCh->szCalledId);
				strcpy(szOriginalCalledID, CtiGet1stPhoNumStrA(pgwCh->nCh));
			}
			else
			{
				strcpy(szOriginalCalledID, CtiGet1stPhoNumStrA(pgwCh->nCh));
				if (strlen(szOriginalCalledID) > 0)
				{
					LogWrite(LOG_INFO,"The SecondCallerID is %s szCalledId %s, line %d",szOriginalCalledID, pgwCh->szCalledId, __LINE__);
					bExistSecId = TRUE;
					/* ++start++ add by fangbo for SMG2165-1 bug95. 2017-05-02 */
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwCh->szCallerId,pgwCh->szCalledId,szOriginalCalledID,
								szTmpOriginalCalledId,DIR_ORICALLEE,nLineType,bExistSecId);
					strcpy(szOriginalCalledID,szTmpOriginalCalledId);
					/* ++end++ add by fangbo for SMG2165-1 bug95. 2017-05-02 */					
				}
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwCh->szCallerId,pgwCh->szCalledId,"",
										szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwCh->szCallerId,pgwCh->szCalledId,"",
										szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
				strcpy(szCallerId,pgwCh->szCallerId);
			}
			//记录变换后的主被叫号码
			strcpy(pgwCh->szCallerID,szTmpCallerId);
			strcpy(pgwCh->szCalledID,szTmpCalledId);

			if ((3 != g_globalrule.nPSTNCallForWarding))
			{
			
	#ifdef SMG3064_MO
				nDstGroup = 0;
				bDstIsGroup = TRUE;
	#else
				//客户业务系统要控制呼叫
				//added by zhahaobing for DS-57810
				if(g_nIsSetCallCtl > 0 && pgwCh->nIsLoadCallCtl <= 0)
				{
					//转换通话开始时间,DS-57810
					SYSTEMTIME st;
					GetLocalTime(&st);
					sprintf(pgwCh->BeginTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
							st.wYear,
							st.wMonth,
							st.wDay,
							st.wHour,
							st.wMinute,
							st.wSecond,
							st.wMilliseconds);
					pthread_mutex_lock(&mutexCDRbuf);
					g_ncallCtlPGWCH.push_back(pgwCh->nCh);//互斥		
					pthread_mutex_unlock(&mutexCDRbuf);
					NextStat(__LINE__, pgwCh, GWS_IN_WAIT_HTTPPOST_SERVER);
					break;
				}

				int nRstFlg = 0;
				/*if((nRouteRslt = RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,szOriginalCalledID,
					&nDstGroup,&bDstIsGroup,nLineType, &nRstFlg
					)) == -1)
				{//路由失败
					pgwCh->nBlkFinInfo = nRstFlg;
					//数字通道没有直接对应关系
					//所有的对应全靠路由表实现
					pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
					{
						CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
					}
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					sprintf(szWarning,"ERROR:Route failed, please check the configuration of 'PSTN->IP' route (srcgroup:%d)!",nSrcGroup);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);
					break;					
				}*/
	#endif
			}
			
			//+++START+++added by gb for DS-40287 实现sip中继组的并发限制
			nForbidden = 0;
			nDstGroup = 0;
			/*if(nDstGroup < MAX_SIP_GROUPS  &&  nDstGroup > -1) //合法的sip中继组编号
			{
				if(g_sipGroup[nDstGroup].nCallOutResource  != 0)
				{
					nCallOutResource = GetSipGrroupCallOutResource(nDstGroup);
					if(nCallOutResource >= g_sipGroup[nDstGroup].nCallOutResource)
					{
						nForbidden =  1;
						pgwCh->nFinRsn = FIN_RSN_SIPTRUNK_NORESOURCE;
						CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						sprintf(szWarning,"ERROR:Calls form this sip trunk group reach the maximum number of call-out resource!", pgwCh->szRemoteAddr);
						WriteRunInfo("ErrorData",szWarning,0);
						WriteRunInfo("warning.log",szWarning,1);
						break;
					}
				}
			}*/
			//+++END+++added by gb for DS-40287 实现sip中继组的并发限制
		
			//数字网关，IP/数字
			int nCallOutCh, nTrunkIndex;

			//判断是否该sip中继组内所有中继的呼叫失败次数都达到呼转要求
			LogWrite(LOG_WARNING, "PSTNCallForWarding %d, InviteNoResponseTime %d, PSTNCallFWDSipTrunkGId %d,(old nDstGroup %d)", 
					 g_globalrule.nPSTNCallForWarding, g_globalrule.nInviteNoResponseTime, g_globalrule.nPSTNCallFWDSipTrunkGId, nDstGroup);
			if ((1 == g_globalrule.nPSTNCallForWarding&&(StartToCallFWDing(nDstGroup) == TRUE))
				|| (2 == g_globalrule.nPSTNCallForWarding)
				|| (3 == g_globalrule.nPSTNCallForWarding))
			{
				//启用呼转
				nDstGroup = g_globalrule.nPSTNCallFWDSipTrunkGId;
				if (3 == g_globalrule.nPSTNCallForWarding)
				{	
					WORD wPcmLinkStatus;
					int nSrc, nPcmIndex, nDisConnectCount1, nDisConnectCount2;

					//两个pcm中继组，当呼出的中继组中全部pcm中继都不可用，转ip呼出
					if (nSrcGroup == 0)
						nSrc = 1;
					else
						nSrc = 0;

					nDisConnectCount1 = 0;
					nDisConnectCount2 = 0;
					for (nPcmIndex = 0; nPcmIndex < MAX_PCM_TRUNKS; nPcmIndex++)
					{
						if(g_pcmTrunk[nPcmIndex].nGroupIndex == nSrc)
						{
							nDisConnectCount1++;
							CtiGetPcmLinkStatus(nPcmIndex, &wPcmLinkStatus);
							if(wPcmLinkStatus & 0x1)
							{
								nDisConnectCount2++;
							}
						}
					}
					if (nDisConnectCount1 =! 0 && nDisConnectCount1 == nDisConnectCount2)
					{
						nDstGroup = g_globalrule.nPSTNCallFWDRMTSipTrunkGId;
					}
				}
				bDstIsGroup = TRUE;
			}
			
			//nTrunkIndex	= FindSIPTrunkFromGroup(nDstGroup,szTmpCalledId);
			nTrunkIndex = g_globalrule.nCurrentServerIndex;

			if(nTrunkIndex < 0)
			{
				if (1 == g_globalrule.nPSTNCallForWarding)//资源不足开启呼转
				{
					nDstGroup = g_globalrule.nPSTNCallFWDSipTrunkGId;
					nTrunkIndex	= FindSIPTrunkFromGroup(nDstGroup);
				}
				if(nTrunkIndex < 0)
				{
					pgwCh->nFinRsn = FIN_RSN_SIPTRUNK_NORESOURCE;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					sprintf(szWarning,"ERROR:Can't find a siptrunk from SIP trunk group(sipgroup:%d)!",nDstGroup);
					WriteRunInfo("ErrorData",szWarning,0);
					WriteRunInfo("warning.log",szWarning,1);				
					break;	
				}
			}

			if((nCallOutCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				sprintf(szWarning,"ERROR:Can't find an idle IP channel for call-out(sipgroup:%d)!",nDstGroup);
				WriteRunInfo("ErrorData",szWarning,0);
				WriteRunInfo("warning.log",szWarning,1);
				break;	
			}
			
			pgwBindCh = GetGwCh(nCallOutCh);

			if (IsIpv6(g_sip4Call[nTrunkIndex].szRemoteAddr))
				sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"[%s]:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);		
			else
			{
				if(!g_sip4Call[nTrunkIndex].bSIPAgent)
					sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"%s:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);		
				else
					sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"%s",g_sip4Call[nTrunkIndex].szSAusername);
			}
			if (pgwBindCh->bHaveSipCallOutResource) //绑定通道之前占用过一个SIP外呼资源？
			{
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						if (pTmp->nSipOutResource > 0)
						{
							pTmp->nSipOutResource--;
						}
					}
				}
				pgwBindCh->bHaveSipCallOutResource = FALSE;
			}
			//分配一个资源
			if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
			{
				pTmp = (PSIPRESOURCE)iter->second;
				if (pTmp)
				{
					pTmp->nSipOutResource++;
				}
			}
			pgwBindCh->bHaveSipCallOutResource = TRUE;

										
			pgwBindCh->nRemoteId = nTrunkIndex;
			pgwBindCh->nGroupIndex = nDstGroup;
#if defined(SMG3064_MO)
			if (nDstGroup == 0) //3064容灾 等于1 呼转使用
			{	
				pgwBindCh->nDstPcmId = pgwCh->nPCMIndex;
			}	
#endif
			pgwCh->nDstGroup = nDstGroup;
			pgwCh->nRemoteId = nTrunkIndex;

			pgwCh->nBindCh = pgwBindCh->nCh;
			pgwBindCh->nBindCh = pgwCh->nCh;

		#ifdef B60L
			//将两个通道Talkwith
			CtiTalkWith(pgwCh->nCh, pgwCh->nBindCh);
		#endif
			CtiSetIPOctId(pgwCh->nBindCh , pgwCh->nCh);
			//另一侧需要记录号码
			strcpy(pgwBindCh->szOriginalCallerID,pgwCh->szOriginalCallerID);
			strcpy(pgwBindCh->szOriginalCalledID,pgwCh->szOriginalCalledID);
			strcpy(pgwBindCh->szCallerID,pgwCh->szCallerID);
			strcpy(pgwBindCh->szCalledID,pgwCh->szCalledID);

			NextCallDir(__LINE__,pgwBindCh,CALL_OUT);
			//PSTN2IP认证,创建线程，等待认证结果
			if (g_RadiusConfig.nEnableRadius && g_RadiusConfig.nPstn2IP && g_RadiusConfig.nEnableAuth)
			{
				NextStat(__LINE__, pgwCh, GWS_IN_WAIT_RADIUS_AUTH);
			}
			else
			{
				pgwCh->nDialTime = 0;
				pgwCh->nDialCheckIndex = 0;
				NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
				NextStat(__LINE__, pgwCh, GWS_IN_WAIT_OUT_CALL);
			}

			break;
		}					
	case GWS_IN_WAIT_OUT_CALL: 
		{
			//不断查询pengding原因，防止出现真正挂机
			if (CtiGetChState(pgwCh->nCh) == CTI_CALL_PENDING)
			{
				if(CtiGetPendingReason(pgwCh->nCh) != CTI_PEND_WaitBckStpMsg)
				{
					pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}
			if(g_emParam.nEnableFunctionCode[pgwCh->nCh-MAX_IP_CH])
			{
				CheckFunctionCode(pgwCh);
			}
			break;	
		}
	case GWS_IN_SEND_RING:		//呼入端需要发送振铃消息
		{
			SetSIPTrunkEnable(pgwCh->nDstGroup,pgwCh->nRemoteId,TRUE);
			int nSetRslt = -1;
			if (pgwCh->bCallTest || pgwCh->nCallRoleChange == 1)
			{
				NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
				break;
			}
			//各个通道按照自己的通道类型来回复
			if (pgwCh->nChType == CTI_SS1_CH
				|| pgwCh->nChType == CTI_ISDN_USER_CH || pgwCh->nChType == CTI_ISDN_NET_CH
				)
			{
				if (pgwCh->nChType == CTI_SS1_CH)
				{
					nSetRslt = CtiSetKB(pgwCh->nCh, g_globalrule.nSs1MfcKB);
				}
				else
					nSetRslt = CtiSetKB(pgwCh->nCh, 1);
			}
			else if(pgwCh->nChType == CTI_TUP_CH || pgwCh->nChType == CTI_ISUP_CH)
				nSetRslt = CtiSetKB(pgwCh->nCh,1);//是7还是1？是1计费
			else
				nSetRslt = CtiSetKB(pgwCh->nCh,1);
			
			if(pgwCh->nChType == CTI_ISUP_CH)//ISUP通道ssmSetKB返回1成功
			{
				if(nSetRslt == 1)
				{
					NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
				}
				else
				{
					pgwCh->nFinRsn = FIN_RSN_SETKB_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}
			else
			{
				if(nSetRslt == 0)
				{
					NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
				}
				else
				{
					pgwCh->nFinRsn = FIN_RSN_SETKB_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}

		}

	SYSTEMTIME st;
	GetLocalTime(&st);
	sprintf(pgwCh->RingTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
			st.wYear,
			st.wMonth,
			st.wDay,
			st.wHour,
			st.wMinute,
			st.wSecond,
			st.wMilliseconds);

		break;

	case GWS_IN_WAIT_OUT_CONNECT: 
		{
			//++start++ add by fangbo for DS-65799, 数字网关180后183消息 需要停止回铃音功能 2018-12-04
			if (g_globalrule.bSmgPstn2IpRecv180to183StopTone)
			{
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
				if (pgwBindCh != NULL)
				{
					CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwBindCh->nCh, &pgwBindCh->nRec18xCode);
					if (pgwBindCh->nRec18xCode == 180 && !pgwCh->bPlayRingBackStart)
					{//振铃状态持续中
						CtiSendTone(pgwCh->nCh, 2);
						pgwCh->bPlayRingBackStart = true;
					}
					else if (pgwBindCh->nRec18xCode == 183 && pgwCh->bPlayRingBackStart)
					{//如果是183 并且回铃音在播放中则需要停止回铃音
						CtiStopSendTone(pgwCh->nCh);   //停止数字侧回铃音
						pgwCh->bPlayRingBackStart = false;
					}
				}
			}			
			//++end++ add by fangbo for DS-65799, 数字网关180后183消息 需要停止回铃音功能 2018-12-04
			if(g_emParam.nEnableFunctionCode[pgwCh->nCh-MAX_IP_CH])
				CheckFunctionCode(pgwCh);
		}
		break;	//呼出端振铃，需要通知呼入端发送振铃消息
	case GWS_IN_SEND_PICKUP:	//呼入端需要发送摘机消息
		//各个通道按照自己的通道类型来回复
		//如果之前还没来得及回复振铃消息，则这里先回复
		if(CtiGetChState(pgwCh->nCh) == CTI_CALL_PENDING)
		{
			if(CtiGetPendingReason(pgwCh->nCh) == CTI_PEND_WaitBckStpMsg)
			{
				{
					int nSetRslt = -1;
					if(pgwCh->nChType == CTI_SS1_CH
						|| pgwCh->nChType == CTI_ISDN_USER_CH || pgwCh->nChType == CTI_ISDN_NET_CH
						)
					{
						if(pgwCh->nChType == CTI_SS1_CH)
							nSetRslt = CtiSetKB(pgwCh->nCh, g_globalrule.nSs1MfcKB);
						else
						{
							nSetRslt = CtiSetKB(pgwCh->nCh,1);
							usleep(1000*100);  //add by fangbo for DS-58118, 延迟100ms, 2017-11-22
						}
					}
					else if(pgwCh->nChType == CTI_TUP_CH || pgwCh->nChType == CTI_ISUP_CH)
						nSetRslt = CtiSetKB(pgwCh->nCh,1);//是7还是1？是1计费
					else
						nSetRslt = CtiSetKB(pgwCh->nCh,1);
					if(nSetRslt == -1)
					{
						pgwCh->nFinRsn = FIN_RSN_SETKB_FAILED;
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						break;
					}
				}
			}

		}

		// +++Start+++ modified by ykf for DS-57785 收到180或者183的情况，由字段决定是否发生回铃音。
		if(!g_globalrule.bIPSideRingBackAdapEnable)
		{
			CtiStopSendTone(pgwCh->nCh);
			pgwCh->nRcv183Msg = 0;
		}
		else
		{
			if (CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwCh->nBindCh, NULL) == 1)
			{//等于 0 肯定是没在放音， 因为如果是0在IPChStateChange中已经停止放音了
				CtiStopSendTone(pgwCh->nCh);
			}
		}
		//++end+++ modified by ykf for DS-57785

		//不是回铃状态时不能摘机
		if(CtiGetChState(pgwCh->nCh) != CTI_CALL_RINGING)
		{
			NextStat(__LINE__, pgwCh, GWS_IN_WAIT_SEND_PICKUP);
			break;
		}

		if (CtiPickup(pgwCh->nCh) < 0)
		{
			if (pgwCh->nChType == CTI_SS1_CH)
			{ 
			   //SS1摘机失败可能由于对端IP电话摘机太快导致驱动反应不过来，做下延时让驱动把状态改好，在摘机
				sleep(1);
				if (CtiPickup(pgwCh->nCh) < 0)
				{//如果在失败就GG
					pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					break;
				}
			}
			else
			{
				pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
				NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				break;
			}
		}

		
		if(g_RadiusConfig.nEnableRadius && g_RadiusConfig.nPstn2IP && g_RadiusConfig.nStartCall)
		{
			nPcm = GetPcmByCh(pgwCh->nCh);
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
#ifdef MARVELL_LINUX
			ulAddr = htonl(inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr));
#else
			ulAddr = inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr);
#endif
			if(strlen(pgwCh->szCallerId) > 0)
				strcpy(szCallerID,pgwCh->szCallerId);
			else
				strcpy(szCallerID,"unknown");
			GetAreaCode(szCallerID,szAreaCode);
			nPstnProvider = InForbiddenCustomer(szCallerID, NULL);//0：未知 1：电信 2：移动 3：联通
			struct tm* newptm;
			char sztmp[4096]={0};
			newptm = localtime(&pgwCh->StartTime.tv_sec);
			snprintf(sztmp,sizeof(sztmp)-1,"%04d-%02d-%02d %02d:%02d:%02d:%03d",
				newptm->tm_year + 1900,
				newptm->tm_mon + 1,
				newptm->tm_mday,
				newptm->tm_hour,
				newptm->tm_min,
				newptm->tm_sec,
				pgwCh->StartTime.tv_usec / 1000);
			sprintf(szcmd, "/usr/local/radius/sbin/radauth -T '%s' -r %s -d %s -a %s -g %d -P %d -i 0x%x -s '%s' -D %s start %s &", sztmp, szCallerID, pgwCh->szCalledId,szAreaCode,nPstnProvider,nPcm, ulAddr, pgwCh->szCall_ID, INBOUND, "smg");
			system(szcmd);
		}
		pgwCh->bTalked = TRUE;
		pgwCh->dwTalkingTime = 0;
		pgwCh->dwCallStartTime = GetRunCount();
		if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			pgwBindCh->bTalked = TRUE;
		NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);
		
		//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
		if (g_bEnableCDR && !g_bCDRMode)
		{
			BOOL bNeedInsert = FALSE;
			PCDRINFO pCdrInfo = NULL;
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				if (pCdrInfo->nState != 2)
				{
					pCdrInfo = (PCDRINFO)iter->second;
				}
				else
				{
					pCdrInfo = new CDRINFO;
					bNeedInsert = TRUE;
				}
			}
			else
			{
				pCdrInfo = new CDRINFO;
				bNeedInsert = TRUE;
			}
			memset(pCdrInfo, 0, sizeof(PCDRINFO));

			SYSTEMTIME st;
			GetLocalTime(&st);
			sprintf(pCdrInfo->szStartTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
				st.wYear,
				st.wMonth,
				st.wDay,
				st.wHour,
				st.wMinute,
				st.wSecond,
				st.wMilliseconds);

			strncpy(pCdrInfo->szCallingNum, pgwCh->szCallerId, 31);
			strncpy(pCdrInfo->szDialedNum, pgwCh->szCalledId, 31);
			strcpy(pCdrInfo->szIncomingCallleg, "ZAP/444");
			strcpy(pCdrInfo->szOutgoingCallleg, "SIP/1000");
			strcpy(pCdrInfo->szDnis, "1234");
			strcpy(pCdrInfo->szQuene, " ");			
			strcpy(pCdrInfo->szCallDir,"PSTN->IP");
			if (bNeedInsert)
			{
				g_cdrInfo.insert(pair<int, PCDRINFO>(pgwCh->nCh, pCdrInfo));
			}
		}
		//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21

		GetLocalTime(&st);//客户需要应答时间
		sprintf(pgwCh->PickupTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
				st.wYear,
				st.wMonth,
				st.wDay,
				st.wHour,
				st.wMinute,
				st.wSecond,
				st.wMilliseconds);

		break;
	case GWS_IN_WAIT_SEND_PICKUP:
		if(CtiGetChState(pgwCh->nCh) != CTI_CALL_RINGING)
		{
			if(pgwCh->dwStateLastTime > 500*1000)
			{
				pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
				NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
				break;
			}
		}
		else
		{
			if (CtiPickup(pgwCh->nCh) < 0)
			{
				if (pgwCh->nChType == CTI_SS1_CH)
				{ 
				   //SS1摘机失败可能由于对端IP电话摘机太快导致驱动反应不过来，做下延时让驱动把状态改好，在摘机
					sleep(1);
					if (CtiPickup(pgwCh->nCh) < 0)
					{//如果在失败就GG
						pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
						NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
						break;
					}
				}
				else
				{
					pgwCh->nFinRsn = FIN_RSN_CALLER_CANCELED;
					NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
					break;
				}
			}

			
			if(g_RadiusConfig.nEnableRadius && g_RadiusConfig.nPstn2IP && g_RadiusConfig.nStartCall)
			{
				nPcm = GetPcmByCh(pgwCh->nCh);
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
#ifdef MARVELL_LINUX
				ulAddr = htonl(inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr));
#else
				ulAddr = inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr);
#endif
				if(strlen(pgwCh->szCallerId) > 0)
					strcpy(szCallerID,pgwCh->szCallerId);
				else
					strcpy(szCallerID,"unknown");
				GetAreaCode(szCallerID,szAreaCode);
				nPstnProvider = InForbiddenCustomer(szCallerID, NULL);//0：未知 1：电信 2：移动 3：联通
				struct tm* newptm;
				char sztmp[4096]={0};
				newptm = localtime(&pgwCh->StartTime.tv_sec);
				snprintf(sztmp,sizeof(sztmp)-1,"%04d-%02d-%02d %02d:%02d:%02d:%03d",
					newptm->tm_year + 1900,
					newptm->tm_mon + 1,
					newptm->tm_mday,
					newptm->tm_hour,
					newptm->tm_min,
					newptm->tm_sec,
					pgwCh->StartTime.tv_usec / 1000);
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -T '%s' -r %s -d %s -a %s -g %d -P %d -i 0x%x -s '%s' -D %s start %s &", sztmp, szCallerID, pgwCh->szCalledId,szAreaCode,nPstnProvider,nPcm, ulAddr, pgwCh->szCall_ID, INBOUND, "smg");
				system(szcmd);
			}
			pgwCh->bTalked = TRUE;
			pgwCh->dwTalkingTime = 0;
			pgwCh->dwCallStartTime = GetRunCount();
			if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
				pgwBindCh->bTalked = TRUE;
			NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);
			
			//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
			if (g_bEnableCDR && !g_bCDRMode)
			{
				BOOL bNeedInsert = FALSE;
				PCDRINFO pCdrInfo = NULL;
				iter2 = g_cdrInfo.find(pgwCh->nCh);
				if (iter2 != g_cdrInfo.end())
				{
					pCdrInfo = (PCDRINFO)iter2->second;
					if (pCdrInfo->nState != 2)
					{
						pCdrInfo = (PCDRINFO)iter->second;
					}
					else
					{
						pCdrInfo = new CDRINFO;
						bNeedInsert = TRUE;
					}
				}
				else
				{
					pCdrInfo = new CDRINFO;
					bNeedInsert = TRUE;
				}
				memset(pCdrInfo, 0, sizeof(PCDRINFO));

				SYSTEMTIME st;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szStartTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond,
					st.wMilliseconds);

				strncpy(pCdrInfo->szCallingNum, pgwCh->szCallerId, 31);
				strncpy(pCdrInfo->szDialedNum, pgwCh->szCalledId, 31);
				strcpy(pCdrInfo->szIncomingCallleg, "ZAP/444");
				strcpy(pCdrInfo->szOutgoingCallleg, "SIP/1000");
				strcpy(pCdrInfo->szDnis, "1234");
				strcpy(pCdrInfo->szQuene, " ");
				strcpy(pCdrInfo->szCallDir,"PSTN->IP");
				if (bNeedInsert)
				{
					g_cdrInfo.insert(pair<int, PCDRINFO>(pgwCh->nCh, pCdrInfo));
				}
			}
			//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21
			GetLocalTime(&st);//客户需要应答时间
			sprintf(pgwCh->PickupTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond,
					st.wMilliseconds);
		}
		break;
	case GWS_IN_CONNECTED:
		if (g_RadiusConfig.nEnableRadius && g_RadiusConfig.nPstn2IP)
		{
			if ((pgwCh->dwTalkingTime / (CTI_TIME_PERIOD_S*PROCESS_COUNT)) % ((g_RadiusConfig.nAlive*1000)/(CTI_TIME_PERIOD_S*PROCESS_COUNT)) == 0 && pgwCh->dwTalkingTime > 0)
			{
				pgwBindCh = GetGwCh(pgwCh->nBindCh);
#ifdef MARVELL_LINUX
				ulAddr = htonl(inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr));
#else
				ulAddr = inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr);
#endif
				nPcm = GetPcmByCh(pgwCh->nCh);
				if(strlen(pgwCh->szCallerId) > 0)
					strcpy(szCallerID,pgwCh->szCallerId);
				else
					strcpy(szCallerID,"unknown");
				dwCurrentTime = GetRunCount();
				dwTime = (dwCurrentTime - pgwCh->dwCallStartTime)/1000;
				if((dwCurrentTime - pgwCh->dwCallStartTime)%1000 > 0)
					dwTime++;
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x -s '%s' -t %d -D %s alive %s &", szCallerID, pgwCh->szCalledId, nPcm, ulAddr, pgwCh->szCall_ID, dwTime, INBOUND, "smg");
				system(szcmd);
			}
		}
		//check function code
		if(strlen(pgwCh->szFunctionCode) > 0 && g_emParam.nEnableFunctionCode[pgwCh->nCh-MAX_IP_CH])
		{
			memset(&dial_match_msg, 0, sizeof(struct matching_message));
			nDialRslt = CheckDialDigit(	pgwCh,
										pgwCh->szFunctionCode,
										0,
										szMatchDial,
										&dial_match_msg
										);
			if(nDialRslt > 1)
			{
				if(dial_match_msg.index == FUNCTION_CODE_HANGUP)
				{
					LogWrite(LOG_INFO, "ch %d receive function code: hangup",pgwCh->nCh);
					pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}
		}
		//check max ptt duration
		if(pgwCh->bSetPTT && g_emParam.nType[pgwCh->nCh-MAX_IP_CH] == 2
			&& pgwCh->dwStateLastTime - pgwCh->dwSetPttTime > g_emParam.nMaxPttDuration[pgwCh->nCh-MAX_IP_CH]*1000)
		{
			LogWrite(LOG_INFO, "ch %d reach max ptt duration",pgwCh->nCh);
			CtiSetPTT(pgwCh->nCh, 0);
			pgwCh->bSetPTT = FALSE;
		}
		break;	//通道进入通话中，此时呼入端不用干任何事
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)//如果是呼叫等待状态，则与之关联的通道不需要理它
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
			{
				//如果呼出端此时处在外呼或等待振铃的状态，则认为relcall(主叫取消)
				if((pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
					|| pgwBindCh->nState == GWS_OUT_WAIT_CALL_RESULT) 
					&& pgwCh->nFinRsn != FIN_RSN_NO_ANSWER_TRANSFER
					)
				{
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RelCall,pgwCh->nCh);
				}				
				else if(pgwBindCh->nState == GWS_OUT_CONNECTED
					|| pgwCh->nPreState == GWS_IN_CONNECTED
					)
				{//数字卡在通话中的pending，这个不用处理
					//即使是在通话中的线路异常导致的pending，这里也没法再统计了
					//因为此时在IP端已经统计为success了

				}
				else
				{
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
				}
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
			else
			{
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
			}
		}

		//挂起原因
		SetSIPHangupRzn(pgwCh);
		SetSS1HangupRzn(pgwCh);
		SetISDNHangupRzn(pgwCh);
		SetISUPHangupRzn(pgwCh);
		gettimeofday(&pgwCh->EndTime, NULL);
		if(g_nIsSetCallCtl > 0)
		{
			if(strlen(pgwCh->BeginTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->BeginTime) > 0)
				{
					strcpy(pgwCh->BeginTime,pgwBindCh->BeginTime);
				}
			}
			if(strlen(pgwCh->RingTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->RingTime) > 0)
				{
					strcpy(pgwCh->RingTime,pgwBindCh->RingTime);
				}
				else
				{
					strcpy(pgwCh->RingTime,"0000-00-00 00:00:00:000");
				}
			}
			if(strlen(pgwCh->PickupTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->PickupTime) > 0)
				{
					strcpy(pgwCh->PickupTime,pgwBindCh->PickupTime);
				}
				else
				{
					strcpy(pgwCh->PickupTime,"0000-00-00 00:00:00:000");
				}
			}
		}

		if(!pgwCh->bCallTest)
		{
			RecordCallInfo(pgwCh);
		}
		if(g_nIsSetCallCtl > 0)
		{
			tidyCDRbuf(pgwCh);
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
		pgwBindCh = GetGwCh(pgwCh->nBindCh);
		if(pgwBindCh !=NULL)
		{
			if (pgwBindCh->bHaveSipCallOutResource) //绑定通道之前占用过一个SIP外呼资源？
			{
				if ((iter = g_mpSipResource.find(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr)) != g_mpSipResource.end())
				{
					pTmp = (PSIPRESOURCE)iter->second;
					if (pTmp)
					{
						if (pTmp->nSipOutResource > 0)
						{
							pTmp->nSipOutResource--;
						}
					}
				}
				pgwBindCh->bHaveSipCallOutResource = FALSE;
			}
		}
		if(g_RadiusConfig.nEnableRadius && g_RadiusConfig.nPstn2IP
			&& (pgwCh->bTalked || (!pgwCh->bTalked && g_RadiusConfig.nFailedCall)))
		{
			dwCurrentTime = GetRunCount();
			dwTime = (dwCurrentTime - pgwCh->dwCallStartTime)/1000;
			if((dwCurrentTime - pgwCh->dwCallStartTime)%1000 > 0)
				dwTime++;
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh != NULL)
			{
#ifdef MARVELL_LINUX
				ulAddr = htonl(inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr));
#else
				ulAddr = inet_addr(g_sip4Call[pgwBindCh->nRemoteId].szRemoteAddr);
#endif
			}
			else
			{
#ifdef MARVELL_LINUX
				ulAddr = htonl(inet_addr("0.0.0.0"));
#else
				ulAddr = inet_addr("0.0.0.0");
#endif
			}
			nPcm = GetPcmByCh(pgwCh->nCh);
			if(strlen(pgwCh->szCallerId) > 0)
				strcpy(szCallerID,pgwCh->szCallerId);
			else
				strcpy(szCallerID,"unknown");
			if(!pgwCh->bTalked && g_RadiusConfig.nFailedCall)
			{//需要先发start
				dwTime = 0;
				GetAreaCode(szCallerID,szAreaCode);
				//+++START+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
				nPstnProvider = InForbiddenCustomer(szCallerID, NULL);//0：未知 1：电信 2：移动 3：联通
				//+++END+++added by ym for DS-42493 客户对网关计费系统的需求 2015/12/28
				struct tm* newptm;
				char sztmp[4096]={0};
				newptm = localtime(&pgwCh->StartTime.tv_sec);
				snprintf(sztmp,sizeof(sztmp)-1,"%04d-%02d-%02d %02d:%02d:%02d:%03d",
					newptm->tm_year + 1900,
					newptm->tm_mon + 1,
					newptm->tm_mday,
					newptm->tm_hour,
					newptm->tm_min,
					newptm->tm_sec,
					pgwCh->StartTime.tv_usec / 1000);
				sprintf(szcmd, "/usr/local/radius/sbin/radauth -T '%s' -r %s -d %s -a %s -g %d -P %d -i 0x%x -s '%s' -D %s start %s &", sztmp, szCallerID, pgwCh->szCalledId, szAreaCode, nPstnProvider, nPcm, ulAddr, pgwCh->szCall_ID, INBOUND, "smg");
				system(szcmd);
			}
			sprintf(szcmd, "/usr/local/radius/sbin/radauth -r %s -d %s -P %d -i 0x%x -s '%s' -t %d -f %d -D %s stop %s &", szCallerID, pgwCh->szCalledId, nPcm, ulAddr, pgwCh->szCall_ID, dwTime,pgwCh->nFinalRsn, INBOUND, "smg");
			system(szcmd);
		}
		pgwCh->dwCallStartTime = 0;
		pgwCh->dwTalkingTime = 0;
		pgwCh->bTalked = FALSE;

		/*++start++ add by fangbo for OS-12416, 2018-07-25 PSTN->IP呼叫方向 自定义回铃音 */
		if (g_globalrule.bPstnToIpCustomRingBack && pgwCh->bPlayRingBackStart)
		{
			if (!CtiStopPlay(pgwCh->nCh))
				pgwCh->bPlayRingBackStart = false;
		}
		/*++end++ add by fangbo for OS-12416, 2018-07-25 */

		// +++Start+++ modified by ykf for DS-57785 收到180或者183的情况，由字段决定是否发生回铃音。
		if(!g_globalrule.bIPSideRingBackAdapEnable)
		{
			CtiStopSendTone(pgwCh->nCh);
			pgwCh->nRcv183Msg = 0;
		}
		else
		{
			if (CtiSipMsgIpSideIfSendToneByFieldPEarlyMedia(pgwCh->nBindCh, NULL) == 1)
			{
				CtiStopSendTone(pgwCh->nCh);
			}
		}
		//++end+++ modified by ykf for DS-57785

		//++start++ add by fangbo for DS-65799, 2018-12-04
		if (g_globalrule.bSmgPstn2IpRecv180to183StopTone && pgwCh->bPlayRingBackStart)
		{
			CtiStopSendTone(pgwCh->nCh);
			pgwCh->bPlayRingBackStart = false;
		}
		//++end++ add by fangbo for DS-65799, 2018-12-04

		if (pgwCh->nBindCh != -1)
		{		
			CtiStopTalkWith(pgwCh->nCh,pgwCh->nBindCh);
			pgwCh->nBindCh = -1;
		}
		pgwCh->nCallDir = -1;
		pgwCh->nFinalRsn = CNT_NorStit;
		g_nCurUsedDGTCh--;
		pgwCh->nDstGroup = -1;
		pgwCh->nRemoteId = -1;
		pgwCh->nPrePhoNumLen = 0;
		pgwCh->nInSIPTrunkIndex = -1;
		pgwCh->nCallRoleChange = 0;

		if (g_globalrule.nPlayMusicToE1Enable == 1)
		{
			if (pgwCh->bPlay_start)
				pgwCh->bPlay_start = false;
		}
		
		ClearMatchStat(pgwCh->nCh);
		pgwCh->nDialCheckIndex = 0;
		pgwCh->nFinishRcvNum=FALSE;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		memset(pgwCh->szCall_ID, 0, sizeof(pgwCh->szCall_ID));
		memset(pgwCh->szUsertoUserInfo,0,sizeof(pgwCh->szUsertoUserInfo));
		memset(&pgwCh->StartTime,0,sizeof(struct timeval));
		memset(pgwCh->PickupTime,0,sizeof(pgwCh->PickupTime));
		memset(pgwCh->RingTime,0,sizeof(pgwCh->RingTime));
		memset(pgwCh->BeginTime,0,sizeof(pgwCh->BeginTime));
		memset(&pgwCh->EndTime,0,sizeof(struct timeval));	
		memset(pgwCh->postRes,0,sizeof(pgwCh->postRes));
		pgwCh->nIsLoadCallCtl = 0;
		memset(&pgwCh->stShStartTime,0,sizeof(struct timeval));
		memset(&pgwCh->stShEndTime,0,sizeof(struct timeval));
		memset(pgwCh->szOriginalCallerID,0,sizeof(pgwCh->szOriginalCallerID));
		memset(pgwCh->szOriginalCalledID,0,sizeof(pgwCh->szOriginalCalledID));
		memset(pgwCh->szCallerID,0,sizeof(pgwCh->szCallerID));
		memset(pgwCh->szCalledID,0,sizeof(pgwCh->szCalledID));
		memset(pgwCh->szFunctionCode,0,sizeof(pgwCh->szFunctionCode));
		CtiSetHangupRzn(pgwCh->nCh, pgwCh->nHangupRzn, pgwCh->nShaihaoResult);
		if (!pgwCh->bNoHangupInClear) 	//已经空闲了，不需要再挂机。
		{
			CtiHangup(pgwCh->nCh);
		}
		CtiSetPTT(pgwCh->nCh, 0);
		pgwCh->nHangupRzn = 0;
		pgwCh->nPendingReason = -1;
		pgwCh->nAutoDialFailureReason = -1;
		pgwCh->nReleaseReason = -1;
		pgwCh->nPrePhoNumLen = 0;
		pgwCh->nFinishRcvNum = 0;
		pgwCh->nBlkFinInfo = 0;
		pgwCh->bSetPTT = FALSE;
		pgwCh->dwSetPttTime = 0;

		//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
		if (g_bEnableCDR && !g_bCDRMode)
		{
			PCDRINFO pCdrInfo = NULL;
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				SYSTEMTIME st;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szEndTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond,
					st.wMilliseconds);
				char tmp[256] = { 0 };
#if !defined(SBC_500)
				if(hasHangupDir > 0 && addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(hasHangupDir > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir,pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir,pCdrInfo->szHangupReason);
				}
#else
				if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene,pCdrInfo->szHangupReason);
				}
#endif
				delete pCdrInfo;
				g_cdrInfo.erase(iter2);

#ifdef SMG3064_MO
				struct sockaddr_in addr;
				char tmpCdr[1024] ={0};
				memset(&addr, 0, sizeof(addr));
				addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
				addr.sin_port = htons(g_nLocalPort); //服务端口
				addr.sin_family = AF_INET;
				snprintf(tmpCdr, sizeof(tmpCdr), "%s:%s",CDRFLG,tmp);
				sendto(g_skCtrl, tmpCdr, strlen(tmpCdr)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
				string tmpCdr = tmp;
				g_cdrbuf.push_back(tmpCdr);
#endif


			}
		}

		pgwCh->bsTone = false;
		pgwCh->beTone = false;
		//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21

		NextStat(__LINE__,pgwCh,GWS_WAIT_TO_IDLE);
		CtiSetPTT(pgwCh->nCh, 1);
		CtiSendTone(pgwCh->nCh, 3);
		//NextStat(__LINE__,pgwCh,GWS_IDLE);	//EM通道直接进入idle
		break;
	
	case GWS_IN_WAIT_HTTPPOST_SERVER:
	{//客户业务系统要控制呼叫，added by zhahaobing for DS-57810

		pgwCh->nIsLoadCallCtl = 1;
		if(!strncasecmp(pgwCh->postRes,"yes",3))
		{
			NextStat(__LINE__, pgwCh, GWS_IN_CALL_IN);
			break;
		}
		else if(!strncasecmp(pgwCh->postRes,"no",2))
		{
			NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
			break;
		}
		else
		{
			NextStat(__LINE__, pgwCh, GWS_IN_WAIT_HTTPPOST_SERVER);
			break;
		}
	}

	default:
		break;
	}
	
}

//数字呼入测试
void DGTHandleCallInTest(int nIndex,char* pCallerId,char* pCalledId,char *pOriCalledId)
{
	PGWCH pgwCh = NULL;
	PGWCH pgwBindCh = NULL;
	bool bDstIsGroup = FALSE;
	int nDstGroup;
	int nDstPort;
	int PortsNum;
	char szRemoteAddr[128];
	int nRemotePort;
	int nSrcGroup;
	bool bSrcIsGroup;
	int nLineType = LINE_TYPE_TDM;
	char szTmpCallerId[256];
	char szTmpCalledId[256];
	int nRouteRslt = -1;
	char szMatchDial[256] = {0};
	int nFirstRule;
	int nDialRslt = 0;
	int nCh = -1;
	char szInfo[256] = {0};
	map<string,PSIPRESOURCE>::iterator iter;
	PSIPRESOURCE pTmp = NULL;
	struct matching_message dial_match_msg;
	memset(&dial_match_msg, 0, sizeof(struct matching_message));

	//+++START+++added by gb for  DS-40207 呼叫测试
	nCh = FindPSTNChFromGroup(nIndex);
	if(nCh == -1)
	{
		PTRUNKGROUP ppcmGroup = &g_pcmGroup[nIndex];
		PPCMTRUNK pPcmTrunk = (PPCMTRUNK)o_list_get(&ppcmGroup->InnerTrunk,0);
		if (pPcmTrunk)
		{
			nCh = g_pcmInfo[pPcmTrunk->nPcmIndex].nStartCh;
		}
		else
		{
			WriteCallTestInfo("Can't find pcm trunk from group, call test is over!\n---------------------------------------------------\n");
			return;
		}
		if(nCh == -1)
		{
			WriteCallTestInfo("Can't find pstn ch from group, call test is over!\n---------------------------------------------------\n");
			return;
		}
	}
	//+++END+++added by gb for  DS-40207 呼叫测试
	sprintf(szInfo,"Find pstn ch %d from group",nCh);
	WriteCallTestInfo(szInfo);
	pgwCh = GetGwCh(nCh);
	pgwCh->bCallTest = TRUE;

	//获取主叫号码
	strcpy(pgwCh->szCallerId,pCallerId);
			
	//获取被叫号码	
	strcpy(pgwCh->szCalledId,pCalledId);

	//获取原被叫号码
	memset(pgwCh->szOriCalledID,0,sizeof(pgwCh->szOriCalledID));
	strcpy(pgwCh->szOriCalledID,pOriCalledId);
	
	nSrcGroup = pgwCh->nGroupIndex;
	bSrcIsGroup = true;
	nFirstRule = g_globalrule.nTelToIPFirstRule;
	pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
	pgwCh->nDialCheckIndex = 0;			
	//收号规则过滤		
	if((nDialRslt = CheckDialDigit(	pgwCh,
									pgwCh->szCalledId,
									pgwCh->nDialTime,
									szMatchDial,
									&dial_match_msg
									)) <= 0) 
	{
		pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;
		CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
		NextCallDir(__LINE__,pgwCh,CALL_IN);
		NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
		WriteCallTestInfo("CheckDialDigit failed, call test is over!\n---------------------------------------------------\n");		
		pgwCh->bCallTest = FALSE;
		return;
	}
	
	WriteCallTestInfo("CheckDialDigit successed.");
	//目前只考虑IP卡进来的，只有匹配或不匹配的情况，没其他的

	//路由规则与号码变换规则，按配置顺序执行
	if(nFirstRule == ROUTE_FIRST)
	{
		strcpy(szTmpCallerId,pgwCh->szCallerId);
		strcpy(szTmpCalledId,pgwCh->szCalledId);
	}
	else
	{
		TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
									pgwCh->szCallerId,pgwCh->szCalledId,"",
									szTmpCallerId,DIR_CALLER,nLineType,FALSE);
		TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
									pgwCh->szCallerId,pgwCh->szCalledId,"",
									szTmpCalledId,DIR_CALLEE,nLineType,FALSE);
		sprintf(szInfo,"TranselatePhoneNo, CallerId: %s-->%s, CalledId: %s-->%s",pgwCh->szCallerId,szTmpCallerId,pgwCh->szCalledId,szTmpCalledId);
		WriteCallTestInfo(szInfo);
	}
	if((nRouteRslt = RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,"",
						&nDstGroup,&bDstIsGroup,nLineType,NULL
						)) == -1)
	{//路由失败

	//数字通道没有直接对应关系
	//所有的对应全靠路由表实现
		pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
		{
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
		}
		NextCallDir(__LINE__,pgwCh,CALL_IN);
		NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
		WriteCallTestInfo("Route failed, call test is over!\n---------------------------------------------------\n");
		pgwCh->bCallTest = FALSE;
		return;
					
	}
	sprintf(szInfo,"Route successed,the IP DstGroup is %d,",nDstGroup);
	WriteCallTestInfo(szInfo);
	//数字网关，IP/数字
	{
		int nCallOutCh;
		int nTrunkIndex = FindSIPTrunkFromGroup(nDstGroup);
		if(nTrunkIndex < 0)
		{
			pgwCh->nFinRsn = FIN_RSN_SIPTRUNK_NORESOURCE;
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
			NextCallDir(__LINE__,pgwCh,CALL_IN);
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			WriteCallTestInfo("Can't find sip trunk form group, call test is over!\n---------------------------------------------------\n");			
			pgwCh->bCallTest = FALSE;
			return;
		}
		sprintf(szInfo,"Find sip trunk %d from group.",nTrunkIndex);
		WriteCallTestInfo(szInfo);
		if((nCallOutCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
		{
			pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
			CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
			NextCallDir(__LINE__,pgwCh,CALL_IN);
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			WriteCallTestInfo("Can't search idle IP callout ch, call test is over!\n---------------------------------------------------\n");
			pgwCh->bCallTest = FALSE;
			return;	
		}
		sprintf(szInfo,"Search idle IP callout ch %d.",nCallOutCh);
		WriteCallTestInfo(szInfo);
		pgwBindCh = GetGwCh(nCallOutCh);

		if (IsIpv6(g_sip4Call[nTrunkIndex].szRemoteAddr))
			sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"[%s]:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);		
		else
			sprintf(g_sipAddrInfo[pgwBindCh->nCh].szRemoteAddr,"%s:%d",g_sip4Call[nTrunkIndex].szRemoteAddr,g_sip4Call[nTrunkIndex].nRemotePort);		
								
		pgwBindCh->nRemoteId = nTrunkIndex;
		pgwCh->nDstGroup = nDstGroup;
		pgwCh->nRemoteId = nTrunkIndex;
	}
				
	pgwCh->nBindCh = pgwBindCh->nCh;
	pgwBindCh->nBindCh = pgwCh->nCh;
	CtiSetIPOctId(pgwCh->nBindCh , pgwCh->nCh);
	pgwBindCh->bCallTest = TRUE;

	NextCallDir(__LINE__,pgwBindCh,CALL_OUT);		
	NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
}

//数字通道呼出测试
void DGTHandleCallOutTest(int nIndex,int count,int nTs,int nGenericNumber,char* pCallerId,char* pCalledId,char *pOriCalledId,char *pGenericNumber, char *pGenericParam)
{
	DWORD dwChRange = 0;
	PGWCH pgwCh = NULL;
	PGWCH pgwBindCh = NULL;
	int nLineType = LINE_TYPE_TDM;
	char szTmpCallerId[256];
	char szTmpCalledId[256];
	int nCh = -1;
	int nIdleCh = -1;
	char szInfo[256] = {0};


	if((nCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
	{
		WriteCallTestInfo("Can't find idle ip ch, call test is over!\n---------------------------------------------------\n");
		char szRemoterInfo[256] = {0};
		return;	
	}
	sprintf(szInfo,"Find idle ip ch %d.",nCh);
	WriteCallTestInfo(szInfo);
	pgwCh = GetGwCh(nCh);
	pgwCh->bCallTest = TRUE;

	gettimeofday(&pgwCh->StartTime, NULL);
	
	//获取主叫号码
	strcpy(pgwCh->szCallerId,pCallerId);

	//获取被叫号码			
	strcpy(pgwCh->szCalledId,pCalledId);

	//获取原被叫号码
	memset(pgwCh->szOriCalledID,0,sizeof(pgwCh->szOriCalledID));
	strcpy(pgwCh->szOriCalledID,pOriCalledId);

	nLineType = LINE_TYPE_IP;

	if(g_nGatewayType == GATEWAY_TYPE_DIGIT)
	{//数字网关，IP
		int nCallOutCh;
		nCallOutCh = CtiPcmTsToCh(nIndex,nTs);   //modify by fangbo for DS-45851, 2016-05-06
		if (nCallOutCh == -1)
		{
#ifdef SMG3064_MO
			sprintf(szInfo,"CtiPcmTsToCh(%d,%d) fail,Can't find PSTN callout ch, call test is over!\n---------------------------------------------------\n",nIndex+count*16,nTs);
#else
			sprintf(szInfo,"CtiPcmTsToCh(%d,%d) fail,Can't find PSTN callout ch, call test is over!\n---------------------------------------------------\n",nIndex,nTs);
#endif
			WriteCallTestInfo(szInfo);
			pgwCh->bCallTest = FALSE;
			return;
		}

		dwChRange = nCallOutCh;
		dwChRange = dwChRange << 16;
		dwChRange |= nCallOutCh;
		nIdleCh = CtiSearchIdleCallOutCh(0x2000,dwChRange);
		if (nIdleCh == -1)
		{
#ifdef SMG3064_MO
			sprintf(szInfo,"CtiSearchIdleCallOutCh(0x2000,%d) fail,Can't find PSTN idle ch from pcm:%d ts:%d, call test is over!\n---------------------------------------------------\n",dwChRange,nIndex+count*16,nTs);
#else
			sprintf(szInfo,"CtiSearchIdleCallOutCh(0x2000,%d) fail,Can't find PSTN idle ch from pcm:%d ts:%d, call test is over!\n---------------------------------------------------\n",dwChRange,nIndex,nTs);
#endif
			WriteCallTestInfo(szInfo);
			pgwCh->bCallTest = FALSE;
			return;
		}

#ifdef SMG3064_MO
		sprintf(szInfo,"Search idle PSTN callout ch %d from pcm:%d ts:%d.\n",nCallOutCh,nIndex+count*16,nTs);
#else
		sprintf(szInfo,"Search idle PSTN callout ch %d from pcm:%d ts:%d.\n",nCallOutCh,nIndex,nTs);
#endif
		WriteCallTestInfo(szInfo);

		pgwBindCh = GetGwCh(nIdleCh);


		NextCallDir(__LINE__,pgwCh,CALL_OUT);
		g_nCurUsedDGTCh++;	
		pgwCh->nBindCh = pgwBindCh->nCh;
		pgwBindCh->nBindCh = pgwCh->nCh;
		CtiSetIPOctId(pgwCh->nCh, pgwCh->nBindCh);
		pgwBindCh->bCallTest = TRUE;
		if(pgwBindCh->nChType == CTI_ISUP_CH)
		{
			/*++start++ add by fangbo for DS-53143, 2017-04-06*/
			if(nGenericNumber)
				CtiSetGenericNumberOriCalledForTest(pgwBindCh->nCh, pGenericNumber, pGenericParam);
			else
				CtiSetIsupParameter(pgwBindCh->nCh,0x01,0xc0,0,NULL);
			/*++end++ add by fangbo for DS-53143, 2017-04-06*/
		}
		NextCallDir(__LINE__,pgwBindCh,CALL_OUT);

	}
	NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
}

//数字通道测试DTMF 
void DGTHandleSendDt(int nIndex,int count,int nTs,char * szDt)
{
	char szInfo[256] = {0};

	int nCh = CtiPcmTsToCh(nIndex,nTs);    //modify by fangbo for DS-45851, 2016-05-06 old:nIndex-1
	if (nCh == -1)
	{
#ifdef SMG3064_MO
		sprintf(szInfo,"Can't find PSTN  ch from pcm:%d ts:%d, send dtmf is over!\n---------------------------------------------------\n",nIndex+count*16,nTs);
#else
		sprintf(szInfo,"Can't find PSTN  ch from pcm:%d ts:%d, send dtmf is over!\n---------------------------------------------------\n",nIndex,nTs);
#endif
		WriteCallTestInfo(szInfo);
	}
	if (-1 == CtiTxDtmf(nCh,szDt,-1))
	{
		sprintf(szInfo,"ch %d send dtmf(%s)  failed!",nCh,szDt);
		WriteCallTestInfo(szInfo);
		sprintf(szInfo,"CtiTxDtmf(chid=%04d,%s) failed with Synway CTI!ErrCode=%d,ErrMsg=%s",
				nCh,szDt,
				SsmGetLastErrCode(),
				SsmGetLastErrMsgA());
		WriteCallTestInfo(szInfo);
		WriteCallTestInfo("---------------------------------------------------\n");
		return;
	}
	sprintf(szInfo,"ch %d send dtmf(%s)  finish!",nCh,szDt);
	WriteCallTestInfo(szInfo);
	
}

//pstn外呼停止
void PstnOutStop(int nIndex,int nTs, int nCount)
{
	char szInfo[256] = {0};

	int nCh = CtiPcmTsToCh(nIndex,nTs);    //modify by fangbo for DS-45851, 2016-05-06 old:nIndex-1
	if (nCh == -1)
	{
#ifdef SMG3064_MO
		sprintf(szInfo,"Can't find PSTN  ch from pcm:%d ts:%d, send dtmf is over!\n---------------------------------------------------\n",nIndex+nCount*16,nTs);
#else
		sprintf(szInfo,"Can't find PSTN  ch from pcm:%d ts:%d, send dtmf is over!\n---------------------------------------------------\n",nIndex,nTs);
#endif 
		WriteCallTestInfo(szInfo);
	}
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
	if (g_ShaihaoConfig.nEnable==1)
	{
		int ts,pcm;
		int port = g_nLocalPort+4;
		PGLOBALCALLCOUNTSH_ITEM pCallCnt = NULL;
		char szShaihaoInfo[200]={0};
		struct sockaddr_in addr;
		PGWCH pgwBindCh = GetGwCh(pgwCh->nBindCh);
		NextStat(__LINE__,pgwCh,GWS_OUT_PAUSE_SHAIHAO);
		CtiChToPcmTs(nCh,&pcm,&ts);
		ts = ts*16 + pcm%16;
		addr.sin_addr.s_addr = inet_addr(g_globalrule.szShaihaoAddr);
		addr.sin_port = htons(port);
		addr.sin_family = AF_INET;
#ifdef SH_SUPPORT //ts也使用ip通道号！
		sprintf(szShaihaoInfo, "SREL%d:%d:%d", nCh, pgwCh->nBindCh, pgwCh->nBindCh);
#else
		sprintf(szShaihaoInfo,"SREL%d:%d:%d",nCh,ts,pgwCh->nBindCh);
#endif
		//数据以0结尾
		sendto(g_Cmdfd, szShaihaoInfo, strlen(szShaihaoInfo)+1,
			0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
		pCallCnt = &g_glbcallcnt.shInfo_cnt;
		pCallCnt->unStopNum ++;
#ifdef SH_SUPPORT	//需要停止RTP转发
		if(pgwBindCh != NULL)
		{
			LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
				pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0, __LINE__);
			SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 0, 0, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 0, 0, 0);
		}
#endif
	}
	NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
	sprintf(szInfo,"ch %d handup!",nCh);
	WriteCallTestInfo(szInfo); 
}

//数字处理呼出通道
void DGTHandleCallOutCh(PGWCH pgwCh)
{
	int ActiveSession;
	PGWCH pgwBindCh = NULL;
	map<string,PSIPRESOURCE>::iterator iter;
	map<int, PCDRINFO>::iterator iter2;
	PSIPRESOURCE pTmp = NULL;
	char szInfo[256] = {0};
	char szDiversionInfo[256] = {0};
	int nResult = 0;
	int nSet = 0;
	int nLength = 0;
	int nPcm = -1;
	//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SMG3064_SH) && !defined(SMG3064_MO) && !defined(SMG3064_FR)&& !defined(SBC60)
	int nCalledCnt = 0;
	map<string, int>::iterator nCalledLimitIter; 
#endif
	//+++end+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
	int nDirection = -1;
	int nDialRslt = 0;
	char szMatchDial[256] = {0};
	struct matching_message dial_match_msg;
	memset(&dial_match_msg, 0, sizeof(struct matching_message));
	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:	break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_OUT_WAIT_RADIUS_AUTH: break;
	case GWS_OUT_MAKE_CALL:	//呼出阶段，进行拨号
		if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
		{
			pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
			CalcCallCnt(__LINE__, LINE_TYPE_TDM, CNT_Unknown, pgwCh->nCh);
			NextStat(__LINE__, pgwCh, GWS_CALL_FINISHED);
			break;
		}

		//IP2PSTN认证,创建线程，等待认证结果
		if (g_RadiusConfig.nEnableRadius && g_RadiusConfig.nIP2Pstn && g_RadiusConfig.nEnableAuth)
		{
			NextStat(__LINE__, pgwCh, GWS_OUT_WAIT_RADIUS_AUTH);
		}
		else
		{
			NextStat(__LINE__, pgwCh, GWS_OUT_REAL_MAKE_CALL);
		}

		break;
	case GWS_OUT_REAL_MAKE_CALL :
		{
			int nSrcGroup;
			bool bSrcIsGroup;
			bool bExistSecId = FALSE;
			int nLineType = LINE_TYPE_TDM;
			char szCallerId[PHONE_NO_LENGTH];
			char szTmpCallerId[PHONE_NO_LENGTH];
			char szChangedCallerID[PHONE_NO_LENGTH];
			char szTmpCalledId[PHONE_NO_LENGTH];
			//+++start+++ add by fangbo for DS-51830, 2017-02-16  临时的主被叫号码存储器
			char szTemCallerId[PHONE_NO_LENGTH] = {0};
			char szTemCalledId[PHONE_NO_LENGTH] = {0};
			char szOrgCallerId[PHONE_NO_LENGTH] = {0};
			char szOrgCalledId[PHONE_NO_LENGTH] = {0};
			//+++start+++ add by fangbo for DS-51830, 2017-02-16
			char szTmpOriginalCalledId[PHONE_NO_LENGTH];
			char szUseCallerID[PHONE_NO_LENGTH];
			char szUseCalledID[PHONE_NO_LENGTH];
			char szRegisterAddr[512] = "\0";
			char szSecondCallerID[PHONE_NO_LENGTH] = "\0";
			int nRegId = -1;
			int nMatchPrefix;
			int nPcm = -1;
			char *pCalled = NULL;
									
			BOOL bIsHangUp = FALSE;

			BOOL bCallerResult = FALSE;
			//+++START+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码
			BOOL bSetOriginalCallerID = TRUE;
			//+++END+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			AnalyzeCallInInfo(pgwBindCh,&nSrcGroup,&bSrcIsGroup);
			//按照呼入方决定线路类型
			if(pgwCh->nChType != CTI_SIP_CH) nLineType = LINE_TYPE_IP;
			if(!pgwCh->bCallTest)
				CtiGetPhoNumStr(pgwBindCh->nCh,szSecondCallerID,!g_globalrule.nSIPCalledIdPalce);
			else
				strcpy(szSecondCallerID,pgwBindCh->szOriCalledID);
			if(g_globalrule.nEnableDiversion && !pgwCh->bCallTest)
			{//从diversion字段获取原被叫号码
				CtiIpGetMessageFieldA(pgwCh->nBindCh,"diversion",szDiversionInfo,&nLength);
				if(strlen(szDiversionInfo) > 0)
				{
					char *pstr = strstr(szDiversionInfo,":");
					char *pstr2 = strstr(szDiversionInfo,"@");
					if(pstr != NULL && pstr2 != NULL && pstr2>pstr)
					{
						memset(szSecondCallerID,0,sizeof(szSecondCallerID));
						strncpy(szSecondCallerID,pstr+1,pstr2-pstr-1);
					}
				}
			}
			if(pgwCh->nChType == CTI_ISUP_CH)
			{//先取消改发信息和改发号码的设置
				//if(g_isupParam.bSendRedirectingNumber)  //改发信息和改发号码字段每次进来都清一下，保险。
				{
					CtiSetIsupParameter(pgwCh->nCh,0x01,0x13,0,NULL);
					CtiSetTxRedirectingNum(pgwCh->nCh,(LPCSTR)"");
				}
				//把主被叫号码参数重设为默认值
				CtiSetIsupFlag(pgwCh->nCh,1,g_isupParam.dwOrgDefaultIAM_CallerParam,NULL);
				CtiSetIsupFlag(pgwCh->nCh,2,g_isupParam.dwOrgDefaultIAM_CalleeParam,NULL);
				if (g_globalrule.bEnableUUI)
				{
					//设置user to user info
					CtiSetIsupParameter(pgwCh->nCh,0x01,0x20,strlen(pgwBindCh->szUsertoUserInfo),(PUCHAR)&pgwBindCh->szUsertoUserInfo);
				}	
			}
			else if(pgwCh->nChType == CTI_TUP_CH)
			{
				CtiSetTupParameter(pgwCh->nCh,0x21,0x02,sizeof(g_tupParam.dwOrgCallerAddrInd),(PUCHAR)&g_tupParam.dwOrgCallerAddrInd);
			}
			else if(pgwCh->nChType == CTI_ISDN_USER_CH)
			{
				if(pgwCh->nPCMIndex >= 0 && pgwCh->nPCMIndex < MAX_PCM_NUM)
				{
					CtiSetNumType(pgwCh->nCh,1,g_isdnParam.dwOrgUSERCallerParam[pgwCh->nPCMIndex]);
					CtiSetNumType(pgwCh->nCh,2,g_isdnParam.dwOrgUSERCalleeParam[pgwCh->nPCMIndex]);
				}
				if (g_globalrule.bEnableUUI)
				{
					//设置user to user info
					CtiSetIsdnParameter(pgwCh->nCh,0x05,0x7E,(PUCHAR)&pgwBindCh->szUsertoUserInfo,strlen(pgwBindCh->szUsertoUserInfo));
				}
			}
			else if(pgwCh->nChType == CTI_ISDN_NET_CH)
			{
				if(pgwCh->nPCMIndex >= 0 && pgwCh->nPCMIndex < MAX_PCM_NUM)
				{
					CtiSetNumType(pgwCh->nCh,1,g_isdnParam.dwOrgNETCallerParam[pgwCh->nPCMIndex]);
					CtiSetNumType(pgwCh->nCh,2,g_isdnParam.dwOrgNETCalleeParam[pgwCh->nPCMIndex]);
				}
				if (g_globalrule.bEnableUUI)
				{
					//设置user to user info
					CtiSetIsdnParameter(pgwCh->nCh,0x05,0x7E,(PUCHAR)&pgwBindCh->szUsertoUserInfo,strlen(pgwBindCh->szUsertoUserInfo));
				}
			}
			if (strlen(szSecondCallerID) > 0)
			{
				if (pgwCh->bCallTest)
				{
					bExistSecId = TRUE;
				}
				else if (strcmp(szSecondCallerID,pgwBindCh->szCalledId))
				{
					bExistSecId = TRUE;
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
												pgwBindCh->szCallerId,pgwBindCh->szCalledId,szSecondCallerID,
												szTmpOriginalCalledId,DIR_ORICALLEE,nLineType,bExistSecId);
					strcpy(szSecondCallerID,szTmpOriginalCalledId);
				}
			}

			//++start++ mod by fangbo for DS51830, 2017-02-15
			if (g_nEnableAreaCodePriority == 0)  //号码变换后添加区号
			{
				bCallerResult = CheckPhoneNoReserve(pgwBindCh->szCallerId, CALL_IPTOPSTN, DIR_CALLER);
				if (!bCallerResult)   //不在号码变换保留池中需要进行号码变换
				{
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
										szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
				}
				else
					strncpy(szTmpCallerId, pgwBindCh->szCallerId, PHONE_NO_LENGTH);
				
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
									pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
									szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);

				AreaCodeSet(szTmpCalledId);
				fieldCalledAddPrefix(szTmpCalledId, sizeof(szTmpCalledId));
				/**++start++ add by fangbo for DS-49079 2016-10-09**/
				if (g_LocalCalledAddAreaCode) 
				{
					LocalCalledAddAreaCode(szTmpCallerId, szTmpCalledId);	//呼叫本地号码时被叫号码前添加本地区号
				}
				/**++end++ add by fangbo for DS-49079 2016-10-09**/
				if(g_bIsAddAreaCode)  //IP->PSTN被叫号码自动添加各地区号
				{
					InAddCallAreaNumber(szTmpCalledId, DIR_CALLEE);
				}
			}
			else
			{   //号码变换前先添加区号
				strncpy(szTemCallerId, pgwBindCh->szCallerId, sizeof(szTemCallerId));
				strncpy(szTemCalledId, pgwBindCh->szCalledId, sizeof(szTemCalledId));
				
				strncpy(szOrgCallerId, pgwBindCh->szCallerId, sizeof(szOrgCallerId));
				strncpy(szOrgCalledId, pgwBindCh->szCalledId, sizeof(szOrgCalledId));

				if(g_bIsAddAreaCode)  //IP->PSTN被叫号码自动添加各地区号
				{
					InAddCallAreaNumber(szTemCalledId, DIR_CALLEE);
				}
				AreaCodeSet(szTemCalledId);
				fieldCalledAddPrefix(szTemCalledId, sizeof(szTemCalledId));

				/**++start++ add by fangbo for DS-49079 2016-10-09**/
				if (g_LocalCalledAddAreaCode) 
				{
					LocalCalledAddAreaCode(szTemCallerId, szTemCalledId);	//呼叫本地号码时被叫号码前添加本地区号
				}
				/**++end++ add by fangbo for DS-49079 2016-10-09**/

				bCallerResult = CheckPhoneNoReserve(szTemCallerId, CALL_IPTOPSTN, DIR_CALLER);
				if (!bCallerResult)
				{
					TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										szTemCallerId,szTemCalledId,"",
										szTmpCallerId,DIR_CALLER,nLineType,bExistSecId);
				}
				else
					strncpy(szTmpCallerId, szTemCallerId, PHONE_NO_LENGTH);
				
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
									szTemCallerId,szTemCalledId,"",
									szTmpCalledId,DIR_CALLEE,nLineType,bExistSecId);
			}
			//++end++ mod by fangbo for DS51830, 2017-02-15
			
			if (pgwCh->bCallTest && g_globalrule.nIPToTelFirstRule == ROUTE_FIRST)
			{
				sprintf(szInfo,"TranselatePhoneNo, CallerId: %s-->%s, CalledId: %s-->%s",pgwBindCh->szCallerId,szTmpCallerId,pgwBindCh->szCalledId,szTmpCalledId);
				WriteCallTestInfo(szInfo);
			}

			{//数字通道作呼出
				strcpy(szChangedCallerID,szTmpCallerId);
				strcpy(szCallerId,pgwBindCh->szCallerId);
				if(g_PcmgroupOrNot > 0)
				{
					nPcm = pgwCh->nGroupIndex;//使用PCM中继组DS-58588
				}
				else
				{
					nPcm = GetPcmByCh(pgwCh->nCh);
				}
				nMatchPrefix = SetCallerIDFromList(szCallerId,&g_CallerInfo_IP2Tel,ROUTE_FIRST,nPcm, CALL_IPTOPSTN);
				if(nMatchPrefix >= 0 || -2==nMatchPrefix)
				{//有主叫号码池但是失败
					strcpy(szTmpCallerId, szCallerId);
					if (nMatchPrefix >= 0)
					{
						pgwCh->nCallerPoolPos = nMatchPrefix;
					}
				}
				else if (-3 == nMatchPrefix)
				{//呼叫失败，啥原因？
					pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
					if (pgwCh->bCallTest)
					{
						sprintf(szInfo,"Route (%d,%s) failed.",pgwCh->nCh,pgwCh->szCalledId);
						WriteCallTestInfo(szInfo);
					}
	
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}
				strcpy(pgwCh->szCallerId,szTmpCallerId);
				strcpy(pgwCh->szCalledId,szTmpCalledId);
				strcpy(pgwCh->sztmpCallerId,pgwCh->szCallerId);
				//更新下号码
				strcpy(pgwCh->szCallerID,szTmpCallerId);
				strcpy(pgwCh->szCalledID,szTmpCalledId);
				strcpy(pgwBindCh->szCallerID,szTmpCallerId);
				strcpy(pgwBindCh->szCalledID,szTmpCalledId);
				if (bExistSecId)
				{
					if((CTI_ISUP_CH == pgwCh->nChType && g_isupParam.bSendOriginalCallerID) 
					|| ((CTI_ISDN_NET_CH == pgwCh->nChType || CTI_ISDN_USER_CH == pgwCh->nChType) && g_isdnParam.bSendOriginalCallerIDISDN))
					{
						CtiSetTxOriginalCallerID(pgwCh->nCh,szSecondCallerID);
					}
					//如果是有原被叫的看是否需要专门设置主被叫号码参数
					if(pgwCh->nChType == CTI_ISUP_CH)
					{	
						if(g_isupParam.bSendRedirectingNumber)
						{
							CtiSetIsupParameter(pgwCh->nCh,0x01,0x13,2,(PUCHAR)&g_RedirectingParam);
							CtiSetTxRedirectingNum(pgwCh->nCh,szSecondCallerID);
						}
						if(g_isupParam.ResetParamWhenHasRGN)
						{
							//ISUP_CallerParam = 1
							CtiSetIsupFlag(pgwCh->nCh,1,g_isupParam.dwDefaultIAM_CallerParam2,NULL);
							//ISUP_PhoNumParam = 2
							CtiSetIsupFlag(pgwCh->nCh,2,g_isupParam.dwDefaultIAM_CalleeParam2,NULL);
						}
					}
					else if(pgwCh->nChType == CTI_TUP_CH)
					{
						if(g_tupParam.ResetAddrIndWhenHasRGN)
						{
							CtiSetTupParameter(pgwCh->nCh,0x21,0x02,/*2*/sizeof(g_tupParam.dwCallerAddrInd2),(PUCHAR)&g_tupParam.dwCallerAddrInd2);
						}
					}
					else if(pgwCh->nChType == CTI_ISDN_USER_CH)
					{
						if(pgwCh->nPCMIndex >= 0 && pgwCh->nPCMIndex < MAX_PCM_NUM)
						{
							if(g_isdnParam.bUSERResetWhenHasRGN[pgwCh->nPCMIndex])
							{
								CtiSetNumType(pgwCh->nCh,1,g_isdnParam.dwUSERCallerParam[pgwCh->nPCMIndex]);
								CtiSetNumType(pgwCh->nCh,2,g_isdnParam.dwUSERCalleeParam[pgwCh->nPCMIndex]);
							}
						}
						
					}
					else if(pgwCh->nChType == CTI_ISDN_NET_CH)
					{
						if(pgwCh->nPCMIndex >= 0 && pgwCh->nPCMIndex < MAX_PCM_NUM)
						{
							if(g_isdnParam.bNETResetWhenHasRGN[pgwCh->nPCMIndex])
							{
								CtiSetNumType(pgwCh->nCh,1,g_isdnParam.dwNETCallerParam[pgwCh->nPCMIndex]);
								CtiSetNumType(pgwCh->nCh,2,g_isdnParam.dwNETCalleeParam[pgwCh->nPCMIndex]);
							}
						}
						
					}
				}
				
				//指定主被叫号码参数
				if(pgwCh->nChType == CTI_ISUP_CH)
				{//ISUP主被叫号码参数
					if(g_isupParam.nUseOriginal)
					{
						strcpy(szUseCallerID,pgwBindCh->szCallerId);
						strcpy(szUseCalledID,pgwBindCh->szCalledId);
					}
					else
					{
						strcpy(szUseCallerID,pgwCh->szCallerId);
						strcpy(szUseCalledID,pgwCh->szCalledId);
					}
					if(pgwCh->nPCMIndex >= 0 && pgwCh->nPCMIndex < MAX_PCM_NUM)
					{
						for(int i=0; i<g_isupParam.dwCallerParamNum; i++)
						{
							if((!strcmp(g_isupParam.szCallerIdPre[i],"*") || !strncmp(szUseCallerID,g_isupParam.szCallerIdPre[i],strlen(g_isupParam.szCallerIdPre[i])))
								&& (!strcmp(g_isupParam.szCalleeIdPre4Caller[i],"*") || !strncmp(szUseCalledID,g_isupParam.szCalleeIdPre4Caller[i],strlen(g_isupParam.szCalleeIdPre4Caller[i])))
								&& (!g_isupParam.bOriginalCallerID_CallerEnable[i] || (g_isupParam.bOriginalCallerID_CallerEnable[i] && bExistSecId)))
							{
								CtiSetIsupFlag(pgwCh->nCh,1,g_isupParam.dwIAM_CallerParam[i],NULL);
								break;
							}
						}
						for(int i=0; i<g_isupParam.dwCalleeParamNum; i++)
						{
							if((!strcmp(g_isupParam.szCalleeIdPre[i],"*") || !strncmp(szUseCalledID,g_isupParam.szCalleeIdPre[i],strlen(g_isupParam.szCalleeIdPre[i])))
								&& (!strcmp(g_isupParam.szCallerIdPre4Callee[i],"*") || !strncmp(szUseCallerID,g_isupParam.szCallerIdPre4Callee[i],strlen(g_isupParam.szCallerIdPre4Callee[i])))
								&& (!g_isupParam.bOriginalCallerID_CalledEnable[i] || (g_isupParam.bOriginalCallerID_CalledEnable[i] && bExistSecId)))
							{
								CtiSetIsupFlag(pgwCh->nCh,2,g_isupParam.dwIAM_CalleeParam[i],NULL);
								break;
							}
						}
					}
				}
				else if(pgwCh->nChType == CTI_ISDN_USER_CH || pgwCh->nChType == CTI_ISDN_NET_CH)
				{//ISDN主被叫号码参数
					if(g_isdnParam.nUseOriginal)
					{
						strcpy(szUseCallerID,pgwBindCh->szCallerId);
						strcpy(szUseCalledID,pgwBindCh->szCalledId);
					}
					else
					{
						strcpy(szUseCallerID,pgwCh->szCallerId);
						strcpy(szUseCalledID,pgwCh->szCalledId);
					}
					if(pgwCh->nPCMIndex >= 0 && pgwCh->nPCMIndex < MAX_PCM_NUM)
					{
						for(int i=0; i<g_isdnParam.dwCallerParamNum; i++)
						{
							if((!strcmp(g_isdnParam.szCallerIdPre[i],"*") || !strncmp(szUseCallerID,g_isdnParam.szCallerIdPre[i],strlen(g_isdnParam.szCallerIdPre[i])))
								&& (!strcmp(g_isdnParam.szCalleeIdPre4Caller[i],"*") || !strncmp(szUseCalledID,g_isdnParam.szCalleeIdPre4Caller[i],strlen(g_isdnParam.szCalleeIdPre4Caller[i])))
								&& (!g_isdnParam.bRedirectingNumber_CallerEnable[i] || (g_isdnParam.bRedirectingNumber_CallerEnable[i] && bExistSecId)))
							{
								CtiSetNumType(pgwCh->nCh,1,g_isdnParam.dwIAM_CallerParam[i]);
								break;
							}
						}
						for(int i=0; i<g_isdnParam.dwCalleeParamNum; i++)
						{
							if((!strcmp(g_isdnParam.szCallerIdPre4Callee[i],"*") || !strncmp(szUseCallerID,g_isdnParam.szCallerIdPre4Callee[i],strlen(g_isdnParam.szCallerIdPre4Callee[i])))
								&& (!strcmp(g_isdnParam.szCalleeIdPre[i],"*") || !strncmp(szUseCalledID,g_isdnParam.szCalleeIdPre[i],strlen(g_isdnParam.szCalleeIdPre[i])))
								&& (!g_isdnParam.bRedirectingNumber_CalledEnable[i] || (g_isdnParam.bRedirectingNumber_CalledEnable[i] && bExistSecId)))
							{
								CtiSetNumType(pgwCh->nCh,2,g_isdnParam.dwIAM_CalleeParam[i]);
								break;
							}
						}
					}
				}
				if (!pgwCh->bCallTest)	//呼叫测试的情况下不需要再设置原被叫号码/改发号码
				{
				//根据PSTN呼转号码表设置原被叫号码
					if ((g_globalrule.nPSTNCallForWarding == 1 || g_globalrule.nPSTNCallForWarding == 2) && g_globalrule.nPSTNCallFWDSipTrunkGId == nSrcGroup)
					{
						SetFWDingOriginalCallerID(pgwCh->nCh, pgwCh->nChType, pgwBindCh->szCalledId);
						//+++START+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码
						bSetOriginalCallerID =  AreaCodeBlackSet(pgwCh->szCallerId);				
						if(bSetOriginalCallerID)
						//+++END+++added by gb for DS-40870 需要我方TG支持根据主叫号码前缀来设定是否需要在IAM消息中带改发号码和原被叫号码
						{
							//设置原被叫号码
							if (!pgwCh->bCallTest && nMatchPrefix == -1)
							{
								if (g_globalrule.nPSTNCallForWarding == 0)
								{
									if (g_OriginalCallerInfo.nUseOriginal)
									{
										SetTxOriginalCallerID(pgwCh->nCh, pgwCh->nChType, pgwBindCh->szCallerId, pgwBindCh->szCalledId);
									}
									else
									{
										SetTxOriginalCallerID(pgwCh->nCh, pgwCh->nChType, pgwCh->szCallerId, pgwCh->szCalledId);
									}
								}							
							}
						}
					}
					else
					{
						/*+++start+++ add by fangbo for DS-51197*/
						if (g_nCallerOrCalled == 0)    //主叫
						{
							if (g_nEnableAreaCodePriority == 0)   //号码变换后处理归属地
							{
								bSetOriginalCallerID =	OriginCallerBlackSet(szTmpCallerId);	
							}
							else
							{//号码变换前处理归属地
								bSetOriginalCallerID =	OriginCallerBlackSet(szOrgCallerId);
							}				
						}
						else if (g_nCallerOrCalled == 1)   //被叫
						{
							if (g_nEnableAreaCodePriority == 0)   //号码变换后处理归属地
							{
								pCalled = szTmpCalledId;
								if (!strncmp(pCalled, "0086", 4))    //被叫号码前缀是否是0086
								{
									pCalled = szTmpCalledId + 4;
								}
							}
							else
							{
								pCalled = szOrgCalledId;
								if (!strncmp(pCalled, "0086", 4))    //被叫号码前缀是否是0086
								{
									pCalled = szOrgCalledId + 4;
								}
							}
							
							bSetOriginalCallerID =  OriginCallerBlackSet(pCalled);
							LogWrite(LOG_INFO, "pCalled(%s)", pCalled);
						}
		
						LogWrite(LOG_INFO, "g_nSetBlackAllAreaCode(%d), g_nCallerOrCalled(%d), bSetOriginalCallerID(%d)", g_nSetBlackAllAreaCode, g_nCallerOrCalled, bSetOriginalCallerID);
						if (bSetOriginalCallerID)
						{
							//设置原被叫号码
							if (!pgwCh->bCallTest && nMatchPrefix == -1)
							{
								if (g_OriginalCallerInfo.nUseOriginal)
								{
									SetTxOriginalCallerID(pgwCh->nCh, pgwCh->nChType, pgwBindCh->szCallerId, pgwBindCh->szCalledId);
								}
								else
								{
									SetTxOriginalCallerID(pgwCh->nCh, pgwCh->nChType, pgwCh->szCallerId, pgwCh->szCalledId);
								}
							}

							if (pgwCh->nChType == CTI_ISUP_CH)
							{
								//设置改发的号码，只支持ISUP通道
								if (g_RedirectingNumberInfo.nUseOriginal) //add by fangbo for DS-48291, 2016-08-24
									SetTxRedirectingNum(pgwCh->nCh,pgwBindCh->szCallerId,pgwBindCh->szCalledId);
								else
									SetTxRedirectingNum(pgwCh->nCh,pgwCh->szCallerId,pgwCh->szCalledId);
							}
						}
						/*+++end+++ add by fangbo for DS-51197*/
					}
				
					if(pgwCh->nChType == CTI_ISUP_CH)
					{
						if ((g_globalrule.nPSTNCallForWarding == 1 || g_globalrule.nPSTNCallForWarding == 2) && g_globalrule.nPSTNCallFWDSipTrunkGId == nSrcGroup)
						{
							//根据PSTN呼转号码表设置改发信息
							SetFWDingRedirectingParam(pgwCh->nCh, pgwBindCh->szCalledId);
						}
						
						//设置generic number
						if(!pgwCh->bCallTest && g_isupParam.bSendGenericNumber)
							SetGenericNumber(pgwCh->nCh,szChangedCallerID);
					}
				}
					
				//过滤掉相同的主被叫号码
				if (1 == g_globalrule.nPhoneFilter && 0 == strcmp(pgwCh->szCallerId, pgwCh->szCalledId))
				{
					pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_RouteFailed,pgwCh->nCh);
					LogWrite(LOG_INFO,"Filter Same CallerID/CalleeID.");
					break;
				}
				//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SMG3064_SH) && !defined(SMG3064_MO) && !defined(SMG3064_FR)	&& !defined(SBC60)			
				if (g_globalrule.bPstnOutLimit)
				{//功能开启 
					pthread_mutex_lock(&g_pstnOutLimitMutex);
					nCalledLimitIter = g_pstnOutLimitMap.find(pgwCh->szCalledId);
					if (nCalledLimitIter == g_pstnOutLimitMap.end())
					{//map中没有该key(被叫号码)
						nCalledCnt = 0;
					}
					else
					{//map中存在该key
						nCalledCnt = g_pstnOutLimitMap[pgwCh->szCalledId];
					}
					pthread_mutex_unlock(&g_pstnOutLimitMutex);
					if (nCalledCnt >= g_globalrule.nPstnOutLimitMaxValue)
					{//111111111 被叫号码超过阈值，不允许呼出
						pgwCh->nFinRsn = FIN_RSN_OVERCLOCKING;
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_DialFailed,pgwCh->nCh);
						LogWrite(LOG_INFO,"PSTN Out CalledId Over.");
						break;
					} 
				}
#endif
				//+++end+++ added by ykf for DS-49347 限制同一被叫号码外呼次数

#if defined(SMG3016) || defined(P1010)
				//++start++ add by fangbo for DS-51651, 2017-02-16
				if (g_globalrule.bEnableCallerIdCnt)
				{
					map<string, int>::iterator nRst;
					pthread_mutex_lock(&g_CallerIdCntMutex);
					nRst = g_CallerIdCntMap.find(pgwCh->szCallerId);
					if (nRst == g_CallerIdCntMap.end())     //map中没有该key(主叫号码)
					{
						pgwCh->nCallerCnt = 0;
					}
					else     //map中存在该key
					{
						pgwCh->nCallerCnt = g_CallerIdCntMap[pgwCh->szCallerId];
					}
					pthread_mutex_unlock(&g_CallerIdCntMutex);
					if (pgwCh->nCallerCnt >= g_globalrule.nCallerIdCntNum)  // 主叫号码超过阈值，不允许呼出
					{
						pgwCh->nFinRsn = FIN_RSN_PSTN_CALLEROUT_LIMIT;
						NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_DialFailed,pgwCh->nCh);
						LogWrite(LOG_INFO,"PSTN Out CallerId Over, nCallerCnt(%d).", pgwCh->nCallerCnt);
						break;
					}
					
					pthread_mutex_lock(&g_CallerIdCntMutex);
					g_CallerIdCntMap[pgwCh->szCallerId] = ++(pgwCh->nCallerCnt);
					pthread_mutex_unlock(&g_CallerIdCntMutex);
					pgwCh->nCallerCnt = 0;
				}
				//++end++ add by fangbo for DS-51651, 2017-02-16
#endif
		
				//先设置本端号码
				CtiSetTxCallerId(pgwCh->nCh,pgwCh->szCallerId,"");

				if(pgwCh->nChType == CTI_TUP_CH)
				{//TUP通道设置主叫号码参数
					for(int i=0; i<g_tupParam.dwCallerParamNum; i++)
					{//指定主叫号码参数
						if(g_tupParam.nUseOriginal)
						{
							strcpy(szUseCallerID,pgwBindCh->szCallerId);
							strcpy(szUseCalledID,pgwBindCh->szCalledId);
						}
						else
						{
							strcpy(szUseCallerID,pgwCh->szCallerId);
							strcpy(szUseCalledID,pgwCh->szCalledId);
						}
						if((!strcmp(g_tupParam.szCallerIdPre[i],"*") || !strncmp(szUseCallerID,g_tupParam.szCallerIdPre[i],strlen(g_tupParam.szCallerIdPre[i])))
							&& (!strcmp(g_tupParam.szCalleeIdPre[i],"*") || !strncmp(szUseCalledID,g_tupParam.szCalleeIdPre[i],strlen(g_tupParam.szCalleeIdPre[i])))
							&& (!g_tupParam.bOriginalCallerIDEnable[i] || (g_tupParam.bOriginalCallerIDEnable[i] && bExistSecId)))
						{
							if (g_globalrule.nMinAppendNumLen <= 0 || strlen(pgwCh->szCalledId) < g_globalrule.nMinAppendNumLen) //不启用追加功能
							{
								nResult = CtiAutoDialEx(pgwCh->nCh, pgwCh->szCalledId, g_tupParam.wCallerAddrInd[i]);
							}
							else
							{
								char szCalledIdFirst[PHONE_NO_LENGTH]="";	//被叫号码First
								char szCalledIdSecond[PHONE_NO_LENGTH]="";	//被叫号码Second

								strncpy(szCalledIdFirst, pgwCh->szCalledId, g_globalrule.nMinAppendNumLen);
								szCalledIdFirst[g_globalrule.nMinAppendNumLen] = 0;

								strncpy(szCalledIdSecond, &pgwCh->szCalledId[g_globalrule.nMinAppendNumLen], strlen(pgwCh->szCalledId)-g_globalrule.nMinAppendNumLen);
								szCalledIdSecond[strlen(pgwCh->szCalledId) - g_globalrule.nMinAppendNumLen] = 0;
								
								nResult = CtiAutoDialEx(pgwCh->nCh, szCalledIdFirst, g_tupParam.wCallerAddrInd[i]);
								CtiAppendPhoNum(pgwCh->nCh, szCalledIdSecond);
							}
							nSet = 1;
							break;
						}
					}
				}
				if(!nSet)
				{
					if (g_globalrule.nMinAppendNumLen <= 0 || strlen(pgwCh->szCalledId) < g_globalrule.nMinAppendNumLen) //不启用追加功能
					{
						if ((g_globalrule.nPSTNCallForWarding == 1 || g_globalrule.nPSTNCallForWarding == 2) && g_globalrule.nPSTNCallFWDSipTrunkGId == nSrcGroup)
							nResult = CtiAutoDialForFWDing(pgwCh);
						else
							nResult = CtiAutoDial(pgwCh->nCh, pgwCh->szCalledId);
					}
					else
					{
						char szCalledIdFirst[PHONE_NO_LENGTH] = "";	//被叫号码First
						char szCalledIdSecond[PHONE_NO_LENGTH] = "";	//被叫号码Second

						strncpy(szCalledIdFirst, pgwCh->szCalledId, g_globalrule.nMinAppendNumLen);
						szCalledIdFirst[g_globalrule.nMinAppendNumLen] = 0;

						strncpy(szCalledIdSecond, &pgwCh->szCalledId[g_globalrule.nMinAppendNumLen], strlen(pgwCh->szCalledId) - g_globalrule.nMinAppendNumLen);
						szCalledIdSecond[strlen(pgwCh->szCalledId) - g_globalrule.nMinAppendNumLen] = 0;

						if ((g_globalrule.nPSTNCallForWarding == 1 || g_globalrule.nPSTNCallForWarding == 2) && g_globalrule.nPSTNCallFWDSipTrunkGId == nSrcGroup)
							nResult = CtiAutoDialForFWDing(pgwCh);
						else
						{
							nResult = CtiAutoDial(pgwCh->nCh, szCalledIdFirst);
							CtiAppendPhoNum(pgwCh->nCh, szCalledIdSecond);
						}
					}
				}
				 
				if(nResult == -1 || bIsHangUp)
				{//呼叫失败，啥原因？
					pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
					if (pgwCh->bCallTest)
					{
						sprintf(szInfo,"CtiAutoDial(%d,%s) failed.",pgwCh->nCh,pgwCh->szCalledId);
						WriteCallTestInfo(szInfo);
					}

					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_DialFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}
				if (pgwCh->bCallTest)
				{
					sprintf(szInfo,"CtiAutoDial(%d,%s) successed.",pgwCh->nCh,pgwCh->szCalledId);
					WriteCallTestInfo(szInfo);
				}
			}
			
			NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CALL_RESULT);

			if (!pgwCh->bCallTest && g_ShaihaoConfig.nEnable && InCallerWhiteList(pgwBindCh->szCallerId)) //外呼之后立即启动筛号
			{
#if defined(SH_SUPPORT)	//3016支持筛号需要执行以下代码
					int VirtualResult = -1;
					VirtualResult = SsmSipVirtualSetKB(pgwBindCh->nCh, &pgwBindCh->nCurrPayload, &pgwBindCh->nRtpPayload, &pgwBindCh->nPtime, &pgwBindCh->nAmrAlign);
					
					if (VirtualResult == -1) //can not get payload,shaihao will maybe fail！
					{
						LogWrite(LOG_INFO,"can not get payload,shaihao will maybe fail！\n");
					}
				
					//RTP转发规则，只转发去话RTP流（PSTN来话），源端口号和目的端口号相同：6000+pgwBindCh->nCh*2

					if (pgwBindCh->nCh < 256) //SR500最大支持512路筛号，小于256的，用前一半OCT去筛号，大于256的用后一片OCT去筛号
					{
						if (pgwBindCh->nCurrPayload == 8 || pgwBindCh->nCurrPayload == 0)	//alaw，或者ualw，直接转发到50000或者50002端口处理，不再经过oct转码！
						{
							LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
									pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 50000, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + (pgwBindCh->nCh+256) * 4, 2, __LINE__);
							SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 50000, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + (pgwBindCh->nCh+256) * 4, 2);
						}
						else
						{
							LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
									pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 6000 + pgwBindCh->nCh * 4, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + pgwBindCh->nCh * 4, 2, __LINE__);
							SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 6000 + pgwBindCh->nCh * 4, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + pgwBindCh->nCh * 4, 2);
						}
					}
					else
					{
						if (pgwBindCh->nCurrPayload == 8 || pgwBindCh->nCurrPayload == 0)	//alaw，或者ualw，直接转发到50000或者50002端口处理，不再经过oct转码！
						{
							LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
									pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 50002, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + (pgwBindCh->nCh + 256 + 256) * 4 + 4096, 2, __LINE__);
							SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 50002, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + (pgwBindCh->nCh + 256 + 256) * 4 + 4096, 2);
						}
						else
						{
							LogWrite(LOG_INFO, "SsmSetForwardFlag(%d,%d,%d,%s,%d,%d,%s,%d,%d,%d) at line %d", 
									pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 2, __LINE__);
							SsmSetForwardFlag(pgwBindCh->nCh, g_ucRemoteMac, g_globalrule.nRelayEth, g_globalrule.szShaihaoAddr, 6000, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, g_globalrule.szLocalIpArray[g_globalrule.nRelayEth==0?0:1], 6000, 6000 + (pgwBindCh->nCh + 256) * 4 + 4096, 2);
						}
					}

					
#endif
				NextStat(__LINE__,pgwCh,GWS_OUT_START_SHAIHAO);
			}
		}
		break;

	case GWS_OUT_START_SHAIHAO:
	case GWS_OUT_WAIT_SHAIHAO:
	case GWS_OUT_WAIT_CALL_RESULT:
		//+++start+++ added by lqf for DS-46117 vos软交换发送183时间可配置
		if ((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
		{
			break;
		}
		LogWrite(LOG_INFO, "%s %d: g_globalrule.nFirstRingback = %d, g_globalrule.nSend183Delay  = %d, pgwBindCh->bSendVOS183 = %d\n", __FILE__, __LINE__,
			g_globalrule.nFirstRingback, g_globalrule.nSend183Delay, pgwBindCh->bSendVOS183);
		if(g_globalrule.nFirstRingback && g_globalrule.nSend183Delay != 0 && pgwBindCh->bSendVOS183 != TRUE)
		{
			if (GetTickCount() - pgwBindCh->dwSend183Start >= g_globalrule.nSend183Delay)
			{
				if (pgwBindCh->bSend180byPrefix == TRUE)
				{
					CtiSetKB(pgwBindCh->nCh,4);
				}
				else
				{
					CtiSetKB(pgwBindCh->nCh,1);
				}
				pgwBindCh->bSendVOS183 = TRUE;
			}
		}
		//+++end+++ added by lqf for DS-46117 vos软交换发送183时间可配置
		break;	
	case GWS_OUT_WAIT_CONNECT:
		break;	//呼出端振铃，需要通知呼入端发送振铃消息
	case GWS_OUT_CONNECTED:
		//check function code
		if(strlen(pgwCh->szFunctionCode) > 0 && g_emParam.nEnableFunctionCode[pgwCh->nCh-MAX_IP_CH])
		{
			memset(&dial_match_msg, 0, sizeof(struct matching_message));
			nDialRslt = CheckDialDigit(	pgwCh,
										pgwCh->szFunctionCode,
										0,
										szMatchDial,
										&dial_match_msg
										);
			if(nDialRslt > 1)
			{
				if(dial_match_msg.index == FUNCTION_CODE_HANGUP)
				{
					LogWrite(LOG_INFO, "ch %d receive function code: hangup",pgwCh->nCh);
					pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				}
			}
		}
		//check max ptt duration
		if(pgwCh->bSetPTT && g_emParam.nType[pgwCh->nCh-MAX_IP_CH] == 2
			&& pgwCh->dwStateLastTime - pgwCh->dwSetPttTime > g_emParam.nMaxPttDuration[pgwCh->nCh-MAX_IP_CH]*1000)
		{
			LogWrite(LOG_INFO, "ch %d reach max ptt duration",pgwCh->nCh);
			CtiSetPTT(pgwCh->nCh, 0);
			pgwCh->bSetPTT = FALSE;
		}
		break;	//通道进入通话中，此时呼出端不用干任何事
		
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
		}	
		//无应答
		if(pgwCh->nPreState == GWS_OUT_WAIT_CALL_RESULT
			|| pgwCh->nPreState == GWS_OUT_WAIT_CONNECT
			|| pgwCh->nPreState == GWS_OUT_END_SHAIHAO
			|| pgwCh->nPreState == GWS_OUT_PAUSE_SHAIHAO)
		{
			int nAutoDialFailureReason = -1;
			if(pgwCh->nChType == CTI_ISUP_CH || pgwCh->nChType == CTI_ISDN_NET_CH
				|| pgwCh->nChType == CTI_ISDN_USER_CH)
			{
				int nReleaseReason = CtiGetReleaseReason(pgwCh->nCh);
				switch(nReleaseReason)
				{
				case 0x01:
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_EmpNum,pgwCh->nCh);
					break;
				case 0x10:
					nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);
					if(nAutoDialFailureReason == 3)
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
					}
					else if (nAutoDialFailureReason == 28)	//号码不全
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_DialFailed,pgwCh->nCh);
					}
					else if (nAutoDialFailureReason == 100)	//呼叫拒绝
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Reject,pgwCh->nCh);
					}
					else if(nAutoDialFailureReason == 116)
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Reject,pgwCh->nCh);
					}
					else
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NorStit,pgwCh->nCh);
					}
					break;
				case 0x11:
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Busy,pgwCh->nCh);
					break;
				case 0x12:
				case 0x13:
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
					break;
				case 0x15:
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Reject,pgwCh->nCh);
					break;
				case 0x1c:	//号码不全
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_DialFailed,pgwCh->nCh);
					break;
				case 0x1f:
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Normal,pgwCh->nCh);
					break;
				default:
					if (pgwCh->nPreState == GWS_OUT_END_SHAIHAO)
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_ShaiHao,pgwCh->nCh);
					else
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
					
					break;
				}
			}
			else if (pgwCh->nChType == CTI_SS1_CH)//SS1
			{
				int nChState = CtiGetChState(pgwCh->nCh);
				if (nChState == CTI_CALL_PENDING)
				{
					int nPendingReason = CtiGetPendingReason(pgwCh->nCh);
					if (-1 != nPendingReason)
					{
						switch(nPendingReason)
						{
						case SS1OUT_TALKING_REMOTE_HANGUPED://正常拆线
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NorStit,pgwCh->nCh);
							break;
						case SS1OUT_NOANSWER://无应答
						case SS1OUT_NOBWDACK:
						case SS1OUT_TIMEOUT_BWD_A:
						case SS1OUT_TIMEOUT_BWD_A_STOP:
						case SS1OUT_TIMEOUT_BWD_KB:
						case SS1OUT_TIMEOUT_BWD_KB_STOP:
						case SS1OUT_TIMEOUT_CALLERID_BWD_A1:
						case SS1OUT_TIMEOUT_CALLERID_BWD_A1_STOP:
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
							break;
						case SS1OUT_DIALING_BWD_HANGUP://呼叫拒绝
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Reject,pgwCh->nCh);
							break;
						case SS1OUT_BWD_A5://空号
						case SS1OUT_BWD_KB5:
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_EmpNum,pgwCh->nCh);
							break;
						case SS1OUT_BWD_KB2://用户忙
						case SS1OUT_BWD_KB3:
						case SS1OUT_BWD_A4:
						case SS1OUT_BWD_KB4:
						case SS1OUT_BWD_KB6:
						case SS1OUT_BWD_KB7:
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Busy,pgwCh->nCh);
							break;
						case SS1OUT_UNDEFINED_CALLERID_BWD_A://正常未指定
						case SS1OUT_UNDEFINED_BWD_A:
						case SS1OUT_UNDEFINED_BWD_KB:
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Normal,pgwCh->nCh);
							break;
						}
					}
				}
				else
				{
					if (pgwCh->nPreState == GWS_OUT_END_SHAIHAO)
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_ShaiHao,pgwCh->nCh);
					else
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				}

			}
			else	//tup
			{
				int nChState = CtiGetChState(pgwCh->nCh);
				if (nChState == CTI_CALL_PENDING)
				{
					int nPendingReason = CtiGetPendingReason(pgwCh->nCh);
					if (nPendingReason == PEND_AutoDialFailed)
					{
						nAutoDialFailureReason = CtiGetAutoDialFailureReason(pgwCh->nCh);
						if (nAutoDialFailureReason == ATDL_WaitRemotePickupTimeout)
						{
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
						}
						else
						{
							CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_DialFailed,pgwCh->nCh);
						}
					}
					else if (nPendingReason == PEND_CalleeHangupOnWaitRemotePickUp)
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Busy,pgwCh->nCh);
					}
					else
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
					}
				}
				else
				{
					if (pgwCh->nPreState == GWS_OUT_END_SHAIHAO)
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_ShaiHao,pgwCh->nCh);
					else
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
				}
			}
		}
		else if (pgwCh->nPreState == GWS_OUT_CONNECTED)	//ip->pstn外呼成功，pstn侧挂机
		{
			if (pgwCh->nFinRsn == FIN_RSN_STATE_PENDING)
			{
				if(pgwCh->nChType == CTI_ISUP_CH || pgwCh->nChType == CTI_ISDN_NET_CH
				|| pgwCh->nChType == CTI_ISDN_USER_CH)
				{
					int nReleaseReason = CtiGetReleaseReason(pgwCh->nCh);	//对方挂断需要获取释放原因
					if (nReleaseReason == 0x10)
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NorStit,pgwCh->nCh);
					}
					else
					{
						CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Normal,pgwCh->nCh);
					}
				}
				else
				{
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NorStit,pgwCh->nCh);
				}
			}
			else if(pgwCh->nFinRsn == FIN_RSN_STATE_BUSY)
			{
				CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Unknown,pgwCh->nCh);
			}
		}
		//挂起原因
		if(pgwBindCh->nHangupRzn == 0)
		SetSIPHangupRzn(pgwCh);
		SetSS1HangupRzn(pgwCh);
		SetISDNHangupRzn(pgwCh);
		SetISUPHangupRzn(pgwCh);
		if (pgwBindCh != NULL)
		{
			memcpy(&pgwCh->StartTime, &pgwBindCh->StartTime, sizeof(struct timeval));
		}
		else
		{
			gettimeofday(&pgwCh->StartTime, NULL);
		}
		if(g_nIsSetCallCtl > 0)
		{
			if(strlen(pgwCh->BeginTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->BeginTime) > 0)
				{
					strcpy(pgwCh->BeginTime,pgwBindCh->BeginTime);
				}
			}
			if(strlen(pgwCh->RingTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->RingTime) > 0)
				{
					strcpy(pgwCh->RingTime,pgwBindCh->RingTime);
				}
				else
				{
					strcpy(pgwCh->RingTime,"0000-00-00 00:00:00:000");
				}
			}
			if(strlen(pgwCh->PickupTime) <= 0)
			{
				if(pgwBindCh != NULL && strlen(pgwBindCh->PickupTime) > 0)
				{
					strcpy(pgwCh->PickupTime,pgwBindCh->PickupTime);
				}
				else
				{
					strcpy(pgwCh->PickupTime,"0000-00-00 00:00:00:000");
				}
			}
		}

		gettimeofday(&pgwCh->EndTime, NULL);
		if(!pgwCh->bCallTest)
		{
			RecordCallInfo(pgwCh);
		}
		if(g_nIsSetCallCtl > 0)
		{//通话结束了，推送话单给客户的业务系统
			tidyCDRbuf(pgwCh);
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
#if !defined(SBC_500) && !defined(SBC_1000) && !defined(SMG3064_SH) && !defined(SMG3064_MO) && !defined(SMG3064_FR)&& !defined(SBC60)
		//+++start+++ added by ykf for DS-49347 限制同一被叫号码外呼次数
		if (g_globalrule.bPstnOutLimit && pgwCh->bTalked)
		{
			pthread_mutex_lock(&g_pstnOutLimitMutex);
			nCalledLimitIter = g_pstnOutLimitMap.find(pgwCh->szCalledId);
			if (nCalledLimitIter == g_pstnOutLimitMap.end())
			{//map中没有该key(被叫号码)
				nCalledCnt = 0;
			}
			else
			{//map中存在该key
				nCalledCnt = g_pstnOutLimitMap[pgwCh->szCalledId];
			}
			g_pstnOutLimitMap[pgwCh->szCalledId] = ++nCalledCnt;
			pthread_mutex_unlock(&g_pstnOutLimitMutex);
		}
		//+++end+++ added by ykf for DS-49347
#endif

		if (g_globalrule.bTdmSideRingBackEnable)
		{
			CtiStopSendTone(pgwCh->nCh);//数字端停止向对方发送回铃音
		}
		if (!pgwCh->bNoHangupInClear && !pgwCh->bChPreferenced)	//已经空闲了，不需要再挂机。
		{
			CtiHangup(pgwCh->nCh);
		}
		CtiSetPTT(pgwCh->nCh, 0);

		//这段代码必须在hangup之后，因为在hangup之前设置回来，会影响到hangup cas信令！
		SsmGetAutoCallDirection(pgwCh->nCh, &nDirection);
		if (nDirection == 1) //该通道只能进行外呼操作，那么将其置为可以呼入操作，针对1号信令。
		{
			LogWrite(LOG_INFO, "SsmSetAutoCallDirection(chid=%04d,%d)", pgwCh->nCh, 0);
			SsmSetAutoCallDirection(pgwCh->nCh, TRUE, 0);
		}

		if (pgwCh->nPreState == GWS_OUT_CONNECTED)	//ip->pstn外呼成功，ip侧挂机
		{
			CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NorStit,pgwCh->nCh);	//自己挂断发送80 90，认为正常清除
		}

		////////////////////////////////////////////////////////////
#if defined(SMG3016) || defined(SMG3064_MO) || defined(SMG2060L) || defined(P1010)
		if (g_globalrule.nEnableMonthTalkTime == 1 && 1 == g_globalrule.nPcmMonthTalkTimePcmIndex[pgwCh->nPCMIndex])
		{
			DWORD dwTimeMinSrc = 0, dwTime = 0, talkTime = 0;
			dwTime = (pgwCh->dwTalkingTime)/1000;
			if ((pgwCh->dwTalkingTime)%1000 > 0)
				dwTime++;

			if (g_globalrule.nMonTalkTimeMode == 0)   //按分钟计时
			{
				if (dwTime % 60 > 0)
					dwTimeMinSrc += dwTime/60 + 1;
				else
					dwTimeMinSrc += dwTime/60;
			}
			else if (g_globalrule.nMonTalkTimeMode == 1)
			{
				dwTimeMinSrc += dwTime;
			}
			
			const char *szSectionName = "TALKCNT";
			char pcmTalkTimeMin[64] = {0}, pcmTalkTimeSec[64] = {0};
			char szTimeMin[10] = {0};
			char pcmEnableTalkTime[64] = {0};

			char szKeyName[256]= {0};
			DWORD monthtalktimeLen = 0;
		
			fCloseCfgA(SMG_PCMTALKTIME_FILE);

			if (g_globalrule.nMonTalkTimeMode == 0)   //按分钟计时
			{
				wsprintf(pcmTalkTimeSec, "pcmTalkTimeSec%d", pgwCh->nPCMIndex);
				talkTime = GetPrivateProfileInt(szSectionName, pcmTalkTimeSec, 0,SMG_PCMTALKTIME_FILE);
				if (talkTime % 60 > 0)
					dwTimeMinSrc += talkTime/60 + 1;
				else
					dwTimeMinSrc += talkTime/60;
				WritePrivateProfileString(szSectionName,pcmTalkTimeSec,"0",SMG_PCMTALKTIME_FILE);
					
				wsprintf(pcmTalkTimeMin, "pcmTalkTimeMin%d", pgwCh->nPCMIndex);
				talkTime = GetPrivateProfileInt(szSectionName, pcmTalkTimeMin, 0,SMG_PCMTALKTIME_FILE);
				dwTimeMinSrc += talkTime;
				wsprintf(szTimeMin, "%d", dwTimeMinSrc);
				WritePrivateProfileString(szSectionName,pcmTalkTimeMin,szTimeMin,SMG_PCMTALKTIME_FILE);

				monthtalktimeLen = g_globalrule.nPcmMonthtalktimeLen[pgwCh->nPCMIndex];
			}
			else if (g_globalrule.nMonTalkTimeMode == 1)   //按秒计时
			{
				wsprintf(pcmTalkTimeMin, "pcmTalkTimeMin%d", pgwCh->nPCMIndex);
				talkTime = GetPrivateProfileInt(szSectionName, pcmTalkTimeMin, 0,SMG_PCMTALKTIME_FILE);
				dwTimeMinSrc += talkTime*60;
				WritePrivateProfileString(szSectionName,pcmTalkTimeMin,"0",SMG_PCMTALKTIME_FILE);
				
				wsprintf(pcmTalkTimeSec, "pcmTalkTimeSec%d", pgwCh->nPCMIndex);
				talkTime = GetPrivateProfileInt(szSectionName, pcmTalkTimeSec, 0,SMG_PCMTALKTIME_FILE);
				dwTimeMinSrc += talkTime;
				wsprintf(szTimeMin, "%d", dwTimeMinSrc);
				WritePrivateProfileString(szSectionName,pcmTalkTimeSec,szTimeMin,SMG_PCMTALKTIME_FILE);

				monthtalktimeLen = g_globalrule.nPcmMonthtalktimeLen[pgwCh->nPCMIndex] * 60;
			}

			if (dwTimeMinSrc >= monthtalktimeLen && pgwCh->bTalked == TRUE)   //超过限定时长 并且通话过的
			{
				//当超时时，呼叫的时间计为限定时长
				if (g_globalrule.nMonTalkTimeMode == 0)   //按分钟计时
				{
					dwTimeMinSrc = g_globalrule.nPcmMonthtalktimeLen[pgwCh->nPCMIndex];
					wsprintf(pcmTalkTimeMin, "pcmTalkTimeMin%d", pgwCh->nPCMIndex);
					wsprintf(szTimeMin, "%d", dwTimeMinSrc);
					WritePrivateProfileString(szSectionName,pcmTalkTimeMin,szTimeMin,SMG_PCMTALKTIME_FILE);
				}
				else if (g_globalrule.nMonTalkTimeMode == 1)
				{
					dwTimeMinSrc = g_globalrule.nPcmMonthtalktimeLen[pgwCh->nPCMIndex] * 60;
					wsprintf(pcmTalkTimeSec, "pcmTalkTimeSec%d", pgwCh->nPCMIndex);
					wsprintf(szTimeMin, "%d", dwTimeMinSrc);
					WritePrivateProfileString(szSectionName,pcmTalkTimeSec,szTimeMin,SMG_PCMTALKTIME_FILE);
				}
			
				wsprintf(pcmEnableTalkTime, "EnableTalkTime%d", pgwCh->nPCMIndex);
				WritePrivateProfileString(szSectionName, pcmEnableTalkTime, "1", SMG_PCMTALKTIME_FILE);
				g_globalrule.nPcmEnableTalkTime[pgwCh->nPCMIndex] = 1;

				/* PCM中继组是否限定时长超时 */
				getPcmGroupEnableTalkTimeOver(pgwCh); 
			}
			fWriteCfgA(SMG_PCMTALKTIME_FILE);
		}
#endif
		////////////////////////////////////////////////////////////

		pgwBindCh = GetGwCh(pgwCh->nBindCh);
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		pgwCh->nFinalRsn = CNT_NorStit;
		g_nCurUsedDGTCh--;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		memset(pgwCh->szCall_ID, 0, sizeof(pgwCh->szCall_ID));
		memset(pgwCh->szUsertoUserInfo, 0, sizeof(pgwCh->szUsertoUserInfo));
		memset(&pgwCh->StartTime,0,sizeof(struct timeval));
		memset(&pgwCh->EndTime,0,sizeof(struct timeval));
		memset(pgwCh->PickupTime,0,sizeof(pgwCh->PickupTime));
		memset(pgwCh->RingTime,0,sizeof(pgwCh->RingTime));
		memset(pgwCh->BeginTime,0,sizeof(pgwCh->BeginTime));
		memset(pgwCh->postRes,0,sizeof(pgwCh->postRes));
		pgwCh->nIsLoadCallCtl = 0;
		memset(&pgwCh->stShStartTime,0,sizeof(struct timeval));
		memset(&pgwCh->stShEndTime,0,sizeof(struct timeval));
		memset(pgwCh->szFunctionCode,0,sizeof(pgwCh->szFunctionCode));

		CtiSetHangupRzn(pgwCh->nCh, pgwCh->nHangupRzn, pgwCh->nShaihaoResult);
		pgwCh->nHangupRzn = 0;
		ClearMatchStat(pgwCh->nCh);
		pgwCh->nDialCheckIndex = 0;
		pgwCh->nPendingReason = -1;
		pgwCh->nAutoDialFailureReason = -1;
		pgwCh->nReleaseReason = -1;
		pgwCh->nCallRoleChange = 0;
		pgwCh->bIsRefer = false;
		pgwCh->bChPreferenced = FALSE;
		if(g_PcmgroupOrNot > 0)
		{
			nPcm = pgwCh->nGroupIndex;//使用PCM中继组DS-58588
		}
		else
		{
			nPcm = GetPcmByCh(pgwCh->nCh);
		}
		if(pgwCh->nCallerPoolPos != -1)
		{
			ReleaseCallerIDResource(pgwCh->sztmpCallerId,&g_CallerInfo_IP2Tel,nPcm,pgwCh->nCallerPoolPos);
			pgwCh->nCallerPoolPos = -1;
		}
		memset(pgwCh->sztmpCallerId,0,sizeof(pgwCh->sztmpCallerId));
		memset(pgwCh->szOriginalCallerID,0,sizeof(pgwCh->szOriginalCallerID));
		memset(pgwCh->szOriginalCalledID,0,sizeof(pgwCh->szOriginalCalledID));
		memset(pgwCh->szCallerID,0,sizeof(pgwCh->szCallerID));
		memset(pgwCh->szCalledID,0,sizeof(pgwCh->szCalledID));

		pgwCh->dwTalkingTime = 0;
		pgwCh->bTalked = FALSE;
		pgwCh->nRcvIsupCpgTimes = 0;
		pgwCh->bIsRecordszResult = false;   //初始化false;
		pgwCh->nBlkFinInfo = 0;
		pgwCh->bSetPTT = FALSE;
		pgwCh->dwSetPttTime = 0;
		
		//+++START+++added by ym for OS-5919 客户询问CDR 2015/01/21
		if (g_bEnableCDR && !g_bCDRMode)
		{
			PCDRINFO pCdrInfo = NULL;
			iter2 = g_cdrInfo.find(pgwCh->nCh);
			if (iter2 != g_cdrInfo.end())
			{
				pCdrInfo = (PCDRINFO)iter2->second;
				SYSTEMTIME st;
				GetLocalTime(&st);
				sprintf(pCdrInfo->szEndTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
					st.wYear,
					st.wMonth,
					st.wDay,
					st.wHour,
					st.wMinute,
					st.wSecond,
					st.wMilliseconds);
				char tmp[256] = { 0 };
#if !defined(SBC_500)
				if(hasHangupDir > 0 && addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(hasHangupDir > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir,pCdrInfo->HangupDir,pCdrInfo->szHangupReason);
				}
				else if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szCallDir, pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%d.%d\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->nPcm, pCdrInfo->nTs, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szCallDir, pCdrInfo->szHangupReason);
				}
#else
				if(addIPv4Address > 0)
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"lan1:%s,lan2:%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, g_globalrule.szLocalIpArray[0], g_globalrule.szLocalIpArray[1], pCdrInfo->szHangupReason);
				}
				else
				{
					sprintf(tmp, "\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\",\"%s\"\r\n", pCdrInfo->szStartTime,
					pCdrInfo->szEndTime, pCdrInfo->szCallDuration, pCdrInfo->szCallingNum, pCdrInfo->szDialedNum, pCdrInfo->szIncomingCallleg,
					pCdrInfo->szOutgoingCallleg, pCdrInfo->szDnis, pCdrInfo->szQuene, pCdrInfo->szHangupReason);
				}
#endif
				delete pCdrInfo;
				g_cdrInfo.erase(iter2);

#ifdef SMG3064_MO
				struct sockaddr_in addr;
				char tmpCdr[1024] ={0};
				memset(&addr, 0, sizeof(addr));
				addr.sin_addr.s_addr = inet_addr(g_sz3064frAddr);
				addr.sin_port = htons(g_nLocalPort); //服务端口
				addr.sin_family = AF_INET;
				snprintf(tmpCdr, sizeof(tmpCdr), "%s:%s",CDRFLG,tmp);
				sendto(g_skCtrl, tmpCdr, strlen(tmpCdr)+1,
							0, (struct sockaddr*)&addr, sizeof(struct sockaddr_in));
#else
				string tmpCdr = tmp;
				g_cdrbuf.push_back(tmpCdr);
#endif

			}
		}
		//+++END+++added by ym for OS-5919 客户询问CDR 2015/01/21

		NextStat(__LINE__,pgwCh,GWS_WAIT_TO_IDLE);
		CtiSetPTT(pgwCh->nCh, 1);
		CtiSendTone(pgwCh->nCh, 3);
		//NextStat(__LINE__,pgwCh,GWS_IDLE);	//EM通道直接进入idle
		break;
	default:
		break;
	}	
}

//数字通道开启接收DTMF
void DGTEnableRxDtmf(bool bRun)
{
	for (int i = MAX_SIP_TRUNKS; i < g_nMaxCh; i++)
	{
		CtiEnableRxDtmf(i, bRun);
	}
}

//驱动上报FXS通道状态改变
void FXSChStateChange(int nCh,int nState)
{
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
	PGWCH pgwBindCh = NULL;
	if(pgwCh == NULL) return ;
	switch(nState)
	{
	case CTI_CALL_UNAVAILABLE:	//通道状态不可用
		//pgwCh->nState = GWS_UNUSABLE;	//以上情况通道都不可用
		NextStat(__LINE__,pgwCh,GWS_UNUSABLE);
		//这一步不进入到GWS_IN_CALL_FINISHED是因为通道已经不可用了
		//没有跳转功能

		//do 通道状态清理
		//...
		//绑定通道跑到需要清理的状态
		if(pgwCh->nBindCh != -1)
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh != NULL)
			{
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		break;
	case CTI_CALL_PICKUPED:	//摘机
		if(pgwCh->nBindCh == -1 && pgwCh->nCallDir == -1)
		{//如果没有绑定其他通道，说明外线摘机是用来外呼的，
			//那此时FXS对应的应该是呼入
			CtiSendTone(pgwCh->nCh,0);	//先发拨号音
			NextStat(__LINE__,pgwCh,GWS_IN_CALL_IN);
			NextCallDir(__LINE__,pgwCh,CALL_IN);
		}
		else if(pgwCh->nCallDir != -1)
		{//否则，那么摘机就是外形作为呼入接听的
			//那此时FXS对应的应该是呼出
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{//啥情况？
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			CtiStopRing(pgwCh->nCh);	//停止振铃
			g_tdmports[pgwCh->nPortIndex].bFLashing = FALSE;
			NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_PICKUP);
			NextStat(__LINE__,pgwCh,GWS_OUT_CONNECTED);

			//呼叫成功数在这里计算
			CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Success,pgwCh->nCh);
		}
		else
		{//还有这种异常？代码有问题，写出错日志

		}
		break;
	case CTI_CALL_STANDBY:	//空闲
		CtiStopSendTone(pgwCh->nCh);	//进入空闲时先停止放音是应该的
		//如果是在拍叉簧过程中挂机，则需要重新进入振铃状态
		if(pgwCh->nState >= GWS_OUT_CALLFLASH && pgwCh->nState <= GWS_OUT_FLASH_RESULT_STEP2)
		{
			//如果是拍叉簧失败，则要振铃
			if(!g_tdmports[pgwCh->nPortIndex].bFlashSuccessed)
			{
				NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
				break;
			}
			else
			{//成功的话可以挂机了
			}

		}
		//如果是呼入端进入空闲，也有可能是因为主叫挂机造成的
		if(pgwCh->nCallDir != -1)
		{
			if(pgwCh->nState != GWS_IDLE
				&& pgwCh->nState != GWS_CALL_CLEAR
				&& pgwCh->nState != GWS_CALL_FINISHED
				&& pgwCh->nState != GWS_UNUSABLE
				)
			{
				pgwCh->nFinRsn = FIN_RSN_STATE_IDLE;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			}
		}

		break;
	default:
		break;
	}
}

//FXS通道作为呼入时的具体处理
void FXSHandleCallInCh(PGWCH pgwCh)
{
	PGWCH pgwBindCh = NULL;
	int nDialRslt = 0;
	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:	break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_IN_CALL_IN:	//有呼叫呼入，需要绑定呼出通道呼出
		{
			bool bDstIsGroup = FALSE;
			int nDstGroup;
			int nSrcGroup;
			bool bSrcIsGroup;
			int nLineType = LINE_TYPE_TDM;
			char szTmpCallerId[256];
			char szTmpCalledId[256];
			char szMatchDial[256] = {0};
			int nCallOutCh = -1;
			PTDMPORT ptdmPort = (PTDMPORT)&g_tdmports[pgwCh->nPortIndex];
			struct matching_message dial_match_msg;
			pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
			//自动拨号
			if(strlen(g_tdmports[pgwCh->nPortIndex].szAutoDialNum) > 0 
				&& strlen(pgwCh->szCalledId) <= 0
				&& pgwCh->nDialTime >= g_tdmports[pgwCh->nPortIndex].nTimeForAutoDial * 1000
				)
			{
				if((nDialRslt = MatchPrefixPacking(g_nDialRuleIndex,g_nDialTimeOutRuleIndex,
									pgwCh->nCh,
									g_tdmports[pgwCh->nPortIndex].szAutoDialNum,
									0xffffffff,
									szMatchDial,
									&dial_match_msg
									)) != 2) 
				{
					pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;				
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;
				}
				strcpy(pgwCh->szCalledId,g_tdmports[pgwCh->nPortIndex].szAutoDialNum);
			}
			//收号规则过滤
			//如果完全不匹配
			else if((nDialRslt = CheckDialDigit(	pgwCh,
													pgwCh->szCalledId,
													pgwCh->nDialTime,
													szMatchDial,
													&dial_match_msg
													)) <= 0) 
			{
				pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			//如果匹配，但还没收全
			if(nDialRslt == 1) break;
			strcpy(pgwCh->szCalledId,szMatchDial);
			if(ptdmPort->nGroupIndex != -1)
			{
				nSrcGroup = ptdmPort->nGroupIndex;
				bSrcIsGroup = true;
			}
			else
			{
				pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}
			strcpy(pgwCh->szCallerId,g_tdmports[pgwCh->nPortIndex].szUserName);
			//路由规则与号码变换规则，按配置顺序执行
			if(g_globalrule.nTelToIPFirstRule == ROUTE_FIRST)
			{
				strcpy(szTmpCallerId,pgwCh->szCallerId);
				strcpy(szTmpCalledId,pgwCh->szCalledId);
			}
			else
			{
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwCh->szCallerId,pgwCh->szCalledId,"",
										szTmpCallerId,DIR_CALLER,nLineType,FALSE);
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwCh->szCallerId,pgwCh->szCalledId,"",
										szTmpCalledId,DIR_CALLEE,nLineType,FALSE);
			}
			if((RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,"",
					&nDstGroup,&bDstIsGroup,nLineType,NULL
					)) == -1)
			{//路由失败
				//如果有注册的，也可以用注册号码呼呼看
				if( bSrcIsGroup && g_tdmgroups[nSrcGroup].nRegId > 0
					|| !bSrcIsGroup && g_tdmports[nSrcGroup].nRegId > 0
					)
				{
					bDstIsGroup = true;
				}
				else
				{
					pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;	
				}
			}
			if((nCallOutCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}
			pgwBindCh = GetGwCh(nCallOutCh);
			if(bDstIsGroup) pgwBindCh->nRemoteId = -1;
			else pgwBindCh->nRemoteId = nDstGroup;
			pgwCh->nBindCh = pgwBindCh->nCh;
			pgwBindCh->nBindCh = pgwCh->nCh;
			NextCallDir(__LINE__,pgwBindCh,CALL_OUT);

			NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
			NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CALL);
		}

		break;
	case GWS_IN_WAIT_OUT_CALL: break;	//等待呼出端呼叫结果，此时呼入端不用干任何事
	case GWS_IN_SEND_RING:		//呼入端需要发送振铃消息
		//各个通道按照自己的通道类型来回复
		CtiSendTone(pgwCh->nCh,2);//发送回铃音
		//pgwCh->nState = GWS_IN_WAIT_OUT_CONNECT;
		NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
		break;
	case GWS_IN_WAIT_OUT_CONNECT: break;//等待呼出端的被叫端摘机，此时呼入端不用干任何事
	case GWS_IN_SEND_PICKUP:	//呼入端需要发送摘机消息
		//各个通道按照自己的通道类型来回复
		//除模拟通道外，其他通道调用SsmPickup即可
		//pgwCh->nState = GWS_IN_CONNECTED;
		CtiStopSendTone(pgwCh->nCh);
		CtiTalkWith(pgwCh->nCh,pgwCh->nBindCh);
		NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);
		break;
	case GWS_IN_CONNECTED: break;	//通道进入通话中，此时呼入端不用干任何事
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
			{
				//如果呼出端此时处在外呼或等待振铃的状态，则认为noanswer
				if(pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
					|| pgwBindCh->nState == GWS_OUT_WAIT_CALL_RESULT
					)
				{
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoAnswer,pgwCh->nCh);
				}
				SetSIPHangupRzn(pgwCh);
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);

			}
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
		CtiStopTalkWith(pgwCh->nCh,pgwCh->nBindCh);
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		CtiStopSendTone(pgwCh->nCh);
		ClearMatchStat(pgwCh->nCh);
		pgwCh->nDialTime = 0;
		memset(pgwCh->szFlashId,0,sizeof(pgwCh->szFlashId));
		pgwCh->nDialCheckIndex = 0;
		//如果没挂机，则不能进入空闲状态
		if(CtiGetChState(pgwCh->nCh) == CTI_CALL_PICKUPED) 
		{
			CtiSendTone(pgwCh->nCh,3);
			NextStat(__LINE__,pgwCh,GWS_FXS_WAIT_HANGUP);
			break;
		}
		if(g_tdmports[pgwCh->nPortIndex].nCallWaiter >= 0)
		{
			pgwBindCh = GetGwCh(g_tdmports[pgwCh->nPortIndex].nCallWaiter);
			if(pgwBindCh->bCallWaiting && pgwBindCh->nBindCh == pgwCh->nCh)
			{//将等待的呼叫接入
				pgwCh->nBindCh = pgwBindCh->nCh;
				g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
				NextCallDir(__LINE__,pgwCh,CALL_OUT);
				NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
				break;
			}
			else
			{//可能等待的呼叫自己已经释放掉了
				g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
			}
		}

		NextStat(__LINE__,pgwCh,GWS_IDLE);
	case GWS_FXS_WAIT_HANGUP:
		if(CtiGetChState(pgwCh->nState) == CTI_CALL_STANDBY)
		{
			if(g_tdmports[pgwCh->nPortIndex].nCallWaiter >= 0)
			{
				pgwBindCh = GetGwCh(g_tdmports[pgwCh->nPortIndex].nCallWaiter);
				if(pgwBindCh->bCallWaiting && pgwBindCh->nBindCh == pgwCh->nCh)
				{//将等待的呼叫接入
					pgwCh->nBindCh = pgwBindCh->nCh;
					g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
					NextCallDir(__LINE__,pgwCh,CALL_OUT);
					NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
					break;
				}
				else
				{//可能等待的呼叫自己已经释放掉了
					g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
				}
			}			
			NextStat(__LINE__,pgwCh,GWS_IDLE);		
		}
		break;//傻等，等待话机挂机		
	default:
		break;
	}
}

//FXS通道作为呼出时的具体处理
void FXSHandleCallOutCh(PGWCH pgwCh)
{
	PGWCH pgwBindCh = NULL;
	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:	break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_OUT_MAKE_CALL:	//呼出阶段，进行拨号
		{
			int nSrcGroup;
			bool bSrcIsGroup;
			int nLineType = LINE_TYPE_TDM;
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwBindCh,GWS_CALL_FINISHED);
				break;
			}
			if(pgwBindCh->nChType == CTI_SIP_CH) nLineType = LINE_TYPE_IP;
			AnalyzeCallInInfo(pgwBindCh,&nSrcGroup,&bSrcIsGroup);
			TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
								pgwCh->szCallerId,DIR_CALLER,nLineType,FALSE
								);
			TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
								pgwCh->szCalledId,DIR_CALLEE,nLineType,FALSE
								);

			//先设置本端号码
			CtiSetTxCallerId(pgwCh->nCh,pgwCh->szCallerId,"");
			//进行远端呼叫
			if(g_tdmports[pgwCh->nPortIndex].bPermissionCallerId)
				CtiStartRingWithCIDStr(pgwCh->nCh,pgwCh->szCallerId,
					strlen(pgwCh->szCallerId),1000);	//发送振铃音并附带发送主叫号码
			else
				CtiStartRing(pgwCh->nCh);

			NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CONNECT);
			if(g_tdmports[pgwCh->nPortIndex].bFLashing) break;	//如果是拍叉簧转过来的，不需理睬
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
			{
				if(pgwBindCh->bCallWaiting)
					NextStat(__LINE__,pgwBindCh,GWS_IN_WAIT_OUT_CONNECT);
				else
					NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_RING);
			}
		}
		break;
	case GWS_OUT_WAIT_CALL_RESULT: break;	//呼出端等待呼叫结果，此时呼出端不用干任何事
	case GWS_OUT_WAIT_CONNECT:break;	

	case GWS_OUT_CONNECTED: break;
	case GWS_OUT_CALLFLASH://拍叉簧处理逻辑
		{
			int nDialRslt;
			char szSIPCalledId[256];	//用来存放转换成SIP外呼URL的
			char szMatchDial[256] = {0};
			struct matching_message dial_match_msg;
			memset(&dial_match_msg, 0, sizeof(struct matching_message));
			g_tdmports[pgwCh->nPortIndex].bFLashing = TRUE;
			pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
			//如果完全不匹配
			if((nDialRslt = CheckDialDigit(		pgwCh,
												pgwCh->szFlashId,
												pgwCh->nDialTime,
												szMatchDial,
												&dial_match_msg)) <= 0) 
			{//发送忙音
				g_tdmports[pgwCh->nPortIndex].bFlashSuccessed = FALSE;
				NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP1);
				memset(pgwCh->szFlashId,0,sizeof(pgwCh->szFlashId));
				break;
			}
			//如果匹配，但还没收全
			if(nDialRslt == 1) break;
			strcpy(pgwCh->szFlashId,szMatchDial);
			if(GetSIPCalledId(pgwCh,pgwCh->szCallerId,pgwCh->szFlashId,szSIPCalledId) == -1)
			{//路由失败
				g_tdmports[pgwCh->nPortIndex].bFlashSuccessed = FALSE;
				NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP1);
				break;		
			}
			
			if(CtiIpInitiateTransfer(pgwCh->nBindCh,szSIPCalledId) == -1)
			{
				g_tdmports[pgwCh->nPortIndex].bFlashSuccessed = FALSE;
				NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP1);
				break;
			}
			g_tdmports[pgwCh->nPortIndex].bFlashSuccessed = TRUE;
			//清理拍叉缓冲区
			memset(pgwCh->szFlashId,0,sizeof(pgwCh->szFlashId));
			NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP1);
			break;
		}
	case GWS_OUT_FLASH_RESULT_STEP1:
		if(g_tdmports[pgwCh->nPortIndex].bFlashSuccessed)
		{//获取远端信息
			int nReferRslt = CtiSipGetReferStatus(pgwCh->nBindCh);
			if(nReferRslt == 2)
			{
				CtiSendTone(pgwCh->nCh,2);
				NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP2);
			}
			else if(nReferRslt == 4 || nReferRslt == 40 
				|| nReferRslt == 3)	//这个挺特殊，对方都已经摘机了，那当然要挂掉喽
			{
				CtiSendTone(pgwCh->nCh,3);
				NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP2);
			}
		}
		else
		{//发送忙音
			CtiSendTone(pgwCh->nCh,3);
			NextStat(__LINE__,pgwCh,GWS_OUT_FLASH_RESULT_STEP2);
		}		
		break;
	case GWS_OUT_FLASH_RESULT_STEP2:
		break;
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
			{
				//无应答
				if(pgwCh->nPreState == GWS_OUT_WAIT_CALL_RESULT
					|| pgwCh->nPreState == GWS_OUT_WAIT_CONNECT)
				{
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
				}
				SetSIPHangupRzn(pgwCh);
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));

		CtiStopSendTone(pgwCh->nCh);
		ClearMatchStat(pgwCh->nCh);
		pgwCh->nDialTime = 0;
		memset(pgwCh->szFlashId,0,sizeof(pgwCh->szFlashId));
		pgwCh->nDialCheckIndex = 0;
		g_tdmports[pgwCh->nPortIndex].bFLashing = FALSE;
		//如果没挂机，则不能进入空闲状态
		if(CtiGetChState(pgwCh->nCh) == CTI_CALL_PICKUPED) 
		{
			CtiSendTone(pgwCh->nCh,3);
			NextStat(__LINE__,pgwCh,GWS_FXS_WAIT_HANGUP);
			break;
		}
		if(g_tdmports[pgwCh->nPortIndex].nCallWaiter >= 0)
		{
			pgwBindCh = GetGwCh(g_tdmports[pgwCh->nPortIndex].nCallWaiter);
			if(pgwBindCh->bCallWaiting && pgwBindCh->nBindCh == pgwCh->nCh)
			{//将等待的呼叫接入
				pgwCh->nBindCh = pgwBindCh->nCh;
				g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
				NextCallDir(__LINE__,pgwCh,CALL_OUT);
				NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
				break;
			}
			else
			{//可能等待的呼叫自己已经释放掉了
				g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
			}
		}

		NextStat(__LINE__,pgwCh,GWS_IDLE);
		break;
	case GWS_FXS_WAIT_HANGUP:
		if(CtiGetChState(pgwCh->nState) == CTI_CALL_STANDBY)
		{
			if(g_tdmports[pgwCh->nPortIndex].nCallWaiter >= 0)
			{
				pgwBindCh = GetGwCh(g_tdmports[pgwCh->nPortIndex].nCallWaiter);
				if(pgwBindCh->bCallWaiting && pgwBindCh->nBindCh == pgwCh->nCh)
				{//将等待的呼叫接入
					pgwCh->nBindCh = pgwBindCh->nCh;
					g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
					NextCallDir(__LINE__,pgwCh,CALL_OUT);
					NextStat(__LINE__,pgwCh,GWS_OUT_MAKE_CALL);
					break;
				}
				else
				{//可能等待的呼叫自己已经释放掉了
					g_tdmports[pgwCh->nPortIndex].nCallWaiter = -1;
				}
			}
			memset(pgwCh->szFlashId,0,sizeof(pgwCh->szFlashId));
			NextStat(__LINE__,pgwCh,GWS_IDLE);
		}
		break;//傻等，等待话机挂机
	default:
		break;
	}	
}

//驱动上报FXO通道状态改变
void FXOChStateChange(int nCh,int nState)
{
	PGWCH pgwCh = GetGwCh(nCh);	//根据驱动通道号获取对应的网关通道
	PGWCH pgwBindCh = NULL;
	if(pgwCh == NULL) return ;
	switch(nState)
	{
	case CTI_CALL_UNAVAILABLE:
		//pgwCh->nState = GWS_UNUSABLE;	//以上情况通道都不可用
		NextStat(__LINE__,pgwCh,GWS_UNUSABLE);
		//这一步不进入到GWS_IN_CALL_FINISHED是因为通道已经不可用了
		//没有跳转功能

		//do 通道状态清理
		//...
		//绑定通道跑到需要清理的状态
		if(pgwCh->nBindCh != -1)
		{
			pgwBindCh = GetGwCh(pgwCh->nBindCh);
			if(pgwBindCh != NULL)
			{
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		break;
	case CTI_CALL_PENDING:	//通道挂起，需要判断原因
		if(CtiGetPendingReason(nCh) == CTI_ANALOGOUT_ECHO_NOVOICE)
		{//去话呼叫：检测到回铃音后，线路上保持静默，
			//驱动程序无法判别被叫是否摘机

			//pgwCh->nState = GWS_OUT_CALL_CONNECT;
			//这种情况需特殊处理，暂时还不知道该咋办
			break;
		}
		else
		{
			//其他状态的通道挂起，需要到CALL_FINISHED状态，
			//看看是否有绑定的通道也需要清理
			pgwCh->nFinRsn = FIN_RSN_STATE_PENDING;
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			break;	
		}
	case CTI_CALL_WAIT_REMOTE_PICKUP:
		//毫无疑问这是呼出端的状态
		if(pgwCh->nCallDir != CALL_OUT)
		{
			//is something wrong?
			//补救
			break;
		}
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
		{//啥情况？
			pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
			NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			break;
		}
		NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_RING);
		NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CONNECT);
		break;
	case CTI_CALL_TALKING:	//进入通话中
		if(pgwCh->nCallDir == CALL_OUT)
		{
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{//啥情况？
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			NextStat(__LINE__,pgwBindCh,GWS_IN_SEND_PICKUP);
			NextStat(__LINE__,pgwCh,GWS_OUT_CONNECTED);
			//呼叫成功数在这里计算
			CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_Success,pgwCh->nCh);
		}
		break;
	case CTI_CALL_STANDBY:	//空闲
		//如果是呼入端进入空闲，也有可能是因为主叫挂机造成的
		if(pgwCh->nCallDir == CALL_IN)
		{
			if(pgwCh->nState != GWS_IDLE
				&& pgwCh->nState != GWS_CALL_CLEAR
				&& pgwCh->nState != GWS_CALL_FINISHED
				&& pgwCh->nState != GWS_UNUSABLE
				)
			{
				pgwCh->nFinRsn = FIN_RSN_STATE_IDLE;
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
			}
		}
		//被叫端进入空闲只能是自己调用hangup，不用处理
		break;
	case CTI_CALL_RINGING:	//振铃，说明有呼入
		if(pgwCh->nBindCh == -1 && pgwCh->nCallDir == -1)
		{//如果没有绑定其他通道，
			//那此时FXO对应的应该是呼入
			NextStat(__LINE__,pgwCh,GWS_IN_CALL_IN);
			NextCallDir(__LINE__,pgwCh,CALL_IN);
		}
		break;
	default:
		break;
	}
}

//FXS通道作为呼入时的具体处理
void FXOHandleCallInCh(PGWCH pgwCh)
{
	PGWCH pgwBindCh = NULL;
	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:	break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_IN_CALL_IN:	//有呼叫呼入，需要绑定呼出通道呼出
		{
			bool bDstIsGroup = FALSE;
			int nDstGroup;
			int nSrcGroup;
			bool bSrcIsGroup;
			int nLineType = LINE_TYPE_TDM;
			char szTmpCallerId[256];
			char szTmpCalledId[256];
			char szMatchDial[256] = {0};
			int nCallOutCh = -1;
			PTDMPORT ptdmPort = (PTDMPORT)&g_tdmports[pgwCh->nPortIndex];
			int nDialRslt;
			struct matching_message dial_match_msg;
			pgwCh->nDialTime += CTI_TIME_PERIOD_S*PROCESS_COUNT;
			strcpy(pgwCh->szCalledId,ptdmPort->szUserName);
			//收号规则过滤
			//如果完全不匹配
			if((nDialRslt = MatchPrefixPacking(g_nDialRuleIndex,
												g_nDialTimeOutRuleIndex,
												pgwCh->nCh,
												pgwCh->szCalledId,
												pgwCh->nDialTime,
												szMatchDial,
												&dial_match_msg)) <= 0) 
			{
				pgwCh->nFinRsn = FIN_RSN_MATCH_DIALDIGIT_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}
			//如果匹配，但还没收全
			if(nDialRslt == 1) break;
			strcpy(pgwCh->szCalledId,szMatchDial);
			if(ptdmPort->nGroupIndex != -1)
			{
				nSrcGroup = ptdmPort->nGroupIndex;
				bSrcIsGroup = true;
			}
			else
			{
				pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}
			strcpy(pgwCh->szCalledId,g_tdmports[pgwCh->nPortIndex].szUserName);
			//路由规则与号码变换规则，按配置顺序执行
			if(g_globalrule.nTelToIPFirstRule == ROUTE_FIRST)
			{
				strcpy(szTmpCallerId,pgwCh->szCallerId);
				strcpy(szTmpCalledId,pgwCh->szCalledId);
			}
			else
			{
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwCh->szCallerId,pgwCh->szCalledId,"",
										szTmpCallerId,DIR_CALLER,nLineType,FALSE);
				TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
										pgwCh->szCallerId,pgwCh->szCalledId,"",
										szTmpCalledId,DIR_CALLEE,nLineType,FALSE);
			}
			if((RouteRule(nSrcGroup,bSrcIsGroup,szTmpCallerId,szTmpCalledId,"",
					&nDstGroup,&bDstIsGroup,nLineType,NULL
					)) == -1)
			{//路由失败
				//如果有注册的，也可以用注册号码呼呼看
				if( bSrcIsGroup && g_tdmgroups[nSrcGroup].nRegId > 0
					|| !bSrcIsGroup && g_tdmports[nSrcGroup].nRegId > 0
					)
				{
					bDstIsGroup = true;
				}
				else
				{
					pgwCh->nFinRsn = FIN_RSN_ROUTE_FAILED;
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_RouteFailed,pgwCh->nCh);
					NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
					break;	
				}	
			}
			if((nCallOutCh = CtiSearchIdleCallOutCh(0x100,0)) == -1)
			{
				pgwCh->nFinRsn = FIN_RSN_NO_IDLE_CH;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoResource,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;	
			}
			pgwBindCh = GetGwCh(nCallOutCh);
			if(bDstIsGroup) pgwBindCh->nRemoteId = -1;
			else pgwBindCh->nRemoteId = nDstGroup;
			pgwCh->nBindCh = pgwBindCh->nCh;
			pgwBindCh->nBindCh = pgwCh->nCh;
			NextCallDir(__LINE__,pgwBindCh,CALL_OUT);

			NextStat(__LINE__,pgwBindCh,GWS_OUT_MAKE_CALL);
			if(g_globalrule.nFXOAnsThenPickup == 1)
				CtiPickup(pgwCh->nCh);
			NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CALL);
		}
		break;
	case GWS_IN_WAIT_OUT_CALL: break;	//等待呼出端呼叫结果，此时呼入端不用干任何事
	case GWS_IN_SEND_RING:		//呼入端需要发送振铃消息
		//各个通道按照自己的通道类型来回复
		NextStat(__LINE__,pgwCh,GWS_IN_WAIT_OUT_CONNECT);
		break;
	case GWS_IN_WAIT_OUT_CONNECT: break;//等待呼出端的被叫端摘机，此时呼入端不用干任何事
	case GWS_IN_SEND_PICKUP:	//呼入端需要发送摘机消息
		//各个通道按照自己的通道类型来回复

		if(g_globalrule.nFXOAnsThenPickup != 1)
			CtiPickup(pgwCh->nCh);
		CtiTalkWith(pgwCh->nCh,pgwCh->nBindCh);
		NextStat(__LINE__,pgwCh,GWS_IN_CONNECTED);
		break;
	case GWS_IN_CONNECTED: break;	//通道进入通话中，此时呼入端不用干任何事
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
			{
				//如果IP端此时处在外呼或等待振铃的状态，则认为noanswer
				if(pgwBindCh->nState == GWS_OUT_WAIT_CONNECT
					|| pgwBindCh->nState == GWS_OUT_WAIT_CALL_RESULT
					)
				{
					CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_NoAnswer,pgwCh->nCh);
				}
				SetSIPHangupRzn(pgwCh);
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}
		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
		CtiStopTalkWith(pgwCh->nCh,pgwCh->nBindCh);
		if(g_globalrule.nFXOAnsThenPickup != 1 
			&& g_globalrule.nFxoPHTime >= 0
			&& CtiGetChState(pgwCh->nCh) == CTI_CALL_RINGING)
		{
			CtiPickup(pgwCh->nCh);
			NextStat(__LINE__,pgwCh,GWS_FXO_PICKUP_HANGUP);
			break;
		}
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		ClearMatchStat(pgwCh->nCh);
		CtiHangup(pgwCh->nCh);
		NextStat(__LINE__,pgwCh,GWS_IDLE);
		break;
	case GWS_FXO_PICKUP_HANGUP:
		if(pgwCh->dwStateLastTime < g_globalrule.nFxoPHTime) break;
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		ClearMatchStat(pgwCh->nCh);
		CtiHangup(pgwCh->nCh);
		NextStat(__LINE__,pgwCh,GWS_IDLE);		
		break;
	default:
		break;
	}
}

//FXO通道作为呼出时的具体处理
void FXOHandleCallOutCh(PGWCH pgwCh)
{
	PGWCH pgwBindCh = NULL;
	switch(pgwCh->nState)
	{
	case GWS_UNUSABLE:	break;	//不可用，不需要处理任何逻辑
	case GWS_IDLE:	break;	//空闲，不需要处理任何逻辑
	case GWS_OUT_MAKE_CALL:	//呼出阶段，进行拨号
		{
			int nSrcGroup;
			bool bSrcIsGroup;
			int nLineType = LINE_TYPE_TDM;
			if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) == NULL)
			{
				pgwCh->nFinRsn = FIN_RSN_BINDCH_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_Unknown,pgwCh->nCh);
				NextStat(__LINE__,pgwBindCh,GWS_CALL_FINISHED);
				break;
			}
			if(pgwBindCh->nChType == CTI_SIP_CH) nLineType = LINE_TYPE_IP;
			AnalyzeCallInInfo(pgwBindCh,&nSrcGroup,&bSrcIsGroup);
			TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
								pgwCh->szCallerId,DIR_CALLER,nLineType,FALSE
								);
			TranselatePhoneNo(nSrcGroup,bSrcIsGroup,
								pgwBindCh->szCallerId,pgwBindCh->szCalledId,"",
								pgwCh->szCalledId,DIR_CALLEE,nLineType,FALSE
								);

			CtiPickup(pgwCh->nCh);
			//先设置本端号码
			CtiSetTxCallerId(pgwCh->nCh,pgwCh->szCallerId,"");
			//进行远端呼叫
			if(CtiAutoDial(pgwCh->nCh,pgwCh->szCalledId) == -1)
			{//呼叫失败，啥原因？
				pgwCh->nFinRsn = FIN_RSN_DIAL_FAILED;
				CalcCallCnt(__LINE__,LINE_TYPE_TDM,CNT_DialFailed,pgwCh->nCh);
				NextStat(__LINE__,pgwCh,GWS_CALL_FINISHED);
				break;
			}

			pgwCh->nDialTime = 0;
			NextStat(__LINE__,pgwCh,GWS_OUT_WAIT_CALL_RESULT);
			break;
		}
		
	case GWS_OUT_WAIT_CALL_RESULT: break;	//呼出端等待呼叫结果，此时呼出端不用干任何事
	case GWS_OUT_WAIT_CONNECT:	break;	//呼出端振铃，需要通知呼入端发送振铃消息
	case GWS_OUT_CONNECTED: break;	//通道进入通话中，此时呼出端不用干任何事
	case GWS_CALL_FINISHED:
		//此时主要用于通知绑定的通道需要进入清理状态了
		if((pgwBindCh = GetGwCh(pgwCh->nBindCh)) != NULL)
		{//怎么会有这判断？ 就怕GWS状态与驱动状态存在不同步的情况
			if(pgwBindCh->nState != GWS_IDLE
				&& pgwBindCh->nState != GWS_CALL_CLEAR
				&& pgwBindCh->nState != GWS_UNUSABLE
				)
			{
				//无应答
				if(pgwCh->nPreState == GWS_OUT_WAIT_CALL_RESULT
					|| pgwCh->nPreState == GWS_OUT_WAIT_CONNECT)
				{
					CalcCallCnt(__LINE__,LINE_TYPE_IP,CNT_NoAnswer,pgwCh->nCh);
				}
				SetSIPHangupRzn(pgwCh);
				NextStat(__LINE__,pgwBindCh,GWS_CALL_CLEAR);
			}
		}

		NextStat(__LINE__,pgwCh,GWS_CALL_CLEAR);
		break;
	case GWS_CALL_CLEAR:	//进行各自的通道清理工作
		pgwCh->nBindCh = -1;
		pgwCh->nCallDir = -1;
		memset(pgwCh->szCalledId,0,sizeof(pgwCh->szCalledId));
		memset(pgwCh->szCallerId,0,sizeof(pgwCh->szCallerId));
		CtiHangup(pgwCh->nCh);
		ClearMatchStat(pgwCh->nCh);
		NextStat(__LINE__,pgwCh,GWS_IDLE);
		break;
	default:
		break;
	}	
}

//通过通道号获取网关通道对应的结构体
//nCh: 通道号
//返回值: 网关通道结构体，如果找不到则为NULL
PGWCH GetGwCh(int nCh)
{
	if(nCh < 0 || nCh >= g_nMaxCh || !g_pchmng) return NULL;
	return &g_pchmng[nCh];
}

//用来打印呼叫结束的原因
void DumpCallFinRsn()
{
	int nTotalCallFinRsn[32] = {0};
	char szRsn[512];
	char szRsnItem[64];
	int i,j;
	//开头
	LogWrite(LOG_INFO,"---------DUMP CALL FINISHED REASONS------------\n");
	//标题
	strcpy(szRsn,"ch ");
	for(i = FIN_RSN_STATE_IDLE; i < FIN_RSN_MAX; i++)
	{
		strcat(szRsn,"  ");
		wsprintf(szRsnItem,"%d-%s",i,g_szEnumFinRsn[i]);
		strcat(szRsn,szRsnItem);
	}
	strcat(szRsn,"\n");
	LogWrite(LOG_INFO,szRsn);
	//详细
	for(j = 0; j < g_nMaxCh; j++)
	{
		wsprintf(szRsn,"%d ",j);
		for(i = FIN_RSN_STATE_IDLE; i < FIN_RSN_MAX; i++)
		{
			strcat(szRsn,"  ");
			wsprintf(szRsnItem,"%d-%d",i,g_pchmng[j].nFinRsnCnt[i]);
			nTotalCallFinRsn[i] += g_pchmng[j].nFinRsnCnt[i];
			strcat(szRsn,szRsnItem);
		}
		strcat(szRsn,"\n");
		LogWrite(LOG_INFO,szRsn);
	}
	//总计
	strcpy(szRsn,"tt ");
	for(i = FIN_RSN_STATE_IDLE; i < FIN_RSN_MAX; i++)
	{
		strcat(szRsn,"  ");
		wsprintf(szRsnItem,"%d-%d",i,nTotalCallFinRsn[i]);
		strcat(szRsn,szRsnItem);
	}
	strcat(szRsn,"\n");
	LogWrite(LOG_INFO,szRsn);
}

//路由前发送http post给客户业务系统
void CallCtl(PGWCH pgwCh)
{
	int ret = 0;
	CURL *curl;//http post的句柄
	CURLcode res;
	char postData[512];
	char currTime[64];
	struct tm* ptm;
	char szStartTime[128];
	char callDir[16];
	string postResponseStr;
	SYSTEMTIME st;

	//HTTP报文头
	struct curl_slist* headers = NULL;

	headers = curl_slist_append(headers, "Accept:application/json");
	headers = curl_slist_append(headers, "Content-Type:application/json");
	headers = curl_slist_append(headers, "charset:utf-8");

	if(strlen(pgwCh->szCalledId) <= 0 || g_szcallCtlURL == NULL)
	{
		printf("ERROR:CalledID is null.\n");
		LogWrite(LOG_ERROR, "ERROR:CalledID is null.\n");
		strcpy(pgwCh->postRes,"no");
		return;
	}
	//初始化easy handler句柄  
	curl = curl_easy_init();
	
	if(pgwCh->nLineType == 0)
	{
		strcpy(callDir,"IP2PSTN");
	}
	else
	{
		strcpy(callDir,"PSTN2IP");
	}

	GetLocalTime(&st);
	sprintf(currTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
	st.wYear,
	st.wMonth,
	st.wDay,
	st.wHour,
	st.wMinute,
	st.wSecond,
	st.wMilliseconds);

	if(curl)
	{
		memset(postData,0,sizeof(postData));
		if(strlen(pgwCh->szCallerId) <= 0)
		{
			char tmpCallerId[8] = "unknown";
			sprintf(postData,"{\"postTime\":\"%s\",\"encryptNum\":\"%s\",\"gwSerialNum\":\"%d\",\"GateWayIP\":\"%s\",\"CallerNum\":\"%s\",\"CalledNum\":\"%s\",\"callDir\":\"%s\",\"callStartTime\":\"%s\"}",
				currTime,g_szcallCtlEncrypt,g_ngwSerialNum,g_LocalSipIP,tmpCallerId,pgwCh->szCalledId,callDir,pgwCh->BeginTime);
		}
		else
		{
			sprintf(postData,"{\"postTime\":\"%s\",\"encryptNum\":\"%s\",\"gwSerialNum\":\"%d\",\"GateWayIP\":\"%s\",\"CallerNum\":\"%s\",\"CalledNum\":\"%s\",\"callDir\":\"%s\",\"callStartTime\":\"%s\"}",
				currTime,g_szcallCtlEncrypt,g_ngwSerialNum,g_LocalSipIP,pgwCh->szCallerId,pgwCh->szCalledId,callDir,pgwCh->BeginTime);
		}

		//设置post请求的url地址  
		curl_easy_setopt(curl, CURLOPT_URL, g_szcallCtlURL);  
		//设置HTTP头  
		curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);  
		//设置发送超时时间  
		curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 5000);
		curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1); 

		//设置为非0表示本次操作为POST
		curl_easy_setopt(curl, CURLOPT_POST, 1);

		//以Unicode编码上传
		curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData);

		// 设置接收数据的处理函数和存放变量
		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteMemoryCallback);//设置回调函数
		curl_easy_setopt(curl, CURLOPT_WRITEDATA, (void *)&postResponseStr );//设置写数据

		//执行单条请求
		res = curl_easy_perform(curl);

		/* check for errors */
		if(res != CURLE_OK)
		{
    		fprintf(stderr, "http post %s failed: %s\n",g_szcallCtlURL,curl_easy_strerror(res));
    		LogWrite(LOG_ERROR, "http post %s failed: %s\n",g_szcallCtlURL,curl_easy_strerror(res));
			strcpy(pgwCh->postRes,"yes");
			if(g_nIsAllowRoute == 0)
			{//服务器出现了错误，但是web配置拒绝继续路由
				strcpy(pgwCh->postRes,"no");
			}
		}
  		else
		{
			if(!strcasecmp(postResponseStr.c_str(),"yes"))
			{
				strcpy(pgwCh->postRes,"yes");//客户业务系统接受此次通话
			}
			else
			{
				strcpy(pgwCh->postRes,"no");//客户业务系统拒绝此次通话，不再路由
				LogWrite(LOG_INFO, "httppost server reject the call at line %d\n",__LINE__);
			}
		}

		curl_slist_free_all(headers);

		//这个调用用来结束一个会话与curl_easy_init配合着用  
		curl_easy_cleanup(curl);

		//在结束libcurl使用的时候，用来对curl_global_init做的工作清理。类似于close的函数  
		curl_global_cleanup();  
	}
	
	return;
}

size_t WriteMemoryCallback(void *ptr, size_t size, size_t nmemb, void *stream)
{
    string *str = (string*)stream;
    (*str).append((char*)ptr, size*nmemb);
    return size * nmemb;
}

void tidyCDRbuf(PGWCH pgwCh)
{//整理CDR，然后post给客户的业务系统
	char currTime[64];
	char data[512];
	SYSTEMTIME st;
	struct tm* ptm;
	char szEndTime[128];
	char HangUpReason[64];//通话结束原因
	char callDir[16];//呼叫方向
	PGWCH pgwCh2;

	pgwCh2 = GetGwCh(pgwCh->nBindCh);
	if((strstr(pgwCh->szCallerId,"@") != NULL || strstr(pgwCh->szCalledId,"@")) && pgwCh2 != NULL)
	{
		strcpy(pgwCh->szCallerId,pgwCh2->szCallerId);
		strcpy(pgwCh->szCalledId,pgwCh2->szCalledId);
	}
	
	if(pgwCh->nChType == CTI_SIP_CH)
	{
		if(pgwCh->nCallDir == CALL_OUT)
				strcpy(callDir,"PSTN2IP");
			else
				strcpy(callDir,"IP2PSTN");
	}
	else
	{
		if(pgwCh->nCallDir == CALL_OUT)
			strcpy(callDir,"IP2PSTN");
		else
			strcpy(callDir,"PSTN2IP");
	}
	if(callDir == NULL)
	{
		strcpy(callDir,"unknown");
	}

	GetLocalTime(&st);//当前post CDR的时间
	sprintf(currTime, "%04u-%02u-%02u %02u:%02u:%02u:%03u",
		st.wYear,
		st.wMonth,
		st.wDay,
		st.wHour,
		st.wMinute,
		st.wSecond,
		st.wMilliseconds);
	
	//转换通话结束时间，也就是挂机时间
		ptm = localtime(&pgwCh->EndTime.tv_sec);
		snprintf(szEndTime,sizeof(szEndTime)-1,"%04d-%02d-%02d %02d:%02d:%02d:%03d",
			ptm->tm_year + 1900,
			ptm->tm_mon + 1,
			ptm->tm_mday,
			ptm->tm_hour,
			ptm->tm_min,
			ptm->tm_sec,
			(pgwCh->EndTime).tv_usec / 1000
			);

	//转换通话结束原因
	TranslateFinishReason(pgwCh->nFinalRsn,HangUpReason,0);

	memset(data,0,sizeof(data));	
	sprintf(data,"{\"postTime\":\"%s\",\"encryptNum\":\"%s\",\"gwSerialNum\":\"%d\",\"GateWayIP\":\"%s\",\"CallerNum\":\"%s\",\"CalledNum\":\"%s\",\"callDir\":\"%s\",\"callStartTime\":\"%s\",\"callRingTime\":\"%s\",\"callAnswerTime\":\"%s\",\"callEndTime\":\"%s\",\"callHangupReason\":\"%s,%s\"}",
		currTime,g_szcallCtlEncrypt,g_ngwSerialNum,g_LocalSipIP,pgwCh->szCallerId,pgwCh->szCalledId,callDir,pgwCh->BeginTime,pgwCh->RingTime,pgwCh->PickupTime,szEndTime,pgwCh->HangupDir,HangUpReason);

	string tmpdata = data;
	pthread_mutex_lock(&mutexPostEndCDR);
	g_strcallCtlCDRbuf.push_back(tmpdata);
	pthread_mutex_unlock(&mutexPostEndCDR);

	return;
}

void *httpPostHandle(void *Ch)
{//
	int nSize = 0;	
	while(1)
	{
		pthread_mutex_lock(&mutexCDRbuf);

		nSize = g_ncallCtlPGWCH.size();
		//取数据
		if(nSize > 0)
		{
			int nCh = g_ncallCtlPGWCH[0];
			g_ncallCtlPGWCH.erase(g_ncallCtlPGWCH.begin(), g_ncallCtlPGWCH.begin()+1);
			PGWCH pgwCh = (PGWCH)&g_pchmng[nCh];

			pthread_mutex_unlock(&mutexCDRbuf);

			if (pgwCh != NULL && g_nIsCallCtlAlive > 0)
			{
				CallCtl(pgwCh);
			}
			else if(pgwCh != NULL)
			{
				if(g_nIsAllowRoute == 0)
				{//服务器出现了错误，但是web配置拒绝继续路由
					strcpy(pgwCh->postRes,"no");
				}
				else
				{
					strcpy(pgwCh->postRes,"yes");
				}
			}

			usleep(1000);
		}
		else
		{
			pthread_mutex_unlock(&mutexCDRbuf);
			usleep(1000);
		}
	}
	return (void *)0;
}

int getSrcsiptrunkgroup(int channel)
{
	return SMGGetSipGroupToPhNumChange(channel);
}

void *getInviteAddrFromIpLayer(int channel)
{
	return SMGGetInviteAddrFromIpLayer(channel);
}

#endif

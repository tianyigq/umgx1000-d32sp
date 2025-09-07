typedef struct tagCFG_IPA
{//SynIPAnalyzer相关的配置项，具体的函数请对照SynIPAnalyzer配置项说明
	char szMonitorNIC[512];									//对应MonitorNIC
	char szMonitorNIC2[512];								//对应MonitorNIC2,备用的监听网卡
	char szForwardIP[32];									//用来转发RTP的IP地址
	int nForwardPort;										//用来转发RTP的端口下限
	int nMonitorType;										//对应MonitorType
	int nMonitorPtlNum;										//对应MonitorPotocolNumber
	int nMonitorPtlType[13];								//对应MonitorPotocolType
	char szMonitorPtlPorts[PTL_MAX][256];		//对应MonitorPotocolPorts
	char szMonitorPtlNSIps[PTL_MAX][512];		//对应MonitorPotocolNStationIps
	char szMonitorPtlSecPorts[PTL_MAX][256];	//对应MonitorPotocolSecPorts
	DWORD dwAuthNO;											//授权数量
	WORD wSessionHead;										//Session 头，高16位的数据，使Session存在独立
	BOOL bHasKey;
	DWORD dwRTPTimeOut;
	UCHAR ucLogLevel;	//	0:严重，系统级别的错误; 1:错误，操作或返回值不对; 
						//	2:信息，一些中间信息; 3:调试信息，可能只有开发者能看得懂
	UCHAR ucLogType;	//	0:在控制台输出; 1:在DgbView输出; 2:在文件输出
	UCHAR ucDumpIPData;	//	是否需要抓取IP包 0:不需要 1:需要
}CFG_IPA,*pCFG_IPA;

typedef struct tagIPA_CBINFO
{
	int nEventId;			//事件ID
	int nCallRef;			//会话索引，当没会话时为-1
	int nStationId;			//StationID，这个除了板卡状态外，其他事件肯定得为有效值
	DWORD dwSessionId;		//SessionId，当没Session建立时为0xFFFFFFFF
	int nTransType;			//数据传输类型 TCP/UDP
	int nPtlType;			//会话控制协议类型
	IPR_DEVENT IPRDEvent;	//D信道事件
}IPA_CBINFO,*pIPA_CBINFO;


typedef int (* pfnIPACallBack)(pIPA_CBINFO pcbInfo);
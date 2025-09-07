//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：SS1Spy.h
//摘    要：一号信令监控的消息和数据结构

typedef struct tagSS1SPY_OP
{
    BOOL  bEnHwOpSS1;
    BOOL  bEnRxR2;    //是否允许接收R2,E1下用R2
    BYTE  btRxR2;     //接收的R2值
	BOOL  bEnRxR1;		//是否允许接收R1,T1下用R1
	BOOL  bEnRxDTMF;		//是否允许接收DTMF,T1部分协议使用DTMF
	BYTE  btRxR1;		//接收的R1值
	int   nR1RcvStep;	//R1接收阶段0 第一阶段,1 第二阶段
	int   nCaller;		//标记是否为主叫,0:还未标记 1:是主叫 2:是被叫
	BYTE  btRxR1List[100];
	int   nRxR1Cnt;		//收到的r1个数
    BYTE  btRxCAS;    //接收的CAS值
    BYTE  btSigKD;    //前一个R2值(用于KD存储)
    PSS1_SPY_R2 pSs1SpyR2;    //R2数据结构缓存
    int   nRcvSs1SpyR2Cnt;  //收到的R2个数
}SS1SPY_OP, *PSS1SPY_OP;

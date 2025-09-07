//
//Copyright @2003, 杭州三汇公司 语音部
//All rights reserved.

//文件名称：Ss7Clnt.h
//摘    要：7号信令客户端处理部分的声明
//

//*******************************************************************************
// 修改记录：
// 1.   标记：wangjiang for cPCI 2003.4.23
//  增加对SHD-30/60/120A-CT/CPCI SHT-16B-CT/CPCI卡以及热插拔的支持。
//*******************************************************************************

#include "platform/compat.h"

#include "../ss7/server.impl-ss7server/MsuQueue.h"
extern "C"
{
#include "mcmmn/mFIFO.h"
}

#pragma pack()

//SS7信令链路信息定义

typedef struct tagSS7LINK
{
    UCHAR  ucLocalPcmNo;
	int		ss7_link_id;

    BOOL  bIsActive;
    BOOL  bEnL2SendMsu;

    PFIFOQUEUE pQ_L2Status; //存放从SYS(DSP)中收到的MTP2状态
    PFIFOQUEUE pQ_L2Cho;  //存放从SYS(DSP)中收到的CHO-MSU
    PFIFOQUEUE pQ_L2R;   //存放从SYS(DSP)中收到的MSU
    UCHAR  ucL2TFreeItem; //SYS中L2T队列的空余消息条数
    FIFO_QUEUE Q_C2T;
    BOOL  bQ_C2TAllocated;

    MTP2_STATUS OldMtp2Status;
    BOOL  bChangingOver; //是否正在倒换。add by wangjiang for cPCI 2003.4.23

    UCHAR  ucCnt_DllChoMsuDispatch;
    UCHAR  ucCnt_DllRcvMsuDispatch;
    UCHAR  ucCnt_DllMtp2StatusDispatch;

    FIFOMSGITEM BackStatus;//added by liuby for 双网关 05.1.5
    BOOL        bBackStatusIndex;//added by liuby for 双网关 05.2.1

	FIFO_QUEUE	Q_C2R;
	BOOL		bQ_C2RAllocated;
	
	L3CMD		L3_command;
	int			update_cmd;
	EVENT_INFO  evt_ss7_l2tol3_ind;

	int			board_ss7link_index;
}SS7LINK, *PSS7LINK;

//客户端流量控制数据结构定义

typedef struct tagCFC
{
    BOOL bEnClientSend;
    BOOL bEnMtp3SendL2Msu[MAX_SS7LINK];
}CFC, *PCFC;

// DPC信息表定义

typedef struct tagDPCLIST
{
    SPC   Dpc;    // DPC信令点编码(a.b.c)
    DWORD  dwDpc;    // DPC信令点编码(双字)

    BOOL  bMtp3OK;   // DPC信令可达(MTP3业务开通)

    BOOL  bEnL4SendMsu;  // Q_C4T流控标志
    FIFO_QUEUE Q_C4T;    // Q_C4T队列
    BOOL  bQ_C4TAllocated; // Q_C4T队列是否初始化标志

    int   nSsmGetMtp3StateEx; // 当Cfg.bApiDbg有效时调试API调用
    SPC   Opc;    // OPC信令点编码
    DWORD  dwOpc;    // OPC信令点编码(双字)

    EVENT_INFO Mtp3StateEvent; // added by xxb,for 事件驱动,2004.05.14
}DPCLIST, *PDPCLIST;

typedef struct tagSERVERINFO
{
    IP   Ip;
    UCHAR  ucIpId;
    BOOL  bMaster;
    UCHAR  ucState;
}SERVERINFO, *PSERVERINFO;

#pragma pack()

//+++start+++ added by xxh for Get Event of SsmGetMTP2Status, 2006.12.18
extern EVENT_INFO LinkMtp2StatusEvt[MAX_SS7LINK];
extern int     nSs7LinkStatus[MAX_SS7LINK];
extern int     nSsmGetSs7LinkStatus[MAX_SS7LINK];
extern int     nMaxSs7LinkStatus;
//+++end+++  added by xxh for Get Event of SsmGetMTP2Status, 2006.12.18

extern SS7LINK  Ss7Link[MAX_SS7LINK];
extern int   nMaxSs7Link;


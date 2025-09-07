//修改记录：
//1、放宽最大听众数限制，避免超过64人同时开会时会指针跑飞的BUG。标记 //add by wangjiang for fix bug 2003.4.15
//2、标记by xxh for 混合放音, 2003.6.24
//  支持16路文件混合放音监听。
//3、标记by xxh for 电话会议最大listener, 2003.6.24
//  实现电话会议最大听众数可配置

//#define MAX_LISTENER 64 //masked by wangjiang for fix bug 2003.4.15
//masked by xxh for 电话会议最大listener, 2003.6.24
//#define MAX_LISTENER 480 //add by wangjiang for fix bug 2003.4.15

#ifndef STBUS_H
#define STBUS_H

#pragma pack(1)

#if defined(linux) || defined(__linux) || defined(__linux__)
#ifndef WINAPI
#define WINAPI
#endif

#ifndef TYPEDEF_H
#define TYPEDEF_H
typedef int             BOOL;
#endif
#endif

typedef struct tagBUS_OP
{
    BOOL  bEnHwOpBus;
    BOOL  bEnHwOpSetLinkFromVlm;

    int   nST;
    int   nTs;
    int   nToBusCh;
    //+++start+++added by xxh for 混合放音, 2003.6.24
    int   nPlayST;
    int   nPlayTs;
    int   nPlayToBusCh;
    //+++end+++added by xxh for 混合放音, 2003.6.24
    int   nSpeakerVlm;
    int   nTotListener;
    //int nListenerCh[MAX_LISTENER];//masked by xxh for 电话会议最大listener, 2003.6.24
    int *  pnListenerCh; //added by xxh for 电话会议最大listener, 2003.6.24

    int   nFromSpeaker;

    int   nDefaultSpeakerVlm; //add by wangjiang for 10楼设置总线连接音量 2003.7.23

    int   nTotChS; //added by xxb, for SsmClearChBusLink, 2005.02.02
    int *  pnChS;  //added by xxb, for SsmClearChBusLink, 2005.02.02
    int   nBindCh;   //SHV卡用于变声资源， 4D 2D 用于传真资源的假绑定
    int   nToBusChForVox;  //added by xxh for support shv, 2006.8.30
}BUS_OP, *PBUS_OP;

#pragma pack()

#ifdef __cplusplus
extern "C"
{
#endif

    int WINAPI SsmGetChBusInfo(int ch, PBUS_OP* p);

#ifdef __cplusplus
}

#endif
#endif

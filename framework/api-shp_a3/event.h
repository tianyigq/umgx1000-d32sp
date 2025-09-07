#if !defined(EVENT_H__1CBCD5C7_E3D1_457d_A287_DD3F338090BC__INCLUDED_)
#define EVENT_H__1CBCD5C7_E3D1_457d_A287_DD3F338090BC__INCLUDED_
#include "shpa3api.h"
//+++START+++ added by yxh for 代码整理, 2007.07.05
/*
 添加新事件步骤参考：
  1)在“event.h\事件声明enum”添加事件声明。注：必须按递增加1顺序添加在MAX_EVENT_SIZE之前，不能插在其它事件之前(看注1 !))。
  2)在“event.cpp\nDefaultEvent[MAX_EVENT_SIZE]”添加输出默认值。
  3)修改“event.cpp\SetSsmEvent”。
  4)修改“event.cpp\GetSsmEventMode”。注：参考值为通道号的事件可不修改。
  5)修改“event.cpp\EventFilterA”。
  6)修改用户手册。
*/

//注1:事件声明enum已经放在本工程目录的shpa3api.h文件中，修改后，直接编译，VC会自动拷贝一份到interface文件夹，无需重复修改。

#ifdef OS_MSWIN
#include "windows.h"
#endif

typedef struct  _CALLBACK_MSG_INFO
{
    LPVOID lpfnCallback;
    WORD wEventCode;
    int  nReference;
    DWORD dwParam; //输出参数
    DWORD dwUser;
}CALLBACK_MSG_INFO, *PCALLBACK_MSG_INFO;

typedef struct _EVENT_INFO
{
    BOOL  bEnable;
    EVENT_SET_INFO EventSetInfo;
}EVENT_INFO, *PEVENT_INFO;

typedef struct _SSM_TIMER
{
    WORD wDelay;
    WORD fuEvent;
    DWORD dwLastCount;
    BOOL bState; //0未启用, 1启用
    EVENT_INFO  TimeEventInfo;
}SSM_TIMER, *PSSM_TIMER;

typedef struct _SSM_SIMPLEEVENT
{
    WORD   wEventCode;
    int    nReference;
    DWORD   dwParam;
    DWORD   dwUser;
    DWORD   dwSubReason;
    DWORD   dwXtraInfo;
    DWORD           dwDataLength;
    DWORD           dwEventFlag;
    LPVOID   lpfnCallback;
}SSM_SIMPLEEVENT, *PSSM_SIMPLEEVENT;


//+++START+++ added by yxh for DST EVENT, 2006.6.30
enum
{
    EVENTINTERFACETYPE_SIMPLE = 0, //EVENT_POLLING模式下事件输出结构体为MESSAGE_INFO，EVENT_CALLBACK模式下事件输出参数为回调类型LPFNEVENTCALLBACK的参数
    EVENTINTERFACETYPE_A,   //EVENT_POLLING和EVENT_CALLBACK模式下事件输出结构体为SSM_EVENT
    EVENTINTERFACETYPE_NULL,
};
//+++ END +++ added by yxh for DST EVENT, 2006.6.30

#define MAX_SSM_TIMER 128
#ifdef _EVENT_CPP
int nEventWorkMode = NO_EVENT;
//+++START+++ added by yxh for DST EVENT, 2006.6.30
int nEventInterfaceType = EVENTINTERFACETYPE_SIMPLE;
//+++ END +++ added by yxh for DST EVENT, 2006.6.30
SSM_TIMER SsmTimer[MAX_SSM_TIMER];
#else
extern int nEventWorkMode;
//+++START+++ added by yxh for DST EVENT, 2006.6.30
extern int nEventInterfaceType;
//+++ END +++ added by yxh for DST EVENT, 2006.6.30
extern SSM_TIMER SsmTimer[MAX_SSM_TIMER];
#endif
#ifdef TcNo7_EXPORTS
#define EventFilter(x,y,z)
#else
int EventFilter(WORD wEvent, int nReference, DWORD dwParam);
#endif
//+++START+++ added by yxh for DST EVENT, 2006.6.30
int EventFilterA(PSSM_SIMPLEEVENT pSimpleEvent, PUCHAR pucBuffer);
//+++ END +++ added by yxh for DST EVENT, 2006.6.30
void FreeEventRes();

#endif //!defined(EVENT_H__1CBCD5C7-E3D1-457d-A287-DD3F338090BC__INCLUDED_)

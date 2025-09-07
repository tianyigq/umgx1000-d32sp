// =======================================
// Unit   : 线程类 (KYThread.h)
// Version: 2.0.2.1 (build 2010.09.10)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYThread_H_
#define _KYThread_H_

#ifdef _WIN32
#include <process.h>
#include <windows.h>
#else
#endif
#include "KYObject.h"
#include "KYString.h"
#include "KYSyncObj.h"

// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 公共函数 */

class TThread;
class TKYThread;

// 强制终止线程(注: 适用于 TThread 继承对象, 在 Linux 版本中并自动释放线程对象)
bool  KillThread(TThread* AThread, Longword AExitCode = 0);

// 强制终止线程(注: 适用于线程 API 函数, AExitCode 在 Linux 中无效)
#ifdef _WIN32
bool  KillThread(THandle AHandle, Longword AExitCode);
#else
bool  KillThread(Longword AThreadID, Longword AExitCode);
#endif

// 关闭并释放线程
void  FreeKYThread(TKYThread* &AThread, Longword ATimeout = 5000);

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TThread - 线程类 */

class TThread
{
   // 强制终止线程函数
   friend bool    KillThread(TThread*, Longword);

   // 线程函数
#ifdef _WIN32
   static unsigned __stdcall ThreadProc(void* AThread);
#else
   static void*   ThreadProc(void* AThread);
#endif

#ifdef _WIN32
public:
   // 线程优先级
   enum TPriority {tpIdle,   tpLowest,  tpLower, tpNormal,
                   tpHigher, tpHighest, tpTimeCritical};
#endif

public:
   TThread(bool ACreateSuspended = true);
   virtual ~TThread();

   // 线程 ID
   Longword       ThreadID() const        { return FThreadID; }

   // 线程返回值, 默认值为: 0
   Longword       ReturnValue() const     { return FReturnValue; }

   // 是否线程终止时释放线程对象, 默认值为: false
   bool           FreeOnTerminate() const { return FFreeOnTerminate; }

   // 是否线程已置终止标志, 默认值为: false
   bool           Terminated() const      { return FTerminated; }

   // 是否线程已休眠, 默认值为: ACreateSuspended
   bool           Suspended() const       { return FSuspended; }

   // 是否线程已运行结束, 默认值为: false
   bool           Finished() const        { return FFinished; }

#ifdef _WIN32
   // 线程优先级, 默认值为: tpNormal
   TPriority      Priority() const;
   
   // 线程句柄
   THandle        Handle() const          { return FHandle; }
   
   // 设置线程优先级
   void           SetPriority(TPriority AValue) const;
#else
   // 设置线程优先级
   void           SetPriority(int AValue) const;

   // 设置线程运行策略
   void           SetPolicy(int AValue) const;

   // 线程运行策略
   int            Policy() const;
   
   // 线程优先级
   int            Priority() const;
   
   // 错误信息, 若创建线程成功则值为空, 否则为创建失败的错误信息
   KYString       Error() const           { return FError; }
#endif

   // 设置是否线程终止时释放线程对象
   void           SetFreeOnTerminate(bool AValue)
                  { FFreeOnTerminate = AValue; }

   // 唤醒已休眠的线程(注: 在 Linux 中, 若 ACreateSuspended == true 则第一次有效)
   void           Resume();

   // 休眠运行的线程(注: 在 Linux 中此方法无效)
   void           Suspend();

   // 设置线程终止标志
   void           Terminate();

   // 等待线程运行结束
   bool           WaitFor(Longword ATimeout = INFINITE);

   // 事件
   TNotifyEvent   OnTerminate;

protected:
   void           Return(Longword AValue) { FReturnValue = AValue; }

   virtual void   Execute() = 0;
   virtual void   DoTerminate();

private:
   Longword       FThreadID;
   Longword       FReturnValue;
   bool           FFreeOnTerminate;
   bool           FTerminated;
   bool           FSuspended;
   bool           FFinished;
#ifdef _WIN32
   THandle        FHandle;
#else
   KYString       FError;
   TKYEvent*      FNotify;
   bool           FSuspendIsDone;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYThread - 独立线程类 */

class TKYThread: public TThread
{
public:
   // 线程执行方法
   typedef Longword (TObject::*TDoExecute)(TKYThread* AThread, void* AParam);

public:
   TKYThread(TDoExecute AExecute = NULL, void* AObject = NULL,
                  void* AParam = NULL,    bool ACreateSuspended = true);

protected:
   virtual void   Execute();

private:
   TDoExecute     FExecute;
   void*          FObject;
   void*          FParam;
};

}

#endif

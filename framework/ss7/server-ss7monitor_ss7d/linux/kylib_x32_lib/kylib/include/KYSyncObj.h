// =======================================
// Unit   : 线程同步类 (KYSyncObj.h)
// Version: 2.0.1.0 (build 2010.01.28)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYSyncObj_H_
#define _KYSyncObj_H_

#ifdef _WIN32
#include <windows.h>
#else
#include <pthread.h>
#include <semaphore.h>
#endif
#include "KYObject.h"

// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 公用函数 */

#ifdef _WIN32
// 得到安全属性
LPSECURITY_ATTRIBUTES GetSecurityAttrib();
#else
// 取当前线程ID
inline Longword GetCurrentThreadID()   { return pthread_self(); }
inline Longword GetCurrentThreadId()   { return pthread_self(); }
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYCritSect - 临界区类 */

class TKYCritSect
{
public:
   TKYCritSect();
   virtual ~TKYCritSect();

   // 进入临界区, 在同一线程内可以递归调用
   void              Enter();

   // 离开临界区, 在同一线程内可以递归调用, 但离开次数必须与进入次数相同
   void              Leave();

private:
#ifdef _WIN32
   CRITICAL_SECTION  FCritSect;
#else
   pthread_mutex_t*  FCritSect;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYEvent - 事件类 */

class TKYEvent
{
public:
   // 事件复位类型 {自动, 手动, 脉冲}
   enum TResetType  {erAuto,           // 自动复位
                     erManual,         // 手动复位
                     erPulse};         // 脉冲复位

public:
   TKYEvent(const char* AName = NULL, TResetType AResetType = erAuto,
                                            bool AInitSignaled = false);
   virtual ~TKYEvent();

   // 是否有名字的事件
   bool              IsNamed() const   { return FIsNamed; }

   // 事件句柄
   THandle           Handle() const    { return FHandle; }

   // 脉冲
   void              Pulse() const;

   // 复位
   void              Reset() const;

   // 置位
   void              Set() const;

   // 等待事件
   bool              Wait(Longword ATimeout = INFINITE) const;

private:
#ifdef _WIN32
   THandle           FHandle;
#else
   sem_t*            FHandle;
#endif
   bool              FIsNamed;
   bool              FIsManual;

#ifndef _WIN32
protected:
   void              Lock() const      { FLock->Enter(); }
   void              Unlock() const    { FLock->Leave(); }
private:
   TKYCritSect*      FLock;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYSemaphore - 信号量类 */

class TKYSemaphore
{
public:
   TKYSemaphore(const char* AName = NULL, long AInitCount = 0,
                                          long AMaxCount  = 10);
   virtual ~TKYSemaphore();

   // 是否有名字的信号量
   bool              IsNamed() const   { return FIsNamed; }

   // 信号量句柄
   THandle           Handle() const { return FHandle; }

   // 等待信号量
   bool              DecCount(Longword ATimeout = INFINITE) const;

   // 信号量加 ANum
   long              IncCount(long ANum = 1) const;
   
#ifndef _WIN32
   // 信号量个数
   long              Count() const;
#endif


private:
#ifdef _WIN32
   THandle           FHandle;
#else
   sem_t*            FHandle;
#endif
   bool              FIsNamed;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYCustomMutex - 通用互斥元类 */

class TKYCustomMutex
{
public:
   TKYCustomMutex();
   virtual ~TKYCustomMutex();

   // 互斥元句柄
   virtual THandle   Handle() const = 0;

   // 试着加锁, 若成功则返回 true, 否则返回 false
   virtual bool      TryLock() const = 0;

   // 加锁, 若成功则返回 true, 否则返回 false
   virtual bool      Lock(Longword ATimeout = INFINITE) const = 0;

   // 解锁
   virtual void      Unlock() const = 0;

private:
};



// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYMutex - 互斥元类 */

class TKYMutex
{
public:
   TKYMutex(const char* AName = NULL);
   virtual ~TKYMutex();

   // 是否有名字的互斥元
   bool              IsNamed() const   { return FIsNamed; }

   // 互斥元句柄
   THandle           Handle() const    { return FMutex->Handle(); }

   // 试着加锁, 若成功则返回 true, 否则返回 false
   bool              TryLock() const   { return FMutex->TryLock(); }

   // 加锁, 若成功则返回 true, 否则返回 false
   bool              Lock(Longword ATimeout = INFINITE) const
                     { return FMutex->Lock(ATimeout); }

   // 解锁
   void              Unlock() const    { FMutex->Unlock(); }

protected:
   TKYCustomMutex*   FMutex;
   bool              FIsNamed;
};


// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYUnnamedMutex - 无名字的互斥元类 */

class TKYUnnamedMutex: public TKYCustomMutex
{
public:
   TKYUnnamedMutex();
   virtual ~TKYUnnamedMutex();
   
   // 互斥元句柄
   virtual THandle   Handle() const;
   
   // 试着加锁, 若成功则返回 true, 否则返回 false
   virtual bool      TryLock() const;
   
   // 加锁, 若成功则返回 true, 否则返回 false
   virtual bool      Lock(Longword ATimeout = INFINITE) const;
   
   // 解锁
   virtual void      Unlock() const;
   
private:
#ifdef _WIN32
   THandle  FHandle;
#else
   pthread_mutex_t*  FHandle;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYNamedMutex - 有名字的互斥元类 */

class TKYNamedMutex: public TKYCustomMutex
{
public:
   TKYNamedMutex(const char* AName = NULL);
   virtual ~TKYNamedMutex();
   
   // 互斥元句柄
   virtual THandle   Handle() const;
   
   // 试着加锁, 若成功则返回 true, 否则返回 false
   virtual bool      TryLock() const;
   
   // 加锁, 若成功则返回 true, 否则返回 false
   virtual bool      Lock(Longword ATimeout = INFINITE) const;
   
   // 解锁
   virtual void      Unlock() const;
   
private:
#ifdef _WIN32
   THandle  FHandle;
#else
   sem_t*  FHandle;
#endif
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYLockRW - 多读单写锁类 */

class TKYLockRW
{
public:
   TKYLockRW();
   virtual ~TKYLockRW();

   // 读加锁
   bool              LockRead();

   // 写加锁
   bool              LockWrite();

   // 试着读加锁
   bool              TryLockRead();

   // 试着写加锁
   bool              TryLockWrite();

   // 读解锁
   void              UnlockRead();

   // 写解锁
   void              UnlockWrite();

#ifndef _WIN32
   // 读加锁(带超时)
   bool              LockRead(Longword ATimeout);
   
   // 写加锁(带超时)
   bool              LockWrite(Longword ATimeout);
#endif

#ifdef _WIN32
private:
   inline void       SetReadSignal();
   inline void       SetWriteSignal();
private:
   TKYCritSect       FRWLock;
   TKYEvent          FReader;
   TKYEvent          FWriter;

   long              FReadingCount;
   long              FWritingCount;
   long              FWaitingReadCount;
   long              FWaitingWriteCount;
#else
private:
   pthread_rwlock_t* FRWLock;
#endif
};

}

#endif

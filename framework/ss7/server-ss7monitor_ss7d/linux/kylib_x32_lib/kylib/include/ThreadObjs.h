// =======================================
// Unit   : 线程对象单元 (ThreadObjs.h)
// Version: 2.0.1.0 (build 2010.10.11)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _ThreadObjs_H_
#define _ThreadObjs_H_

#include "KYMapObjs.h"

// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TThreadStrings - 线程字符串列表类 */

class TThreadStrings
{
private:
   // 线程字符串项
   typedef struct
   {
      KYString    Value;               // 字符串值
      Longword    LastTick;            // 最后一次的 Tick 值
   } TItem, *PItem;

   // 类型重定义
   typedef TKYMapIntKey<TItem>         TIDList;

public:
   TThreadStrings();
   virtual ~TThreadStrings();

   // 字符串列表个数
   long           Count() const        { return FItems->Count(); }   // default: 0

   // 释放字符串项的超时值(毫秒)
   Longword       Timeout() const      { return FTimeout; }          // default: 600000

   // 检查字符串项是否超时的 SetThreadString 最大调用次数
   // 即当次数达到最大值时, 检查字符串项是否已超时
   Longword       MaxTimes() const     { return FMaxTimes; }         // default: 10000

   // 当前线程的字符串值
   KYString       ThreadString() const;

   // 设置释放字符串项的超时值(毫秒)
   void           SetTimeout(Longword ATimeout)
                  { if (ATimeout >= 1000) FTimeout = ATimeout; }

   // 检查字符串项是否超时的 SetThreadString 最大调用次数
   void           SetMaxTimes(Longword AMaxTimes)
                  { FMaxTimes = AMaxTimes; }

   // 设置当前线程的字符串值
   void           SetThreadString(const KYString& AValue);

   // 清除所有项
   void           Clear();

protected:
   void           Lock() const         { FLock->Enter(); }
   void           Unlock() const       { FLock->Leave(); }

private:
   void           CheckTimeout();
   TItem*         AddItem(Longword AThreadID);

private:
   TKYCritSect*   FLock;               // 锁
   TIDList*       FItems;              // 列表
   Longword       FTimeout;            // 释放字符串项的超时值(毫秒), 默认值: 600000
   Longword       FMaxTimes;           // 检查字符串项是否超时的最大设置次数, 默认值: 10000
   Longword       FSetTimes;           // 设置线程字符串的次数

};

}

#endif

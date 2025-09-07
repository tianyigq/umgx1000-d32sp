// =======================================
// Unit   : 运行线程集类 (KYRunThreads.h)
// Version: 2.0.1.0 (build 2010.05.27)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYRunThreads_H_
#define _KYRunThreads_H_

#include "KYThread.h"
#include "KYSeqObj.h"
#include "KYHandles.h"
#include "KYMemBlock.h"

// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// 默认缓冲尺寸
const long Default_CacheSize  = 256;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYRunThread - 运行线程类 */

class TKYRunThread: public TThread
{
public:
   // 方法类型的定义
   // 注: 方法指针就象函数指针一样可以传递并调用, 只是方法指针比函数指针多需要
   //     一个方法的对象指针而已, 不同参数类型使用不同类型的方法指针
   typedef void (TObject::*TDoCustom)();
   typedef void (TObject::*TDoInt1)(long AInt);
   typedef void (TObject::*TDoInt2)(long AInt1, long AInt2);
   typedef void (TObject::*TDoStr1)(const KYString& AStr);
   typedef void (TObject::*TDoStr2)(const KYString& AStr1, const KYString& AStr2);
   typedef void (TObject::*TDoStr3)(const KYString& AStr1, const KYString& AStr2,
                                    const KYString& AStr3);
   typedef void (TObject::*TDoInt1Str1)(long AInt1, const KYString& AStr);
   typedef void (TObject::*TDoInt1Str2)(long AInt1, const KYString& AStr1,
                                                    const KYString& AStr2);
   typedef void (TObject::*TDoInt1Str3)(long AInt1, const KYString& AStr1,
                                                    const KYString& AStr2,
                                                    const KYString& AStr3);
   typedef void (TObject::*TDoInt2Str1)(long AInt1, long AInt2,
                                          const KYString& AStr);
   typedef void (TObject::*TDoInt2Str2)(long AInt1, long AInt2,
                                          const KYString& AStr1,
                                          const KYString& AStr2);
   typedef void (TObject::*TDoInt2Str3)(long AInt1, long AInt2,
                                          const KYString& AStr1,
                                          const KYString& AStr2,
                                          const KYString& AStr3);
   typedef void (TObject::*TDoFloat)(double AFloat);
   typedef void (TObject::*TDoF1Str1)(double AFloat, const KYString& AStr);
   typedef void (TObject::*TDoF1Str2)(double AFloat, const KYString& AStr1,
                                                     const KYString& AStr2);
   typedef void (TObject::*TDoF1Str3)(double AFloat, const KYString& AStr1,
                                                     const KYString& AStr2,
                                                     const KYString& AStr3);

private:
   // 方法类型
   enum TMethodType {mtCustom,   mtInt1,     mtInt2,     mtStr1,
                     mtStr2,     mtStr3,     mtInt1Str1, mtInt1Str2,
                     mtInt1Str3, mtInt2Str1, mtInt2Str2, mtInt2Str3,
                     mtFloat,    mtF1Str1,   mtF1Str2,   mtF1Str3};

   // 值项
   typedef struct
   {
      long        Int1;                // 整型值1
      long        Int2;                // 整型值1
   } TValue, *PValue;

   // 联合值项
   typedef union
   {
      TValue      V;                   // 值项
      double      Float;               // 浮点值
   } TUnionValue, *PUnionValue;

   // 方法项
   typedef struct
   {
      TMethodType Type;                // 方法类型
      TDoCustom   Method;              // 方法指针
      void*       Object;              // 方法的对象指针

      TUnionValue Value;               // 值项
      KYString*   Str1;                // 字符串1
      KYString*   Str2;                // 字符串2
      KYString*   Str3;                // 字符串3
   } TMethodItem, *PMethodItem;

public:
   TKYRunThread(long AItemNo = 0, long ACacheSize = Default_CacheSize);
   virtual ~TKYRunThread();

   // 属性
   void*          Data() const         { return FData; }          // default: NULL
   long           Count() const        { return FQueue->Count(); }// default: 0
   long           ItemNo() const       { return FItemNo; }        // default: 0
   long           RefCount() const     { return FRefCount; }      // default: 0

   // 设置属性
   void           SetData(void* AData) { FData = AData; }

   // 关闭线程, 建议 FreeKYRunThread 释放线程
   void           Close();

   // 清除队列中的所有执行方法
   void           Clear();

   // 引用计数(在 TKYRunThreads 中使用, 一般不需要调用)
   long           IncRefCount();       // 引用计算增 1
   long           DecRefCount();       // 引用计算减 1

   // 添加 TDoCustom 类型的方法到执行线程
   bool           AddOfCustom(TDoCustom AMethod, void* AObject)
                  { return Add(mtCustom, AMethod, AObject, 0, 0, "", "", ""); }

   // 添加 TDoInt1 类型的方法到执行线程
   bool           AddOfInt1(TDoInt1 AMethod, void* AObject, long AInt)
                  { return Add(mtInt1, (TDoCustom)AMethod, AObject,
                                       AInt, 0, "", "", ""); }

   // 添加 TDoInt2 类型的方法到执行线程
   bool           AddOfInt2(TDoInt2 AMethod, void* AObject, long AInt1, long AInt2)
                  { return Add(mtInt2, (TDoCustom)AMethod, AObject,
                                       AInt1, AInt2, "", "", ""); }

   // 添加 TDoStr1 类型的方法到执行线程
   bool           AddOfStr1(TDoStr1 AMethod, void* AObject, const KYString& AStr)
                  { return Add(mtStr1, (TDoCustom)AMethod, AObject,
                                       0, 0, AStr, "", ""); }

   // 添加 TDoStr2 类型的方法到执行线程
   bool           AddOfStr2(TDoStr2 AMethod, void* AObject, const KYString& AStr1,
                                                            const KYString& AStr2)
                  { return Add(mtStr2, (TDoCustom)AMethod, AObject,
                                       0, 0, AStr1, AStr2, ""); }

   // 添加 TDoStr3 类型的方法到执行线程
   bool           AddOfStr3(TDoStr3 AMethod, void* AObject, const KYString& AStr1,
                                                            const KYString& AStr2,
                                                            const KYString& AStr3)
                  { return Add(mtStr3, (TDoCustom)AMethod, AObject,
                                       0, 0, AStr1, AStr2, AStr3); }

   // 添加 mtInt1Str1 类型的方法到执行线程
   bool           AddOfInt1Str1(TDoInt1Str1 AMethod, void* AObject, long AInt1,
                                                         const KYString& AStr)
                  { return Add(mtInt1Str1, (TDoCustom)AMethod, AObject,
                                           AInt1, 0, AStr, "", ""); }

   // 添加 TDoInt1Str2 类型的方法到执行线程
   bool           AddOfInt1Str2(TDoInt1Str2 AMethod, void* AObject, long AInt1,
                                                         const KYString& AStr1,
                                                         const KYString& AStr2)
                  { return Add(mtInt1Str2, (TDoCustom)AMethod, AObject,
                                           AInt1, 0, AStr1, AStr2, ""); }

   // 添加 TDoInt1Str3 类型的方法到执行线程
   bool           AddOfInt1Str3(TDoInt1Str3 AMethod, void* AObject, long AInt1,
                                                         const KYString& AStr1,
                                                         const KYString& AStr2,
                                                         const KYString& AStr3)
                  { return Add(mtInt1Str3, (TDoCustom)AMethod, AObject,
                                           AInt1, 0, AStr1, AStr2, AStr3); }

   // 添加 TDoInt2Str1 类型的方法到执行线程
   bool           AddOfInt2Str1(TDoInt2Str1 AMethod, void* AObject, long AInt1, long AInt2,
                                                         const KYString& AStr)
                  { return Add(mtInt2Str1, (TDoCustom)AMethod, AObject,
                                           AInt1, AInt2, AStr, "", ""); }

   // 添加 TDoInt2Str2 类型的方法到执行线程
   bool           AddOfInt2Str2(TDoInt2Str2 AMethod, void* AObject, long AInt1, long AInt2,
                                                         const KYString& AStr1,
                                                         const KYString& AStr2)
                  { return Add(mtInt2Str2, (TDoCustom)AMethod, AObject,
                                           AInt1, AInt2, AStr1, AStr2, ""); }

   // 添加 TDoInt2Str3 类型的方法到执行线程
   bool           AddOfInt2Str3(TDoInt2Str3 AMethod, void* AObject, long AInt1, long AInt2,
                                                         const KYString& AStr1,
                                                         const KYString& AStr2,
                                                         const KYString& AStr3)
                  { return Add(mtInt2Str3, (TDoCustom)AMethod, AObject,
                                           AInt1, AInt2, AStr1, AStr2, AStr3); }

   // 添加 TDoFloat 类型的方法到执行线程
   bool           AddOfFloat(TDoFloat AMethod, void* AObject, double AFloat)
                  { return Add(mtFloat, (TDoCustom)AMethod, AObject,
                                        AFloat, "", "", ""); }

   // 添加 TDoF1Str1 类型的方法到执行线程
   bool           AddOfF1Str1(TDoF1Str1 AMethod, void* AObject, double AFloat,
                                                         const KYString& AStr)
                  { return Add(mtF1Str1, (TDoCustom)AMethod, AObject,
                                         AFloat, AStr, "", ""); }

   // 添加 TDoF1Str2 类型的方法到执行线程
   bool           AddOfF1Str2(TDoF1Str2 AMethod, void* AObject, double AFloat,
                                                         const KYString& AStr1,
                                                         const KYString& AStr2)
                  { return Add(mtF1Str2, (TDoCustom)AMethod, AObject,
                                         AFloat, AStr1, AStr2, ""); }

   // 添加 TDoF1Str3 类型的方法到执行线程
   bool           AddOfF1Str3(TDoF1Str3 AMethod, void* AObject, double AFloat,
                                                         const KYString& AStr1,
                                                         const KYString& AStr2,
                                                         const KYString& AStr3)
                  { return Add(mtF1Str3, (TDoCustom)AMethod, AObject,
                                         AFloat, AStr1, AStr2, AStr3); }

protected:
   virtual void   Execute();

private:
   // 添加方法项
   bool           Add(TMethodType AType, TDoCustom AMethod,    void* AObject,
                             long AInt1, long AInt2, const KYString& AStr1,
                  const KYString& AStr2,             const KYString& AStr3);

   bool           Add(TMethodType AType, TDoCustom AMethod, void* AObject,
                           double AFloat,         const KYString& AStr1,
                  const KYString& AStr2,          const KYString& AStr3);

   // 执行方法的方法
   void           DoMethodOfCustom(const TMethodItem& AItem);
   void           DoMethodOfInt1(const TMethodItem& AItem);
   void           DoMethodOfInt2(const TMethodItem& AItem);
   void           DoMethodOfStr1(const TMethodItem& AItem);
   void           DoMethodOfStr2(const TMethodItem& AItem);
   void           DoMethodOfStr3(const TMethodItem& AItem);
   void           DoMethodOfInt1Str1(const TMethodItem& AItem);
   void           DoMethodOfInt1Str2(const TMethodItem& AItem);
   void           DoMethodOfInt1Str3(const TMethodItem& AItem);
   void           DoMethodOfInt2Str1(const TMethodItem& AItem);
   void           DoMethodOfInt2Str2(const TMethodItem& AItem);
   void           DoMethodOfInt2Str3(const TMethodItem& AItem);
   void           DoMethodOfFloat(const TMethodItem& AItem);
   void           DoMethodOfF1Str1(const TMethodItem& AItem);
   void           DoMethodOfF1Str2(const TMethodItem& AItem);
   void           DoMethodOfF1Str3(const TMethodItem& AItem);

private:
   // 新建和删除项
   PMethodItem    NewItem();
   void           DeleteItem(PMethodItem AItem);

private:
   void*          FData;
   TKYQueue*      FCache;
   TKYQueue*      FQueue;
   TKYEvent*      FNotify;
   long           FItemNo;
   long           FRefCount;

private:
   // Inner_ItemManager 的 DoIntialize 和 DoFinalize 函数
   static void    DoInitItem(TMethodItem* AItem, Word ASize);
   static void    DoFreeItem(TMethodItem* AItem, Word ASize);

   // 执行方法的方法类型
   typedef void   (TKYRunThread::*TDoMethodOfType)(const TMethodItem& AItem);

   // 执行方法的方法列表
   static const   TDoMethodOfType   Inner_Methods[16];

   // 方法项管理器, 存放方法项 TMethodItem
   static TKYMemBlock*              Inner_ItemManager;

   // TKYRunThread 的静态成员初始化类
   static class TInitialization
   {
   public:
      TInitialization();
      ~TInitialization();
   } Inner_Initialization;

   friend class TInitialization;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYRunThreads - 运行线程集类 */

class TKYRunThreads
{
public:
   TKYRunThreads();
   virtual ~TKYRunThreads();

   // 属性
   void*          Data() const         { return FData; }             // default: NULL
   long           Count() const        { return FThreads->Count(); } // default: 0
   long           MaxCount() const     { return FMaxCount; }         // default: 1

   // 设置属性
   void           SetData(void* AData) { FData = AData; }

   // 设置线程最大个数, 使用 NewThread 时根据线程的引用计数分配线程
   void           SetMaxCount(long AValue);

   // 分配线程
   // 1. 若 AThreadNo 为 0 表示动态分配, 否则指定线程号分配线程
   // 2. 若指定线程号 AThreadNo, 则取值范围: [1..MaxCount()]
   // 3. NewThread 的线程释放必须调用 DeleteThread 方法, 否则会使线程对象指针为
   //              野指针而导致系统崩溃
   TKYRunThread*  NewThread(Word AThreadNo = 0);

   // 删除线程, 线程对象指针必须是 NewThread 分配的线程
   void           DeleteThread(TKYRunThread* AThread);

   // 清除所有线程
   void           ClearThreads();

protected:
   void           Lock() const         { FLock->Enter(); }
   void           Unlock() const       { FLock->Leave(); }

private:
   void*          FData;
   TKYCritSect*   FLock;
   TKYHandles*    FThreads;
   bool           FFreeing;
   long           FMaxCount;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 公共函数 */

// 关闭并释放运行线程
void FreeKYRunThread(TKYRunThread* &AThread, Longword ATimeout = 15000);

}

#endif

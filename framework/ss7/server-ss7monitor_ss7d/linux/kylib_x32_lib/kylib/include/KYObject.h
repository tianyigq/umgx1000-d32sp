// =======================================
// Unit   : 基本类型 (KYObject.h)
// Version: 2.0.3.0 (build 2010.06.11)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYObject_H_
#define _KYObject_H_

#ifdef _WIN32
#include <windows.h>
#else
#include <linux/limits.h>
#include <sys/types.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
#include <errno.h>
#include <time.h>
#endif

// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 常量列表 */

// 空指针值
#ifndef NULL
#define NULL               0
#endif

// 空指针值
#define nil                NULL
//#define null               NULL

// 最大路径长度: /usr/include/linux/limits.h
#ifndef MAX_PATH
#ifdef _WIN32
#define MAX_PATH           260
#else
#define MAX_PATH           PATH_MAX
#endif
#endif

// 无限值
#ifndef INFINITE
#define INFINITE           0xFFFFFFFF
#endif

// 无效句柄值
#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE  (void*)(-1)
#endif

// 取结构项偏移量的宏{T: 结构类型, I: 结构项}
#define __Offset__(T, I)   ((long)&((T*)0)->I)

// 取绝对值的宏
#ifndef ABS
#define ABS(a)             (((a) >= 0)   ? (a) : -(a))
#endif

// 取最小值的宏
#ifndef MIN
#define MIN(a, b)          (((a) <= (b)) ? (a) : (b))
#endif

// 取最大值的宏
#ifndef MAX
#define MAX(a, b)          (((a) >= (b)) ? (a) : (b))
#endif

// 最大值
const long Item_MaxCount   = 0x8000000;      // 最大项数
const long Delta_MaxCount  = 0x2000000;      // 最大增长幅度

// 容量增长幅度
const long Delta_Auto      = 0;              // 自动增长
const long Delta_None      = -1;             // 不增长，即容量限定

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 类型重定义 */

//typedef long long          int64_t;
#ifndef _WIN32
//typedef unsigned long long uint64_t;
//typedef int64_t            __int64;
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 与 Pascal 对应的基本类型 */

// 有符号整型
typedef int                Integer,    *PInteger;
typedef __int64            Int64,      *PInt64;
typedef long               Longint,    *PLongint;
typedef short              Smallint,   *PSmallint;
typedef char               Shortint,   *PShortint;
typedef char               TFileName[MAX_PATH];

// 无符号整型
typedef unsigned int       Cardinal,   *PCardinal;
typedef unsigned long      Longword,   *PLongword;
#ifdef _WIN32
typedef unsigned __int64   QWord,      *PQWord;
#else
typedef uint64_t           QWord,      *PQWord;
#endif
typedef unsigned long      DWord,      *PDWord;
typedef unsigned short     Word,       *PWord;
typedef unsigned char      Byte,       *PByte;
typedef unsigned char      Char;

// 布尔类型
typedef bool               Boolean,    *PBoolean;

// 浮点数
typedef float              Single,     *PSingle;
typedef double             Double,     *PDouble;

// 字符串指针
typedef char*              PChar;

// 无类型指针类型
typedef void*              Pointer;
typedef void**             PPointer;

// 句柄类型
typedef void*              THandle;

#ifndef _WIN32
typedef struct _SYSTEMTIME
{
    Word wYear;
    Word wMonth;
    Word wDayOfWeek;
    Word wDay;
    Word wHour;
    Word wMinute;
    Word wSecond;
    Word wMilliseconds;
} SYSTEMTIME, *PSYSTEMTIME, *LPSYSTEMTIME;
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TObject - 基类 */

class TObject
{
};

/* 基本事件定义 */

// TOnEvent 事件
typedef void (TObject::*TDoEvent)();
typedef struct
{
   TDoEvent       Method;
   void*          Object;
} TOnEvent;

// TNotifyEvent 事件
typedef void (TObject::*TDoNotify)(void* Sender);
typedef struct
{
   TDoNotify      Method;
   void*          Object;
} TNotifyEvent;

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

#ifndef _WIN32

/* atomic functions - 原子锁函数 */

// 带原子锁的变量值增1
inline long InterlockedIncrement(volatile long* ADest)

{
   long result = 1;

   asm volatile (
      "lock; xaddl %0, %1"
      : "+r"(result), "+m"(*ADest)
      : /* inputs: result, ADest */
      : "memory");

   return ++result;
}

// 带原子锁的变量值减1
inline long InterlockedDecrement(volatile long* ADest)

{
   long result = -1;

   asm volatile (
      "lock; xaddl %0, %1"
      : "+r"(result), "+m"(*ADest)
      : /* inputs: result, ADest */
      : "memory");

   return --result;
}

// 带原子锁的交换变量值
inline long InterlockedExchange(volatile long* ADest, long AValue)

{
   asm volatile (
      "xchgl %0, %1"       // xchg 指令自动加锁
      : "=r"(AValue)
      : "m"(*ADest), "0"(AValue)
      : "memory");

   return AValue;
}

// 带原子锁的变量值加指定值，并返回交换前的变量值
inline long InterlockedExchangeAdd(volatile long* ADest, long AValue)

{
   asm volatile (
      "lock; xaddl %0, %1"
      : "+r"(AValue), "+m"(*ADest)
      : /* inputs: AValue, ADest */
      : "memory");

   return AValue;
}
#endif

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 公用函数 */

// 返回商和余数
inline long DivMod(long ADividend, long ADivisor, long& ARemainder)
{
    ldiv_t result  = ldiv(ADividend, ADivisor);
    ARemainder     = result.rem;
    return result.quot;
}

// 取浮点数的小数部分
inline double Frac(double AValue)
{
    return AValue - (long)AValue;
}

// 取绝对值
template <class T>
inline T Abs(const T& a)
{
   return (a >= 0) ? a : -a;
}

// 取最小值
template <class T>
inline const T& Min(const T& a, const T& b)
{
   return (a <= b) ? a : b;
}

// 取最大值
template <class T>
inline const T& Max(const T& a, const T& b)
{
   return (a >= b) ? a : b;
}

// 释放并清空对象
template <class T>
inline void FreeAndNil(T* &AObject)
{
   //T* obj  = AObject;
   //AObject = NULL;
   //delete obj;
   delete (T*)InterlockedExchange((long*)&AObject, 0);
}


#ifndef _WIN32
// 休眠指定毫秒数
inline int Sleep(Longword MSec)
{
   return usleep(MSec * 1000);
}

// 扬声器发出声音
inline bool Beep()
{
   int intFD = 0;

   // 取输出句柄
   if (isatty(STDERR_FILENO) == 1)
      intFD = STDERR_FILENO;
   else if (isatty(STDOUT_FILENO) == 1)
      intFD = STDOUT_FILENO;
   else
      return false;

   // 输出
   char chBeep = '\7';
   return (write(intFD, &chBeep, 1) == 1);
}

// 得到最后错误码
inline int GetLastError()
{
   return errno;
}

// 得到当前的 Tick 数
inline Longword GetTickCount()
{
   timeval recCurr;

   gettimeofday(&recCurr, NULL);
   return recCurr.tv_sec * 1000 + recCurr.tv_usec / 1000;
}

// 加载共享库
inline THandle LoadLibrary(const char* AFileName)
{
   return (THandle)dlopen(AFileName, RTLD_LAZY);
}

// 释放共享库
inline int FreeLibrary(THandle ALib)
{
   return dlclose((void*)ALib);
}

// 取共享库的函数地址
inline void* GetProcAddress(THandle ALib, const char* AProcName)
{
   return dlsym((void*)ALib, AProcName);
}

// 取超时时间(ATimeout 为毫秒)
inline void GetTimeout(timespec& TS, Longword ATimeout)
{
   // 取当前时间
   clock_gettime(CLOCK_REALTIME, &TS);

   // 时间加上值
   TS.tv_sec  += ATimeout / 1000;
   TS.tv_nsec += (ATimeout % 1000) * 1000000;
   if (TS.tv_nsec >= 1000000000)
   {
      TS.tv_sec++;
      TS.tv_nsec -= 1000000000;
   }
}
#endif
}

#endif

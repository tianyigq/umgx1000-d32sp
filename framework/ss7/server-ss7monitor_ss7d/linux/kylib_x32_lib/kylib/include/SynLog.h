// =======================================
// Unit   : 日志记录类 (SynLog.h)
// Version: 2.0.0.4 (build 2011.05.30)
// Author : Renhy
// Email  : renhuaiyan@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _SynLog_H_
#define _SynLog_H_

#include "KYFiles.h"
#include "KYHandles.h"
#include "KYMapObjs.h"

// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TSynLog - 日志记录类 */

class TSynLog
{
public:
   // 日志级别
   enum TLevel
   {
      llSystem       = 0,                 // 系统日志，无法关闭   Name=SYS
      llOff          = 10,                // 关闭
      llFatal        = 20,                // 致命                 Name=FATAL
      llError        = 30,                // 错误                 Name=ERROR
      llWarn         = 40,                // 警告                 Name=WARN
      llInfo         = 50,                // 信息                 Name=INFO
      llDebug        = 60,                // 调试                 Name=DEBUG
      llTrace        = 70,                // 跟踪                 Name=TRACE
      llAll          = 255,               // 所有                 Name=ALL
   };

   // 日志文件回滚模式
   enum TRollMode
   {
      rmSize         = 0,                 // 文件大小             Name=SIZE
      rmLines        = 1,                 // 文件行数             Name=LINES
      rmMonth        = 2,                 // 每月                 Name=MONTH
      rmWeek         = 3,                 // 每周                 Name=WEEK
      rmDay          = 4,                 // 每日                 Name=DAY
      rmHour         = 5,                 // 每小时               Name=HOUR
   };

public:
   // 构造/析构
   TSynLog(const KYString& ALogName = "", bool ACanLock = true);
   virtual ~TSynLog();

   // 属性
   TLevel            Level() const        { return (TLevel)FLevel; }       // default: llWarn  range: 0 ~ 255
   TRollMode         RollMode() const     { return (TRollMode)FRollMode; } // default: rmSize
   KYString          LogPath() const      { return FLogPath; }             // default: _RootPath / _ModuleName
   KYString          RootPath() const     { return FRootPath; }            // default: _RootPath / _ModuleName
   long              LineCount() const    { return FLineCount; }           // default: 10000   range: 1000~
   Byte              FileCount() const    { return FFileCount; }           // default: 20  range: 0 ~ 255
   long              FileSize() const     { return FFileSize; }            // default: 1 * 1024 * 1024 Bytes   range: 200 * 1024 ~ 100 * 1024 * 1024 Bytes
   KYString          FileName() const     { return FFileName; }            // default: #log???
   KYString          LogName() const      { return FLogName; }             // default: <ALogName>
   bool              IsNDCEnabled() const { return FIsNDCEnabled; }        // default: false
   bool              IsGlobalCfg() const  { return FIsGlobalCfg; }         // default: true
   bool              IsThreadID() const   { return FIsThreadID; }          // default: true

   // 设置属性
   void              SetLevel(Byte ALevel);
   void              SetRollMode(Byte ARollMode);
   void              SetLogPath(const KYString& ALogPath);
   void              SetRootPath(const KYString& ARootPath);
   void              SetLineCount(long ALineCount);
   void              SetFileCount(Byte AFileCount);
   void              SetFileSize(long ABytes);
   void              SetFileName(const KYString& AFileName);
   void              SetIsNDCEnabled(bool AEnabled);
   void              SetIsGlobalCfg(bool AIsGlobal);
   void              SetIsThreadID(bool AIsThreadID);
   void              SetLogName(const KYString& ALogName);

   // 方法
   // AFmt的第一个字节为是否写多行标记 \n 表示分多行写, 其它不做区分, 如 Log(0, "\n123\n1234");
   // 每条日志长度小于 4096 字节
   void              Log(long ALevel, const char* AFmt, ...);
   void              System(const char* AFmt, ...);
   void              Fatal(const char* AFmt, ...);
   void              Error(const char* AFmt, ...);
   void              Warn(const char* AFmt, ...);
   void              Info(const char* AFmt, ...);
   void              Debug(const char* AFmt, ...);
   void              Trace(const char* AFmt, ...);

   bool              Open();
   void              Close();

private:
   void              Lock()               { if (FLock != NULL) FLock->Enter(); }
   void              Unlock()             { if (FLock != NULL) FLock->Leave(); }

   KYString          FileHeader();
   KYString          DateChanged(Longword ALastDate);
   KYString          LinePrefix(TLevel ALevel);

   void              DoWriteLine(const KYString& APrefix, const char* AMsg,
                                            int  ACount,        bool  AWithTime);
   void              DoCheckNewFile();
   void              DoRollFile(const KYString& AFullFileName);

private:
   // 私有配置
   TFile*            FFile;
   TKYCritSect*      FLock;
   TKYStringList*    FFileList;
   KYString          FFileName;
   KYString          FLogName;
   long              FHandle;
   long              FLines;
   void*             FBuffer;
   Longword          FLastDate;
   Word              FYear;
   Word              FMonth;
   Word              FDay;
   Word              FHour;
   Word              FWeek;
   bool              FIsGlobalCfg;        // 使用全局配置 默认值 true

   // 如果 FIsGlobalCfg == true, 则以下配置采用全局配置
   KYString          FLogPath;
   KYString          FRootPath;
   long              FLineCount;
   long              FFileSize;
   Byte              FFileCount;
   Byte              FLevel;
   Byte              FRollMode;
   bool              FIsThreadID;
   bool              FIsNDCEnabled;

public:
   // 设置静态属性
   static void       _SetLevel(Byte ALevel);                            // 即时生效
   static void       _SetRollMode(Byte ARollMode);                      // 即时生效
   static void       _SetRootPath(const KYString& ARootPath);           // 先Close，再Open生效
   static void       _SetLineCount(long ALineCount);                    // 即时生效
   static void       _SetFileCount(Byte AFileCount);                    // 即时生效
   static void       _SetFileSize(long ABytes);                         // 即时生效
   static void       _SetModuleVersion(const KYString& AVersion);       // 即时生效
   static void       _SetModuleName(const KYString& AModuleName);       // 先Close，再Open生效
   static void       _SetIsNDCEnabled(bool AEnabled);                   // 即时生效
   static void       _SetIsThreadID(bool AIsThreadID);                  // 即时生效
   static void       _SetMaxFileSize(long AFileSize);                   // 即时生效

   // 静态方法
   static bool       _SetLevelName(Byte ALevel, const KYString& AName);
   static KYString   _GetLevelName(Byte ALevel);                        // 非内置级别为 UD??? 其中???表示级别

private:
   // 静态变量
   static TKYHandles*_Handles;            // 管理日志对象
   static KYString   _ModuleName;         // 模块名称
   static KYString   _ModuleVersion;      // 日志版本                            default: ""
   static KYString   _RootPath;           // 根目录                              default: CurrModuleFilePath + "logs"
   static long       _LineCount;          // 日志行数                            default: 10000 range: 1000~
   static long       _FileSize;           // 文件大小 (Bytes)                    default: 1 * 1024 * 1024 Bytes   range: 200 * 1024 ~ 100 * 1024 * 1024 Bytes
   static Byte       _RollMode;           // 日志文件回滚模式                    default: rmSize
   static Byte       _Level;              // 日志级别                            default: llWarn
   static Byte       _FileCount;          // 日志文件数                          default: 20
   static bool       _IsNDCEnabled;       // 是否启用NDC                         default: false
   static bool       _IsThreadID;         // 是否写线程ID                        default: true
   static long       _MaxFileSize;        // 全局最大文件尺寸(无论哪种回滚模式), default: 100 * 1024 * 1024 Bytes

public:
   // TSynLog 的静态成员初始化类
   static class TInitialization
   {
   public:
      TInitialization();
      ~TInitialization();
   } _Initialization;

   friend class TInitialization;
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TNDCContext - 嵌套诊断上下文 Nested diagnostic context, NDC */

class TNDCContext
{
   friend class TSynLog;
#ifdef _WIN32
   friend class TSynLog::TInitialization;
#endif

   typedef TKYMapIntKey<TKYStringList>    TIntList;

public:
   typedef TSynLog::TLevel                TLevel;

public:
   // 构造/析构
   TNDCContext(TSynLog* ALogObj = NULL, const char* AFuncName = NULL,
                TLevel  ALevel  = TSynLog::llOff, unsigned long ATick = 0);
   virtual ~TNDCContext();

   // 标记出口位置
   void              SetEndTag(long APos = __LINE__);
   void              SetEndTag(const char* ATagName);
   void              SetEndTag(TLevel ALevel, long APos);
   void              SetEndTag(TLevel ALevel, const char* ATagName);

private:
   KYString          FTagName;
   TSynLog*          FLogObj;
   TLevel            FLevel;
   long              FPos;
   unsigned long     FTick;
   unsigned long     FBeginTick;

public:
   static void       _SetNDCBegin(const KYString& ANDCBegin);
   static void       _SetNDCEnd(const KYString& ANDCEnd);
   static void       _SetDepth(long AMaxDepth);
   static void       _SetSplitChar(char AChar);

private:
   static KYString   _GetNDC();

private:
   static TIntList*  _Manager;
   static KYString   _NDCBegin;           // NDC 开始标记       default: "begin"
   static KYString   _NDCEnd;             // NDC 结束标记       default: "end"
   static long       _Depth;              // NDC 深度           default: 5
   static char       _SplitChar;          // NDC 分隔符         default: 空格
};

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TNDCContext 常用宏 */
#define NDC_BEGIN_PASSED(obj, name, level, tick)    TNDCContext ndc(obj, name, level, tick)
#define NDC_BEGIN_FATAL_PASSED(obj, name, tick)     TNDCContext ndc(obj, name, TSynLog::llFatal, tick)
#define NDC_BEGIN_ERROR_PASSED(obj, name, tick)     TNDCContext ndc(obj, name, TSynLog::llError, tick)
#define NDC_BEGIN_WARN_PASSED(obj, name, tick)      TNDCContext ndc(obj, name, TSynLog::llWarn, tick)
#define NDC_BEGIN_INFO_PASSED(obj, name, tick)      TNDCContext ndc(obj, name, TSynLog::llInfo, tick)
#define NDC_BEGIN_DEBUG_PASSED(obj, name, tick)     TNDCContext ndc(obj, name, TSynLog::llDebug, tick)
#define NDC_BEGIN_TRACE_PASSED(obj, name, tick)     TNDCContext ndc(obj, name, TSynLog::llTrace, tick)

#define NDC_BEGIN(obj, name, level)    TNDCContext ndc(obj, name, level)
#define NDC_BEGIN_FATAL(obj, name)     TNDCContext ndc(obj, name, TSynLog::llFatal)
#define NDC_BEGIN_ERROR(obj, name)     TNDCContext ndc(obj, name, TSynLog::llError)
#define NDC_BEGIN_WARN(obj, name)      TNDCContext ndc(obj, name, TSynLog::llWarn)
#define NDC_BEGIN_INFO(obj, name)      TNDCContext ndc(obj, name, TSynLog::llInfo)
#define NDC_BEGIN_DEBUG(obj, name)     TNDCContext ndc(obj, name, TSynLog::llDebug)
#define NDC_BEGIN_TRACE(obj, name)     TNDCContext ndc(obj, name, TSynLog::llTrace)

#define NDC_END_LINE(level)            ndc.SetEndTag(level, __LINE__)
#define NDC_END_NAME(level, name)      ndc.SetEndTag(level, name)

#define NDC_END()                      ndc.SetEndTag()
#define NDC_END_LINE_FATAL()           ndc.SetEndTag(TSynLog::llFatal, __LINE__)
#define NDC_END_LINE_ERROR()           ndc.SetEndTag(TSynLog::llError, __LINE__)
#define NDC_END_LINE_WARN()            ndc.SetEndTag(TSynLog::llWarn, __LINE__)
#define NDC_END_LINE_INFO()            ndc.SetEndTag(TSynLog::llInfo, __LINE__)
#define NDC_END_LINE_DEBUG()           ndc.SetEndTag(TSynLog::llDebug, __LINE__)
#define NDC_END_LINE_TRACE()           ndc.SetEndTag(TSynLog::llTrace, __LINE__)

#define NDC_END_NAME_FATAL(name)       ndc.SetEndTag(TSynLog::llFatal, name)
#define NDC_END_NAME_ERROR(name)       ndc.SetEndTag(TSynLog::llError, name)
#define NDC_END_NAME_WARN(name)        ndc.SetEndTag(TSynLog::llWarn, name)
#define NDC_END_NAME_INFO(name)        ndc.SetEndTag(TSynLog::llInfo, name)
#define NDC_END_NAME_DEBUG(name)       ndc.SetEndTag(TSynLog::llDebug, name)
#define NDC_END_NAME_TRACE(name)       ndc.SetEndTag(TSynLog::llTrace, name)

}

#endif

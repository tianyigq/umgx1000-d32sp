// =======================================
// Unit   : 服务应用类 (KYSvcApp.h)
// Version: 2.0.1.0 (build 2010.06.03)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYSvcApp_H_
#define _KYSvcApp_H_

#include "KYLinSvc.h"

// KYLin 2.0 开始使用 KYLin 命名空间
namespace KYLin
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYSvcApp - 服务应用类 */

class TKYSvcApp
{
public:
   // 开关类型
   enum TSwitch  {asHelp,              // display help information
                  asConsole,           // run console application
                  asService,           // run service application
                  asInstall,           // install service
                  asUninstall,         // uninstall service
                  asStart,             // start service
                  asStop,              // stop service
                  asRestart,           // restart service
                  asStatus};           // service status

   // 启动/停止函数指针类型
   typedef void (*TDoExecute)(const TKYStringList& AParams, TKYSvcApp* ASvcApp);
   typedef int  (*TDoStart)(const TKYStringList& AParams, bool AIsSvc);
   typedef void (*TDoStop)(bool AIsSvc);

   // 用户自定义开关函数指针类型, 开关类型值必须: ASwitch > asStatus
   typedef int  (*TDoUser)(long ASwitch, int argc, char* argv[]);

public:
   TKYSvcApp(const KYString& ASvcName = "", const KYString& ADisplayName = "",
                                            const KYString& ADescription = "");
   virtual ~TKYSvcApp();

   // 属性
   void*          Data() const         { return FData; }          // default: NULL
   KYString       Param() const        { return FParam; }         // default: ""
   TKYEvent*      Notify() const       { return FNotify; }        // default: (object)
   KYString       SvcName() const      { return FSvcName; }       // default: ASvcName
   Longword       Timeout() const      { return FTimeout; }       // default: 30000
   Longword       LimitFiles() const   { return FLimitFiles; }    // default: 1024
   KYString       DisplayName() const  { return FDisplayName; }   // default: ADisplayName
   KYString       Description() const  { return FDescription; }   // default: ADescription
   Word           RunLevel() const     { return FRunLevel; }      // default: 2345
   Word           StartNo() const      { return FStartNo; }       // default: 50
   Word           StopNo() const       { return FStopNo; }        // default: 50
   bool           IsAuto() const       { return FIsAuto; }        // default: true
   bool           Terminated() const   { return FTerminated; }    // default: false
   bool           CaseSensitive() const{ return FSwitchs->CaseSensitive(); }

   // 设置属性
   void           SetData(void* AData) { FData = AData; }
   void           SetParam(const KYString& AParam)
                  { if (!FIsRunning) FParam = AParam; }

   void           SetTimeout(Longword ATimeout)
                  { if (!FIsRunning && (ATimeout != 0)) FTimeout = ATimeout; }

   void           SetLimitFiles(Longword ALimitFiles)
                  { if (!FIsRunning && (ALimitFiles != 0)) FLimitFiles = ALimitFiles; }

   void           SetSvcName(const KYString& AName)
                  { if (!FIsRunning && (AName.Length() != 0)) FSvcName = AName; }

   void           SetDisplayName(const KYString& AName)
                  { if (!FIsRunning) FDisplayName = AName; }

   void           SetRunLevel(Word AValue)
                  { if (!FIsRunning) FRunLevel = AValue; }

   void           SetStartNo(Word AValue)
                  { if (!FIsRunning) FStartNo = AValue; }

   void           SetStopNo(Word AValue)
                  { if (!FIsRunning) FStopNo = AValue; }

   void           SetIsAuto(bool AIsAuto)
                  { if (!FIsRunning) FIsAuto = AIsAuto; }

   void           SetCaseSensitive(bool ACaseSensitive)
                  { FSwitchs->SetCaseSensitive(ACaseSensitive); }

   // 运行/终止服务
   int            Run(int argc, char* argv[]);
   void           Terminate();

   // 开关配置的相关方法
   bool           AddSwitch(long ASwitch, const KYString& AName,
                                          const KYString& AHintInfo = "");
   void           DeleteSwitch(long ASwitch);
   void           ClearSwitchs();

   // 函数指针
   TDoStart       OnStart;
   TDoStop        OnStop;

   TDoExecute     OnExecute;           // 在 console 方式下 OnStart 成功之后执行
   TDoUser        OnUser;              // 用户自定义开关执行

protected:
   // 初始化参数
   void           InitParams(int argc, char* argv[]);

   // 开关初始化
   void           InitSwitchs();
   KYString       ReadSwitchs();

   KYString       GetDescription();
   KYString       GetServiceSwitch();

private:
   // 执行开始/结束
   void           DoBegin();
   void           DoEnd();

   // 运行开关的相关方法
   void           DoSwitch_Help(const KYString& AName, bool ANotExist);
   int            DoSwitch_Console(int argc, char* argv[]);
   int            DoSwitch_Service(int argc, char* argv[]);
   int            DoSwitch_Install();
   int            DoSwitch_Uninstall();
   int            DoSwitch_Start();
   int            DoSwitch_Stop();
   int            DoSwitch_Restart();
   int            DoSwitch_Status();
   int            DoSwitch_User(long ASwitch, int argc, char* argv[]);

private:
   void*          FData;
   KYString       FParam;
   TKYEvent*      FNotify;
   TKYStringList* FParams;
   TKYStringList* FSwitchs;
   TKYCode2Name*  FHintInfos;

   KYString       FSvcName;
   Longword       FTimeout;
   Longword       FLimitFiles;
   KYString       FDisplayName;
   KYString       FDescription;
   Word           FRunLevel;
   Word           FStartNo;
   Word           FStopNo;
   bool           FIsAuto;
   bool           FChanged;
   bool           FIsRunning;
   bool           FTerminated;

private:
   // 服务应用的控制函数
   static void    ServiceControl(int ASig);

private:
   // 默认服务应用对象指针(注: ServiceControl缺省对象)
   static TKYSvcApp* _Object;
};

}

#endif

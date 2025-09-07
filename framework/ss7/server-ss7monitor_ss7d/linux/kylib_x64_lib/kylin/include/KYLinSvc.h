// =======================================
// Unit   : Linux 服务操作类 (KYLinSvc.h)
// Version: 2.0.1.0 (build 2010.06.03)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYLinSvc_H_
#define _KYLinSvc_H_

#include "KYLUtils.h"

// KYLin 2.0 开始使用 KYLin 命名空间
namespace KYLin
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* TKYLinSvc - 服务操作类 */

class TKYLinSvc
{
public:
   TKYLinSvc();
   virtual ~TKYLinSvc();

   // 属性
   bool        Opened() const          { return FOpened; }
   KYString    SvcName() const         { return FSvcName; }
   KYString    DisplayName();

   // 创建服务(安装服务)
   bool        Create(const KYString& ASvcName, const KYString& ADisplayName,
                      const KYString& AExeFile, const KYString& ADescription,
                      const KYString& ACmdParam,          Word  AStartNo   = 50,
                                Word  AStopNo = 50,       Word  ARunLevel  = 2345,
                                bool  AIsAuto = true, Longword  ALimitFiles= 1024);

   // 打开/关闭
   bool        Open(const KYString& ASvcName);
   void        Close();

   // 服务控制方法
   bool        Stop()                  { return FOpened && Stop(FSvcName); }
   bool        Start()                 { return FOpened && Start(FSvcName); }
   bool        Status()                { return FOpened && Status(FSvcName); }
   bool        Restart()               { return FOpened && Restart(FSvcName); }

   // 删除服务
   bool        Delete();

protected:

private:
   bool        FOpened;
   KYString    FSvcName;

public:
   // 服务控制函数
   static bool Control(const KYString& ASvcName, const KYString& AOp);

   // 服务控制相关函数
   static bool Stop(const KYString& ASvcName)
               { return Control(ASvcName, Op_Stop); }

   static bool Start(const KYString& ASvcName)
               { return Control(ASvcName, Op_Start); }

   static bool Status(const KYString& ASvcName)
               { return Control(ASvcName, Op_Status); }

   static bool Restart(const KYString& ASvcName)
               { return Control(ASvcName, Op_Restart); }

public:
   // 服务控制开关
   static const KYString Op_Stop;      // = "stop";
   static const KYString Op_Start;     // = "start";
   static const KYString Op_Status;    // = "status";
   static const KYString Op_Restart;   // = "restart";
};

}

#endif

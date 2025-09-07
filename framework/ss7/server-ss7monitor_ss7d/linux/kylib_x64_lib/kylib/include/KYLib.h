// =======================================
// Unit   : 包含所有单元的头文件
// Version: 2.1.7.3 (build 2010.12.10)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYLib_H_
#define _KYLib_H_

// KYLib 2.0 中所有的头文件
#include "KYAsynchRun.h"
#include "KYCallFunc.h"
#include "KYCodeUtils.h"
#include "KYDebug.h"
#include "KYDebugObj.h"
#include "KYIniFiles.h"
#include "KYLevelTree.h"
#include "KYLogObjs.h"
#include "KYMapObjs.h"
#include "KYMatch.h"
#include "KYQueueFile.h"
#include "KYQueueMap.h"
#include "KYQuickPack.h"
#include "KYRecvBuffer.h"
#include "KYScanUtils.h"
#include "KYTable.h"
#include "KYTCPObj.h"
#include "KYTimer.h"
#include "SynLog.h"
#include "ThreadObjs.h"
#include "TCPSendThreads.h"
#include "UDPSendThreads.h"

// KYLib 2.0 开始使用 KYLib 命名空间
using namespace KYLib;

#if _WIN32
// 静态函数中由于静态对象初始化的先后顺序问题, 而必须优先初始化的函数
inline void InitKYLib(THandle AHandle = NULL)
{
   // 初始化 TDateTime 的格式设置
   InitFormatSettings();

   // 设置模块句柄
   InitHInstance(AHandle);
}
#else
inline void InitKYLib()
{
   /*
   InitKYString();
   InitFormatSettings(AForced);
   */

   // 设置模块句柄(已包含上面初始化)
   InitHInstance(true);
}

#endif

#endif

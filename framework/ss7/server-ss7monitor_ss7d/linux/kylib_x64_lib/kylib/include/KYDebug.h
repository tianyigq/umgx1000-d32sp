// =======================================
// Unit   : Debug client 的封装(.h)
// Version: 2.0.0.0 (build 2008.09.22)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYDebug_H_
#define _KYDebug_H_

#include "KYString.h"


// KYLib 2.0 开始使用 KYLib 命名空间
namespace KYLib
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 写 Debug 相关函数 */

// 初始化和释放 Debug
void InitDebugObj();
void FreeDebugObj();

// 判断 Debug 是否已经打开
bool DebugOpened();

// 写 Debug 行
bool DebugWrite(const char* AInfo, bool AIncThreadID = true);
bool DebugWrite(const KYString& AInfo, bool AIncThreadID = true);

// 写带 ID 的 Debug 行
bool DebugWriteByID(const char* AInfo, const char* AID, bool AIncThreadID = true);
bool DebugWriteByID(const KYString& AInfo, const char* AID, bool AIncThreadID = true);

// 格式化写 Debug
bool DebugWriteFmt(const char* AFormat, bool AIncThreadID, ...);
bool DebugWriteFmt(const KYString& AFormat, bool AIncThreadID, ...);


}

#endif

// =======================================
// Unit   : KYLin 公用单元 (KYLUtils.h)
// Version: 2.0.0.0 (build 2010.05.21)
// Author : Kyee Ye
// Email  : kyee@synway.com
// Copyright (C) Synway Software Co., Ltd.
// =======================================

#ifndef _KYLUtils_H_
#define _KYLUtils_H_

#include "KYLib.h"

// KYLin 2.0 开始使用 KYLin 命名空间
namespace KYLin
{

// ~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~

/* 公共函数 */

// 检查字符串中是否存在空白字符
bool     IsExistedBlankChar(const KYString& AStr);

// 字符串列表转换成'\0'结尾的字符串
KYString StrList2PChars(const TKYStringList* AList);

// 字符串列表转换成'\0'结尾的字符串数组
// 注: 使用(char**)(char*)result转换返回值, 保存AList->Item()的字符串指针)
KYString StrList2PCharArray(const TKYStringList* AList);

}

#endif

// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_STDAFX_H__96F66908_93C1_11D5_ABCD_0050BA227437__INCLUDED_)
#define AFX_STDAFX_H__96F66908_93C1_11D5_ABCD_0050BA227437__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define VC_EXTRALEAN  // Exclude rarely-used stuff from Windows headers

#include <time.h>
#include <stdio.h>

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxdtctl.h>  // MFC support for Internet Explorer 4 Common Controls
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>   // MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT

#include "msuqueue.h"
#include "Ss7Msu.h"
#include "TcpIp.h"
#include "Ss7server.h"

//--- begin --- add by cxq 2005.3.22
#include "EnglishEditionLab.h"
//--- end --- add by cxq  2005.3.22

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__96F66908_93C1_11D5_ABCD_0050BA227437__INCLUDED_)

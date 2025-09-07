// Ss7Monitor.h : main header file for the SS7MONITOR application
//

#if !defined(AFX_SS7MONITOR_H__96F66904_93C1_11D5_ABCD_0050BA227437__INCLUDED_)
#define AFX_SS7MONITOR_H__96F66904_93C1_11D5_ABCD_0050BA227437__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"  // main symbols

/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorApp:
// See Ss7Monitor.cpp for the implementation of this class
//
class CSs7MonitorApp : public CWinApp
{
public:
    CSs7MonitorApp();

// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CSs7MonitorApp)
public:
    virtual BOOL InitInstance();
    //}}AFX_VIRTUAL

// Implementation

    //{{AFX_MSG(CSs7MonitorApp)
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SS7MONITOR_H__96F66904_93C1_11D5_ABCD_0050BA227437__INCLUDED_)

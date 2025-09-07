// ShSS7ServerConfig.h : main header file for the SHSS7SERVERCONFIG application
//

#if !defined(AFX_SHSS7SERVERCONFIG_H__12605B3D_1C52_402D_86A0_0089144B893D__INCLUDED_)
#define AFX_SHSS7SERVERCONFIG_H__12605B3D_1C52_402D_86A0_0089144B893D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"  // main symbols

/////////////////////////////////////////////////////////////////////////////
// CShSS7ServerConfigApp:
// See ShSS7ServerConfig.cpp for the implementation of this class
//

class CShSS7ServerConfigApp : public CWinApp
{
public:
    CShSS7ServerConfigApp();

// Overrides
    // ClassWizard generated virtual function overrides
    //{{AFX_VIRTUAL(CShSS7ServerConfigApp)
public:
    virtual BOOL InitInstance();
    //}}AFX_VIRTUAL

// Implementation

    //{{AFX_MSG(CShSS7ServerConfigApp)
    // NOTE - the ClassWizard will add and remove member functions here.
    //    DO NOT EDIT what you see in these blocks of generated code !
    //}}AFX_MSG
    DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SHSS7SERVERCONFIG_H__12605B3D_1C52_402D_86A0_0089144B893D__INCLUDED_)

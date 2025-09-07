// Ss7Monitor.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"


#include "Ss7Monitor.h"
#include "Ss7MonitorDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif
CSs7MonitorDlg dlg;
/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorApp

BEGIN_MESSAGE_MAP(CSs7MonitorApp, CWinApp)
    //{{AFX_MSG_MAP(CSs7MonitorApp)
    //}}AFX_MSG
    ON_COMMAND(ID_HELP, CWinApp::OnHelp)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorApp construction

CSs7MonitorApp::CSs7MonitorApp()
{
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CSs7MonitorApp object

CSs7MonitorApp theApp;
/////////////////////////////////////////////////////////////////////////////
// CSs7MonitorApp initialization

BOOL CSs7MonitorApp::InitInstance()
{
    // Standard initialization

#ifdef _AFXDLL
    Enable3dControls();   // Call this when using MFC in a shared DLL
#else
    Enable3dControlsStatic(); // Call this when linking to MFC statically
#endif

  //  CSs7MonitorDlg dlg;
    m_pMainWnd = &dlg;
    int nResponse = dlg.DoModal();

    if (nResponse == IDOK)
    {
    }
    else if (nResponse == IDCANCEL)
    {
    }

    // Since the dialog has been closed, return FALSE so that we exit the
    //  application, rather than start the application's message pump.
    return FALSE;
}

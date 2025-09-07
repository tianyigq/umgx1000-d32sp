#include "StdAfx.h"
#include "EnglishEditionLab.h"


DWORD g_dwLanguageConversion = 0;
DWORD g_dwCHINESE_SIMPLIFIED = MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED);


void SetEngWinLab(CDialog* pDlg, int itemnum, CString strin)
{
    CWnd *pWnd = NULL;

    pWnd = pDlg->GetDlgItem(itemnum);
    pWnd->SetWindowText(strin);
}


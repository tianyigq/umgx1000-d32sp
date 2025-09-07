/*******************************************************************
* 文件名称: eccontrols.cpp
* 摘    要:  curses库控件类
* -----------------------------------------------------------------
* 修 订 者: 
* 修订日期: 
* 修订内容: 
* -----------------------------------------------------------------
* 作    者: Renhy
* 完成日期: 2010-03-30 22:12:18
* -----------------------------------------------------------------
* Copyright (C) 2010, Hangzhou Synway Software Co., Ltd
* All rights reserved.
*******************************************************************/

#include "platform/compat.h"
#include <curses.h>
#include <locale.h>

#include "KYLib.h"
#include "eccontrols.h"

#define COLOR_DISABLE       COLOR_PAIR(1)           // 禁止状态的颜色
#define COLOR_NORMAL        COLOR_PAIR(0)           // 正常状态的颜色
#define COLOR_ACTIVE        COLOR_PAIR(3)           // 活动状态的颜色
#define COLOR_HINT          COLOR_PAIR(7)           // 提示颜色
#define COLOR_ACTRSV        COLOR_PAIR(9)           // 活动反色颜色

#define COLOR_CUR           (m_bActive ? (COLOR_ACTIVE | A_BOLD): (m_bEnabled ? m_nForeColor : COLOR_DISABLE))
#define COLOR_LV_SELECT     (m_bActive ? (COLOR_ACTIVE | A_BOLD): (m_bEnabled ? (COLOR_PAIR(2) | A_BOLD) : (COLOR_DISABLE | A_BOLD)))
#define COLOR_LV_NOSELECT   (m_bActive ? (COLOR_ACTIVE): (m_bEnabled ? (m_nForeColor) : (COLOR_DISABLE)))

static void print_in_middle(WINDOW *win, int starty, int startx, int width,
    const KYString& str, chtype color)
{
    int length, x, y;
    float temp;
    if(win == NULL)
        win = stdscr;
    getyx(win, y, x);
    if(startx != 0)
        x = startx;
    if(starty != 0)
        y = starty;
    if(width == 0)
        width = 80;
    length = str.Length();
    temp = (width - length)/ 2;
    x = startx + (int)temp;
    wattron(win, color);
    mvwprintw(win, y, x, "%s", (const char*)str);
    wattroff(win, color);
}

static void print_in_left(WINDOW *win, int starty, const KYString& str, chtype color)
{
    int x, y;
    if(win == NULL)
        win = stdscr;
    getyx(win, y, x);
    if(starty != 0)
        y = starty;
    wattron(win, color);
    mvwprintw(win, y, 0, "%s", (const char*)str);
    wattroff(win, color);
}

static void print_in_yx(WINDOW *win, int starty, int startx, const KYString& str, chtype color)
{
    int x, y;
    if(win == NULL)
        win = stdscr;
    getyx(win, y, x);
    if(starty != 0)
        y = starty;
    if(startx != 0)
        x = startx;
    wattron(win, color);
    mvwprintw(win, y, x, "%s", (const char*)str);
    wattroff(win, color);
}

static KYString LimitCpyStr(const KYString& strStr, int nLen)
{
    KYString result;
    if (nLen >= 256)
        nLen = 255;
    if (strStr.Length() > 0)
        result = Copy(strStr, 1, nLen);

    return result;
}

////////////////////////////////////////////////////////////////////////////////
// CECMsgBox
KYString CECMsgBox::m_strBtnText[9];

CECMsgBox::CECMsgBox()
: CECForm(10, 32, 6, 6)
{
    //OnKeyPress.Object   = this;
    //OnKeyPress.Method   = (CECControl::TDoKeyPress)&CECMsgBox::DoKeyPress;
    m_pMsg = new CECLabel(1, 18, 3, 2);
    m_pMsg->SetParent(this);
    m_pMsg->SetForeColor(COLOR_HINT);
    
    m_pBtn1 = NULL;
    m_pBtn2 = NULL;
    m_pBtn3 = NULL;
    m_nEsc  = 0;
}

CECMsgBox::~CECMsgBox()
{
    FreeAndNil(m_pBtn1);
    FreeAndNil(m_pBtn2);
    FreeAndNil(m_pBtn3);
    FreeAndNil(m_pMsg);
}

bool CECMsgBox::DoKeyPress(TObject* Sender, int nKey)
{
    CECControl* pActiveChild = ActiveChild();
    if (pActiveChild != NULL && pActiveChild->DoKeyPress(Sender, nKey))
        return true;
    
    KYString strHint;
    switch (nKey)
    {
    case KEY_DOWN:
    case 9:
    case KEY_NPAGE:
    case KEY_RIGHT:
        Next();
        Refresh();
        break;
        
    case KEY_LEFT:
    case KEY_UP:
    case KEY_PPAGE:
        Prior();
        Refresh();
        break;
    case 10:
    case 32:
        return false;
        break;
    case 27:
        m_nModalResult = m_nEsc;
        return false;
    default:
        return true;
        break;
    }
    return true;
}


int CECMsgBox::MsgBox(CECControl* pOwner, const KYString& strCaption,
                      const KYString& strMsg, DWord uType, Word wLines, Word wCols)
{
    int result = IDOK;
    CECMsgBox*  pMsg = new CECMsgBox();
    if (wLines > LINES)
        wLines = LINES;
    if (wCols > COLS)
        wCols = COLS;

    pMsg->SetHeight(wLines);
    pMsg->SetWidth(wCols);
    pMsg->SetTitle(strCaption);

    //int nTop = (pOwner == NULL) ? (LINES / 2 - wLines / 2) : (pOwner->Height() / 2 - wLines / 2) +3;
    //int nLeft= (pOwner == NULL) ? (COLS / 2 - wCols / 2) : (pOwner->Width() / 2 - wCols / 2);
    //pMsg->SetTop(nTop);
    //pMsg->SetLeft(nLeft);
    pMsg->m_pMsg->SetWidth(wCols - 4);
    pMsg->m_pMsg->SetHeight(wLines - 6);
    pMsg->m_pMsg->SetTitle(strMsg);

    switch (uType & 0xff)
    {
    case MB_OK:
        pMsg->m_pBtn1 = new CECButton(10, pMsg->Height() - 4, pMsg->Width() / 2 - 5);
        pMsg->m_pBtn1->SetParent(pMsg);
        pMsg->m_pBtn1->SetTitle(m_strBtnText[IDOK]);
        pMsg->m_pBtn1->SetData((void*)IDOK);
        pMsg->SetActiveChild(pMsg->m_pBtn1);
        pMsg->m_nEsc    = IDOK;
        break;
    case MB_OKCANCEL:
        pMsg->m_pBtn1 = new CECButton(10, pMsg->Height() - 4, pMsg->Width() / 2 - 5 - 5);
        pMsg->m_pBtn1->SetParent(pMsg);
        pMsg->m_pBtn1->SetTitle(m_strBtnText[IDOK]);
        pMsg->m_pBtn1->SetData((void*)IDOK);

        pMsg->m_pBtn2 = new CECButton(10, pMsg->m_pBtn1->Top(), pMsg->m_pBtn1->Right());
        pMsg->m_pBtn2->SetParent(pMsg);
        pMsg->m_pBtn2->SetTitle(m_strBtnText[IDCANCEL]);
        pMsg->m_pBtn2->SetData((void*)IDCANCEL);
        pMsg->m_nEsc    = IDCANCEL;
        if ((uType & 0xff00) == MB_DEFBUTTON1)
            pMsg->SetActiveChild(pMsg->m_pBtn1);
        else
            pMsg->SetActiveChild(pMsg->m_pBtn2);
        break;
    case MB_ABORTRETRYIGNORE:
        pMsg->m_pBtn1 = new CECButton(10, pMsg->Height() - 4, pMsg->Width() / 2 - 5 - 10);
        pMsg->m_pBtn1->SetParent(pMsg);
        pMsg->m_pBtn1->SetTitle(m_strBtnText[IDABORT]);
        pMsg->m_pBtn1->SetData((void*)IDABORT);
        
        pMsg->m_pBtn2 = new CECButton(10, pMsg->m_pBtn1->Top(), pMsg->m_pBtn1->Right());
        pMsg->m_pBtn2->SetParent(pMsg);
        pMsg->m_pBtn2->SetTitle(m_strBtnText[IDRETRY]);
        pMsg->m_pBtn2->SetData((void*)IDRETRY);

        pMsg->m_pBtn3 = new CECButton(10, pMsg->m_pBtn2->Top(), pMsg->m_pBtn2->Right());
        pMsg->m_pBtn3->SetParent(pMsg);
        pMsg->m_pBtn3->SetTitle(m_strBtnText[IDIGNORE]);
        pMsg->m_pBtn3->SetData((void*)IDIGNORE);

        pMsg->m_nEsc    = IDIGNORE;

        if ((uType & 0xff00) == MB_DEFBUTTON1)
            pMsg->SetActiveChild(pMsg->m_pBtn1);
        else if ((uType & 0xff00) == MB_DEFBUTTON2)
            pMsg->SetActiveChild(pMsg->m_pBtn2);
        else
            pMsg->SetActiveChild(pMsg->m_pBtn3);
        break;
    case MB_YESNOCANCEL:
        pMsg->m_pBtn1 = new CECButton(10, pMsg->Height() - 4, pMsg->Width() / 2 - 5 - 10);
        pMsg->m_pBtn1->SetParent(pMsg);
        pMsg->m_pBtn1->SetTitle(m_strBtnText[IDYES]);
        pMsg->m_pBtn1->SetData((void*)IDYES);
        
        pMsg->m_pBtn2 = new CECButton(10, pMsg->m_pBtn1->Top(), pMsg->m_pBtn1->Right());
        pMsg->m_pBtn2->SetParent(pMsg);
        pMsg->m_pBtn2->SetTitle(m_strBtnText[IDNO]);
        pMsg->m_pBtn2->SetData((void*)IDNO);
        
        pMsg->m_pBtn3 = new CECButton(10, pMsg->m_pBtn2->Top(), pMsg->m_pBtn2->Right());
        pMsg->m_pBtn3->SetParent(pMsg);
        pMsg->m_pBtn3->SetTitle(m_strBtnText[IDCANCEL]);
        pMsg->m_pBtn3->SetData((void*)IDCANCEL);

        pMsg->m_nEsc    = IDCANCEL;
        if ((uType & 0xff00) == MB_DEFBUTTON1)
            pMsg->SetActiveChild(pMsg->m_pBtn1);
        else if ((uType & 0xff00) == MB_DEFBUTTON2)
            pMsg->SetActiveChild(pMsg->m_pBtn2);
        else
            pMsg->SetActiveChild(pMsg->m_pBtn3);
        break;
    case MB_YESNO:
        pMsg->m_pBtn1 = new CECButton(10, pMsg->Height() - 4, pMsg->Width() / 2 - 5 - 5);
        pMsg->m_pBtn1->SetParent(pMsg);
        pMsg->m_pBtn1->SetTitle(m_strBtnText[IDYES]);
        pMsg->m_pBtn1->SetData((void*)IDYES);
        
        pMsg->m_pBtn2 = new CECButton(10, pMsg->m_pBtn1->Top(), pMsg->m_pBtn1->Right());
        pMsg->m_pBtn2->SetParent(pMsg);
        pMsg->m_pBtn2->SetTitle(m_strBtnText[IDNO]);
        pMsg->m_pBtn2->SetData((void*)IDNO);

        pMsg->m_nEsc    = IDNO;
        if ((uType & 0xff00) == MB_DEFBUTTON1)
            pMsg->SetActiveChild(pMsg->m_pBtn1);
        else
            pMsg->SetActiveChild(pMsg->m_pBtn2);
        break;
    case MB_RETRYCANCEL:
        pMsg->m_pBtn1 = new CECButton(10, pMsg->Height() - 4, pMsg->Width() / 2 - 5 - 5);
        pMsg->m_pBtn1->SetParent(pMsg);
        pMsg->m_pBtn1->SetTitle(m_strBtnText[IDRETRY]);
        pMsg->m_pBtn1->SetData((void*)IDRETRY);
        
        pMsg->m_pBtn2 = new CECButton(10, pMsg->m_pBtn1->Top(), pMsg->m_pBtn1->Right());
        pMsg->m_pBtn2->SetParent(pMsg);
        pMsg->m_pBtn2->SetTitle(m_strBtnText[IDCANCEL]);
        pMsg->m_pBtn2->SetData((void*)IDCANCEL);
        pMsg->m_nEsc    = IDCANCEL;
        if ((uType & 0xff00) == MB_DEFBUTTON1)
            pMsg->SetActiveChild(pMsg->m_pBtn1);
        else
            pMsg->SetActiveChild(pMsg->m_pBtn2);
        break;
    default:
        break;
    }

    if (pMsg->m_pBtn1 != NULL)
    {
        pMsg->m_pBtn1->SetClick2Form(true);
        pMsg->m_pBtn1->OnClick.Object   = pMsg;
        pMsg->m_pBtn1->OnClick.Method   = (CECButton::TDoClick)&CECMsgBox::DoBtnClick;
    }

    if (pMsg->m_pBtn2 != NULL)
    {
        pMsg->m_pBtn2->SetClick2Form(true);
        pMsg->m_pBtn2->OnClick.Object   = pMsg;
        pMsg->m_pBtn2->OnClick.Method   = (CECButton::TDoClick)&CECMsgBox::DoBtnClick;
    }

    if (pMsg->m_pBtn3 != NULL)
    {
        pMsg->m_pBtn3->SetClick2Form(true);
        pMsg->m_pBtn3->OnClick.Object   = pMsg;
        pMsg->m_pBtn3->OnClick.Method   = (CECButton::TDoClick)&CECMsgBox::DoBtnClick;
    }

    result = pMsg->ShowModal();
    delete pMsg;
    if (pOwner != NULL)
        pOwner->Refresh();
    return result;
}

void CECMsgBox::SetBtnText(const KYString& strBtnTest)
{
    TKYStringList   aList;
    aList.SetText(strBtnTest, "|");
    
    for (int i = 1; i < aList.Count(); i ++)
    {
        if (i >= 9)
            break;
        
        m_strBtnText[i] = aList.Item(i);
    }
    m_strBtnText[0] = m_strBtnText[1];
}

void CECMsgBox::DoBtnClick(TObject* Sender)
{
    m_nModalResult = (long)((CECButton*)Sender)->Data();
}


////////////////////////////////////////////////////////////////////////////////
// CECControl
TKYCritSect* CECControl::m_pLock = NULL;

void CECControl::InitStatic()
{
    m_pLock = new TKYCritSect();
    setlocale(LC_ALL, "");
    initscr();
    cbreak();
    noecho();
    raw();
    keypad(stdscr, TRUE);

    // 隐藏光标    
    curs_set(0);
    /*
    COLOR_BLACK
    COLOR_RED
    COLOR_GREEN
    COLOR_YELLOW
    COLOR_BLUE
    COLOR_MAGENTA
    COLOR_CYAN
    COLOR_WHITE
    */
    if (has_colors())
    {
        start_color();
        init_pair(1, COLOR_CYAN,    COLOR_BLACK);
        init_pair(2, COLOR_GREEN,   COLOR_BLACK);
        init_pair(3, COLOR_YELLOW,  COLOR_BLACK);
        init_pair(4, COLOR_YELLOW,  COLOR_BLACK);
        init_pair(5, COLOR_RED,     COLOR_BLACK);
        init_pair(6, COLOR_BLUE,    COLOR_BLACK);
        init_pair(7, COLOR_MAGENTA, COLOR_BLACK);
        init_pair(8, COLOR_RED,     COLOR_BLACK);
        init_pair(9, COLOR_BLACK,   COLOR_YELLOW);
    }

    CECMsgBox::SetBtnText("Ok|Ok|Cancel|Abort|Retry|Ignore|Yes|No|Close");
}

void CECControl::FreeStatic()
{
    endwin();
    FreeAndNil(m_pLock);
}

CECControl::CECControl()
: m_nLeft(2), m_nTop(4), m_nWidth(40), m_nHeight(20),
  m_nForeColor(0), m_nBackColor(0), m_pWin(NULL), m_pPnl(NULL),
  m_bVisible(false), m_pParent(NULL), m_nActiveChild(-1), m_nTabOrder(-1),
  m_bActive(false), m_bTabStop(true), m_nType(CT_BASE), m_bShowTitle(true),
  m_bShowBorder(true), m_nDefChild(-1), m_pData(NULL), m_bEnabled(true),
  m_pLeftCtrl(NULL), m_pRightCtrl(NULL), m_pTopCtrl(NULL), m_pBottomCtrl(NULL)
{
    m_pChilds = new TKYList();
    OnKeyPress.Object   = NULL;
    OnKeyPress.Method   = NULL;
    OnActiveChildChanged.Object = NULL;
    OnActiveChildChanged.Method = NULL;
    m_pWin = newwin(m_nHeight, m_nWidth, m_nTop, m_nLeft);
    m_pPnl = new_panel(m_pWin);
    hide_panel(m_pPnl);
    keypad(m_pWin, TRUE);
}
    
CECControl::CECControl(int nLines, int nCols, int begin_y, int begin_x)
: m_nForeColor(0), m_nBackColor(0), m_pWin(NULL), m_pPnl(NULL),
  m_bVisible(false), m_pParent(NULL), m_nActiveChild(-1), m_nTabOrder(-1),
  m_bActive(false), m_bTabStop(true), m_nType(CT_BASE), m_bShowTitle(true),
  m_bShowBorder(true), m_nDefChild(-1), m_pData(NULL), m_bEnabled(true),
  m_pLeftCtrl(NULL), m_pRightCtrl(NULL), m_pTopCtrl(NULL), m_pBottomCtrl(NULL)
{
    LockPaint();
    m_nTop              = begin_y;
    m_nLeft             = begin_x;
    m_nHeight           = nLines;
    m_nWidth            = nCols;
     
    m_pChilds = new TKYList();
    OnKeyPress.Object   = NULL;
    OnKeyPress.Method   = NULL;
    OnActiveChildChanged.Object = NULL;
    OnActiveChildChanged.Method = NULL;
    m_pWin = newwin(m_nHeight, m_nWidth, m_nTop, m_nLeft);
    m_pPnl = new_panel(m_pWin);
    hide_panel(m_pPnl);
    keypad(m_pWin, TRUE);
    UnlockPaint();
}

CECControl::~CECControl()
{
    LockPaint();
    del_panel(m_pPnl);
    m_pPnl = NULL;
    delwin(m_pWin);
    m_pWin = NULL;
    FreeAndNil(m_pChilds);
    UnlockPaint();
}

    
bool CECControl::DoKeyPress(TObject* Sender, int nKey)
{
    if (m_nActiveChild == -1)
    {
        if (m_bVisible && OnKeyPress.Method != NULL && m_bEnabled)
            return ((TObject*)OnKeyPress.Object->*OnKeyPress.Method)(Sender, nKey);
    }
    else
    {
        CECControl* p = (CECControl*)m_pChilds->Item(m_nActiveChild);
        if (m_bVisible && NULL != p && p->m_bVisible && p->m_bEnabled)
        {
            if (p->OnKeyPress.Method != NULL)
            {
                if (!((TObject*)p->OnKeyPress.Object->*(p->OnKeyPress).Method)(Sender, nKey))
                {
                    if (!p->DoKeyPress((TObject*)p, nKey))
                    {
                        if (OnKeyPress.Method != NULL)
                            return ((TObject*)OnKeyPress.Object->*OnKeyPress.Method)(Sender, nKey);
                    }
                    else
                        return true;
                }
            }
            else if (!p->DoKeyPress((TObject*)p, nKey))
            {
                if (OnKeyPress.Method != NULL)
                    return ((TObject*)OnKeyPress.Object->*OnKeyPress.Method)(Sender, nKey);
            }
            else
                return true;
        }
    }
        
    return false;
}

int CECControl::AddChild(CECControl* pChild)
{
    //pChild->SetLeft(pChild->Left());
    //pChild->SetTop(pChild->Top());
    //pChild->SetHeight(pChild->Height());
    //pChild->SetWidth(pChild->Width());
    int nIndex = m_pChilds->Add(pChild);
    pChild->m_nTabOrder = nIndex;
}

void CECControl::DelChild(CECControl* pChild)
{
    m_pChilds->Delete(pChild);
}

void CECControl::SetVisible(bool bVisible)
{
    if (m_bVisible != bVisible)
    {
        m_bVisible = bVisible;
        //m_bTabStop = bVisible;
        /* Delete by pqb 2010-5-17
        if (m_bVisible)
            top_panel(m_pPnl);
        else
            hide_panel(m_pPnl);
        */
        Paint(true);
    }
}

void CECControl::SetTabStop(bool bStop)
{
    if (m_bTabStop != bStop)
    {
        m_bTabStop = bStop;
    }
}

void CECControl::SetShowTitle(bool bShowTitle)
{
    if (m_bShowTitle != bShowTitle)
    {
        m_bShowTitle = bShowTitle;
    }
}

void CECControl::SetShowBorder(bool bShowBorder)
{
    if (m_bShowBorder != bShowBorder)
    {
        m_bShowBorder = bShowBorder;
    }
}

void CECControl::SetTitle(const KYString& strTitle)
{
    if (m_strTitle != strTitle)
    {
        m_strTitle = strTitle;
        //Paint();
    }
}

void CECControl::SetWindow(WINDOW* pWin)
{
    if (pWin != m_pWin)
    {
        m_pWin = pWin;
        Paint(true);
    }
}

void CECControl::SetTop(int nTop)
{
    if (nTop < 0)
        nTop = 0;

    int nOld = Top();
    if ((NULL != m_pParent) && nTop + Height() > m_pParent->Height() + (int)(!m_pParent->m_bShowBorder))
        nTop = m_pParent->Height() - Height() + (int)(!m_pParent->m_bShowBorder);
    
    if (Top() != nTop)
    {
        if (NULL != m_pParent)
            nTop = nTop + m_pParent->Top();
        LockPaint();
        if (mvwin(m_pWin, nTop, m_nLeft) == OK)
        {
            if (NULL != m_pParent)
                m_pParent->Refresh();
            else
                clear();
            m_nTop = nTop;
            for (int i = 0; i < m_pChilds->Count(); i ++)
            {
                CECControl* p = (CECControl*)m_pChilds->Item(i);
                p->SetTop(p->Top() + nTop - nOld);
            }
            //Paint();
        }
        UnlockPaint();
    }
}

int CECControl::Left() const
{
    if (NULL == m_pParent)
        return m_nLeft;
    return m_nLeft - m_pParent->Left();
}

int CECControl::Top() const
{
    if (NULL == m_pParent)
        return m_nTop;
    return m_nTop - m_pParent->Top();
}
    
void CECControl::SetLeft(int nLeft)
{
    if (nLeft < 0)
        nLeft = 0;
    
    int nOld = Left();
    if (NULL != m_pParent && (nLeft + Width() > m_pParent->Width() + (int)(!m_pParent->m_bShowBorder)))
        nLeft = m_pParent->Width() - Width() + (int)(!m_pParent->m_bShowBorder);
    
    if (Left() != nLeft)
    {
        if (NULL != m_pParent)
            nLeft = nLeft + m_pParent->Left();

        LockPaint();
        if (OK == mvwin(m_pWin, m_nTop, nLeft))
        {
            if (NULL != m_pParent)
                m_pParent->Refresh();
            else
                clear();

            m_nLeft = nLeft;
            for (int i = 0; i < m_pChilds->Count(); i ++)
            {
                CECControl* p = (CECControl*)m_pChilds->Item(i);
                p->SetLeft(p->Left() + nLeft - nOld);
            }
            //Paint();
        }
        UnlockPaint();
    }
}

void CECControl::SetWidth(int nWidth)
{
    if (nWidth < 0)
        nWidth = 0;
        
    if ((NULL != m_pParent) && (nWidth + Left() > m_pParent->Width()))
        nWidth = m_pParent->Width() - Left();
        
    if (m_nWidth != nWidth)
    {
        LockPaint();
        werase(m_pWin);
        if (OK == wresize(m_pWin, m_nHeight, nWidth))
        {
            if (m_nWidth > nWidth)
            {
                if (NULL != m_pParent)
                    m_pParent->Refresh();
                else
                {
                    clear();
                    refresh();
                }
            }
            m_nWidth = nWidth;
        }
        //Paint();
        UnlockPaint();
    }
}

void CECControl::SetHeight(int nHeight)
{
    if (nHeight < 0)
        nHeight = 0;
        
    if ((NULL != m_pParent) && (nHeight + Top() > m_pParent->Height()))
        nHeight = m_pParent->Height() - Top();

    if (m_nHeight != nHeight)
    {
        LockPaint();
        werase(m_pWin);
        if (OK == wresize(m_pWin, nHeight, m_nWidth))
        {
            if (m_nHeight > nHeight)
            {
                if (NULL != m_pParent)
                    m_pParent->Refresh();
                else
                {
                    clrtobot();
                    refresh();
                }
            }
            m_nHeight = nHeight;
        }
        UnlockPaint();
        //Paint();
    }
}

void CECControl::SetForeColor(chtype ch)
{
    if (m_nForeColor != ch)
    {
        m_nForeColor = ch;
        //Paint();
    }
}

void CECControl::SetBackColor(chtype ch)
{
    if (m_nBackColor != ch)
    {
        m_nBackColor = ch;
        //Paint();
    }
}

void CECControl::SetParent(CECControl* pParent)
{
    if (m_pParent != pParent)
    {
        if (NULL != pParent)
        {
            pParent->AddChild(this);
        }
        else if (NULL != m_pParent)
        {
            m_pParent->DelChild(this);
        }
        m_pParent = pParent;
        // Modify by pqb 2010-4-29
        /*=================================
        SetLeft(Left());
        SetTop(Top());
        =================================*/
        SetLeft(Left() + pParent->Left());
        SetTop(Top() + pParent->Top());
        /*===============================*/
        SetWidth(Width());
        SetHeight(Height());
    }
}

void CECControl::Refresh()
{
    if (!m_bVisible)
        return;
        
    //if (NULL != m_pParent)
    //    m_pParent->Refresh();
    Paint(true);
    LockPaint();
    wrefresh(m_pWin);
    UnlockPaint();
}

bool CECControl::First()
{
    int nOldActiveChild  = m_nActiveChild;

    m_nActiveChild = -1;
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);

    return true;
}

bool CECControl::Next()
{
    bool bPaint = false;
    if (!m_bVisible)
        return false;
    
    int nOldActiveChild = m_nActiveChild;
    if (m_pChilds->Count() == 0)
    {
        m_nActiveChild = -1;
        return false;
        if (NULL != m_pParent)
            return m_pParent->Next();
    }
    else if (m_nActiveChild + 1 < m_pChilds->Count())
    {
        // 0   A   Cur  B   Count -1
        // |--------|-----------|
        //int nOldActiveChild = m_nActiveChild;
        
        // 遍历 B 区
        CECControl* p = NULL;
        while (m_nActiveChild + 1 < m_pChilds->Count())
        {
            m_nActiveChild ++;
            p = (CECControl*)m_pChilds->Item(m_nActiveChild);
            if (NULL != p && p->CanFocus())// p->m_bVisible && p->m_bTabStop && p->m_bEnabled)
            {
                bPaint = true;
                break;
            }
        }

        if (m_nActiveChild + 1 == m_pChilds->Count() && p && !p->CanFocus())// !p->m_bTabStop)
        {
            p = NULL;
            m_nActiveChild = -1;
            // 遍历 A 区
            while (m_nActiveChild + 1 < nOldActiveChild)
            {
                m_nActiveChild ++;
                CECControl* p = (CECControl*)m_pChilds->Item(m_nActiveChild);
                if (NULL != p && p->m_bVisible && p->m_bTabStop && p->m_bEnabled)
                {
                    bPaint = true;
                    break;
                }
            }
        }

    }
    else
    {
        // 0         A         Cur
        // |--------------------|
        //m_nActiveChild = 0;
        m_nActiveChild = -1;
        while (m_nActiveChild + 1 < m_pChilds->Count())
        {
            m_nActiveChild ++;
            CECControl* p = (CECControl*)m_pChilds->Item(m_nActiveChild);
            if (NULL != p && p->m_bVisible && p->m_bTabStop && p->m_bEnabled)
            {
                bPaint = true;
                break;
            }
        }
    }
    
    if (!bPaint)
        m_nActiveChild = -1;
    
    // 没有下一个可以设置活动焦点的控件则设置原活动控件
    if (nOldActiveChild != m_nActiveChild && m_nActiveChild == -1)
    {
        m_nActiveChild = nOldActiveChild;
    }
    Paint(true);
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);
    return true;
}

bool CECControl::Prior()
{
    bool bPaint = false;
    if (!m_bVisible)
        return false;

    int nOldActiveChild = m_nActiveChild;
    
    if (m_pChilds->Count() == 0)
    {
        m_nActiveChild = -1;
        if (NULL != m_pParent)
            return m_pParent->Prior();
    }
    else if (m_nActiveChild > 0)
    {
        // 0   A   Cur  B   Count -1
        // |--------|-----------|
        int nOldActiveChild = m_nActiveChild;

        // 遍历 A 区
        CECControl* p = NULL;
        while (m_nActiveChild > 0)
        {
            m_nActiveChild --;
            p = (CECControl*)m_pChilds->Item(m_nActiveChild);
            if (NULL != p && p->m_bVisible && p->m_bTabStop && p->m_bEnabled)
            {
                bPaint = true;
                break;
            }
        }

        if (m_nActiveChild == 0 && p && !p->m_bTabStop)
        {
            p = NULL;
            m_nActiveChild = m_pChilds->Count();
            // 遍历 B 区
            while (m_nActiveChild > nOldActiveChild)
            {
                m_nActiveChild --;
                CECControl* p = (CECControl*)m_pChilds->Item(m_nActiveChild);
                if (NULL != p && p->m_bVisible && p->m_bTabStop && p->m_bEnabled)
                {
                    bPaint = true;
                    break;
                }
            }
        }

    }
    else    // if (m_nActiveChild <= 0)
    {
        // Cur         A      Count -1
        // |--------------------|
        //m_nActiveChild = m_pChilds->Count() - 1;
        m_nActiveChild = m_pChilds->Count();
        while (m_nActiveChild > 0)
        {
            m_nActiveChild --;
            CECControl* p = (CECControl*)m_pChilds->Item(m_nActiveChild);
            if (NULL != p && p->m_bVisible && p->m_bTabStop && p->m_bEnabled)
            {
                bPaint = true;
                break;
            }
        }
    }
    
    if (!bPaint)
        m_nActiveChild = -1;
    
    Paint(true);
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);
    
    return true;
}

bool CECControl::LeftCtrl()
{
    bool bPaint = false;
    if (!m_bVisible)
        return false;
    
    int nOldActiveChild = m_nActiveChild;
    if (m_pChilds->Count() == 0)
    {
        m_nActiveChild = -1;
        return false;
    }
    else
    {
        CECControl* pCtrl = (CECControl*)m_pChilds->Item(m_nActiveChild);

        if (pCtrl != NULL && pCtrl->CanFocus())
            pCtrl = pCtrl->m_pLeftCtrl;

        while (pCtrl != NULL)
        {
            if (pCtrl->CanFocus())
            {
                m_nActiveChild = pCtrl->m_nTabOrder;
                bPaint = true;
                break;
            }
            else
            {
                pCtrl = pCtrl->m_pLeftCtrl;
            }
        }
        
        if (pCtrl == NULL)
        {
            Prior();
            return false;
        }
    }
    
    if (!bPaint)
        m_nActiveChild = -1;
    
    // 没有下一个可以设置活动焦点的控件则设置原活动控件
    if (nOldActiveChild != m_nActiveChild && m_nActiveChild == -1)
    {
        m_nActiveChild = nOldActiveChild;
    }
    Paint(true);
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);
    return true;
}

bool CECControl::RightCtrl()
{
    bool bPaint = false;
    if (!m_bVisible)
        return false;
    
    int nOldActiveChild = m_nActiveChild;
    if (m_pChilds->Count() == 0)
    {
        m_nActiveChild = -1;
        return false;
    }
    else
    {
        CECControl* pCtrl = (CECControl*)m_pChilds->Item(m_nActiveChild);

        if (pCtrl != NULL && pCtrl->CanFocus())
            pCtrl = pCtrl->m_pRightCtrl;

        while (pCtrl != NULL)
        {
            if (pCtrl->CanFocus())
            {
                m_nActiveChild = pCtrl->m_nTabOrder;
                bPaint = true;
                break;
            }
            else
            {
                pCtrl = pCtrl->m_pRightCtrl;
            }
        }
        
        if (pCtrl == NULL)
        {
            Next();
            return false;
        }
    }
    
    if (!bPaint)
        m_nActiveChild = -1;
    
    // 没有下一个可以设置活动焦点的控件则设置原活动控件
    if (nOldActiveChild != m_nActiveChild && m_nActiveChild == -1)
    {
        m_nActiveChild = nOldActiveChild;
    }
    Paint(true);
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);
    return true;
}

bool CECControl::TopCtrl()
{
    bool bPaint = false;
    if (!m_bVisible)
        return false;
    
    int nOldActiveChild = m_nActiveChild;
    if (m_pChilds->Count() == 0)
    {
        m_nActiveChild = -1;
        return false;
    }
    else
    {
        CECControl* pCtrl = (CECControl*)m_pChilds->Item(m_nActiveChild);
        
        if (pCtrl != NULL && pCtrl->CanFocus())
            pCtrl = pCtrl->m_pTopCtrl;

        while (pCtrl != NULL)
        {
            if (pCtrl->CanFocus())
            {
                m_nActiveChild = pCtrl->m_nTabOrder;
                bPaint = true;
                break;
            }
            else
            {
                pCtrl = pCtrl->m_pTopCtrl;
            }
        }
        
        if (pCtrl == NULL)
        {
            Prior();
            return false;
        }
    }
    
    if (!bPaint)
        m_nActiveChild = -1;
    
    // 没有下一个可以设置活动焦点的控件则设置原活动控件
    if (nOldActiveChild != m_nActiveChild && m_nActiveChild == -1)
    {
        m_nActiveChild = nOldActiveChild;
    }
    Paint(true);
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);
    return true;
}

bool CECControl::BottomCtrl()
{
    bool bPaint = false;
    if (!m_bVisible)
        return false;
    
    int nOldActiveChild = m_nActiveChild;
    if (m_pChilds->Count() == 0)
    {
        m_nActiveChild = -1;
        return false;
    }
    else
    {
        CECControl* pCtrl = (CECControl*)m_pChilds->Item(m_nActiveChild);

        if (pCtrl != NULL && pCtrl->CanFocus())
            pCtrl = pCtrl->m_pBottomCtrl;

        while (pCtrl != NULL)
        {
            if (pCtrl->CanFocus())
            {
                m_nActiveChild = pCtrl->m_nTabOrder;
                bPaint = true;
                break;
            }
            else
            {
                pCtrl = pCtrl->m_pBottomCtrl;
            }
        }
        
        if (pCtrl == NULL)
        {
            Next();
            return false;
        }
    }
    
    if (!bPaint)
        m_nActiveChild = -1;
    
    // 没有下一个可以设置活动焦点的控件则设置原活动控件
    if (nOldActiveChild != m_nActiveChild && m_nActiveChild == -1)
    {
        m_nActiveChild = nOldActiveChild;
    }
    Paint(true);
    if (nOldActiveChild != m_nActiveChild)
        DoActiveChildChanged((TObject*)this);
    return true;
}

bool CECControl::RadioBoxCheck(CECControl* pItem)
{
    if (pItem->Type() != CT_RADIOBOX || 
        ((CECRadioBox*)pItem)->m_pGroupBox != NULL)
        return false;
        
    int nIndex = m_pChilds->IndexOf(pItem);    
    if (nIndex < 0)
        return false;
    
    CECRadioBox* pRadioBox = NULL;
    CECControl* pControl = NULL;
    for (int i = 0; i < m_pChilds->Count(); i++)
    {
        pControl = (CECControl*)m_pChilds->Item(i);
        if (pControl != NULL && pControl->Type() == CT_RADIOBOX)
            pRadioBox = (CECRadioBox*)pControl;
        
        if (pRadioBox != NULL && i != nIndex && pRadioBox->IsChecked())
        {
            pRadioBox->SetChecked(false);
        }
        
        pRadioBox = NULL;
    }

    return true;
}

bool CECControl::IsChildActive(CECControl* pChild)
{
    int nIndex = m_pChilds->IndexOf(pChild);    
    if (nIndex < 0)
        return false;
    
    return m_nActiveChild == nIndex;
}

bool CECControl::SetActiveChild(CECControl* pChild)
{
    int nOldActive = m_nActiveChild;
    if (pChild == NULL)
    {
        m_nActiveChild = -1;
    }
    else if ((long)pChild == -1)
    {
        m_nActiveChild = m_nDefChild;
    }
    else
    {
        int nIndex = m_pChilds->IndexOf(pChild);       
        if (nIndex < 0)
            return false;
    
        m_nActiveChild = nIndex;
    }

    if (m_nActiveChild != nOldActive)
    {
        Paint(true);
        DoActiveChildChanged((TObject*)this);
    }
    return true;
}

CECControl* CECControl::ActiveChild()
{
    if (m_nActiveChild >= 0 && m_nActiveChild < m_pChilds->Count())
        return (CECControl*)m_pChilds->Item(m_nActiveChild);
        
    return NULL;
}

bool CECControl::SetDefaultChild(CECControl* pChild)
{
    int nIndex = m_pChilds->IndexOf(pChild);       
    if (nIndex < 0)
        return false;
    
    m_nDefChild = nIndex;

    return true;
}

void CECControl::DoActiveChildChanged(TObject* Sender)
{
    if (OnActiveChildChanged.Method != NULL)
        ((TObject*)OnActiveChildChanged.Object->*OnActiveChildChanged.Method)(Sender);
}


bool CECControl::Visible() const
{
    if (m_pParent != NULL)
        return m_bVisible && m_pParent->Visible();

    return m_bVisible;
}

////////////////////////////////////////////////////////////////////////////////
// CECForm
int CECForm::m_nCount   = 0;

CECForm::CECForm(int nLines, int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(nLines, nCols, begin_y, begin_x)
{
    m_nType = CT_FORM;
    m_nCount ++;
    m_strTitle.Format("Form%d", m_nCount);
    m_nModalResult = MR_CANCEL;
    m_nForeColor = COLOR_NORMAL;
    m_bVisible = false;
}

CECForm::~CECForm()
{
    m_nCount --;
}

void CECForm::Paint(bool bRefresh)
{
    if (Visible())
    {
        LockPaint();
        int startx, starty, height, width;
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        if (m_bShowBorder)
            box(m_pWin, 0, 0);
        //print_in_middle(m_pWin, 1, 0, width, m_strTitle, COLOR_PAIR(3));
        if (m_bShowTitle)
        {
            print_in_middle(m_pWin, 1, 0, width, m_strTitle, m_nForeColor | A_BOLD);
            mvwhline(m_pWin, 2, 1, ACS_HLINE, width -2);
            mvwaddch(m_pWin, 2, 0, ACS_LTEE);
            mvwaddch(m_pWin, 2, width - 1, ACS_RTEE);
        }
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        
        for (int i = 0; i < m_pChilds->Count(); i ++)
        {
            CECControl* p = (CECControl*)m_pChilds->Item(i);
            p->m_bActive = ((p->TabOrder() == m_nActiveChild) && (m_nActiveChild != -1));
            p->Paint();
        }
        update_panels();
        doupdate();
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}

void CECForm::Show()
{
    SetLeft(Left());
    SetTop(Top());
    SetHeight(Height());
    SetWidth(Width());
    m_bVisible = true;    
    OnShow();
    Paint();
}

void CECForm::Hide()
{
    m_bVisible = false;
}

void CECForm::Close()
{
    m_bVisible = false;
    Paint();
}

int CECForm::ShowModal()
{
    int c = 0;
    bool bExit = false;
    int nLastKey = 0;

    SetLeft(Left());
    SetTop(Top());
    SetHeight(Height());
    SetWidth(Width());

    m_bVisible = true;
    m_nModalResult = MR_CANCEL;
    OnShow();
    Paint();

    while((c = wgetch(m_pWin)) && !bExit)
    {
        bExit = !DoKeyPress((TObject*)this, c);
        if (bExit)
            break;
    }
    
    m_bVisible = false;
    Paint();

    if (NULL != m_pParent)
        m_pParent->Paint();

    return m_nModalResult;
}

////////////////////////////////////////////////////////////////////////////////
// CECLabel
int CECLabel::m_nCount = 0;

CECLabel::CECLabel(int nRows, int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(nRows, nCols, begin_y, begin_x)
{
    m_nType = CT_LABLE;
    m_nCount ++;
    m_strTitle.Format("Label%d", m_nCount);
    LockPaint();
    top_panel(m_pPnl);
    m_bVisible = true;
    m_bTabStop = false;
    scrollok(m_pWin, nRows > 1);
    UnlockPaint();
}

CECLabel::~CECLabel()
{
    m_nCount --;
}


static KYString CutGBKStr(KYString& ASrc, int nLen)
{
    KYString result;
    int nPos = 0;
    bool bLastMul = false;
    for (int i = 1; i < nLen && i <= ASrc.Length(); i ++)
    {
        if ((unsigned char)ASrc[i] <= 0x7f)
        {
            nPos ++;
            bLastMul = false;
        }
        else if (!bLastMul)
        {
            bLastMul = true;
        }
        else // if (bLastMul)
        {
            bLastMul = false;
            nPos += 2;
        }
    }
    
    if (nPos > 0)
    {
        result = Copy(ASrc, 1, nPos);
        ASrc.Delete(1, nPos);
    }
    return result;
}


void CECLabel::Paint(bool bRefresh)
{
    int startx, starty, height, width;
    if (Visible())
    {
        LockPaint();
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        wmove(m_pWin, 0, 0);
        wclrtobot(m_pWin);
        print_in_yx(m_pWin, 0, 0, m_strTitle, COLOR_CUR);//COLOR_PAIR(0));
        
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}



////////////////////////////////////////////////////////////////////////////////
// CECButton
int CECButton::m_nCount = 0;

CECButton::CECButton(int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(3, nCols, begin_y, begin_x)
{
    m_nType = CT_BUTTON;
    //OnKeyPress.Object = this;
    //OnKeyPress.Method = (CECControl::TDoKeyPress)&CECButton::DoKeyPress;
    OnClick.Object = NULL;
    OnClick.Method = NULL;
    
    m_bDefault  = true;
    m_nCount ++;
    m_strTitle.Format("Button%d", m_nCount);
    m_nTag = 0;
    m_bClick2Form = false;
    m_bVisible = true;
}
CECButton::~CECButton()
{
    m_nCount --;
}

void CECButton::SetEnabled(bool bEnable)
{
    if (bEnable)
    {
        m_bTabStop = true;
        m_bEnabled = true;
    }
    else
    {
        m_bTabStop = false;
        m_bEnabled = false;
    }
    Paint(true);
}

void CECButton::Paint(bool bRefresh)
{
    if (Visible())
    {
        LockPaint();
        int startx, starty, height, width;
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        wmove(m_pWin, 0, 0);
        wclrtobot(m_pWin);
        
        wattron(m_pWin, COLOR_CUR);
        box(m_pWin, 0, 0);
        wattroff(m_pWin, COLOR_CUR);
        print_in_middle(m_pWin, 1, 0, width, m_strTitle, COLOR_CUR);

        show_panel(m_pPnl);
        top_panel(m_pPnl);
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }

}

void CECButton::Show()
{
    int c = 0;
    bool bExit = false;
    int nLastKey = 0;
    SetLeft(Left());
    SetTop(Top());
    SetHeight(Height());
    SetWidth(Width());
    Paint();
    while((c = wgetch(m_pWin)) && !bExit)
    {
        bExit = !DoKeyPress((TObject*)this, c);
        if (bExit)
            break;
    }
    return;
}

void CECButton::DoClick(TObject* Sender)
{
    if (OnClick.Method != NULL)
        ((TObject*)OnClick.Object->*OnClick.Method)(Sender);
}

bool CECButton::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;
    
    switch(nKey)
    {
    case 10:    // Enter
    case 32:
        if (m_bDefault)
            DoClick((TObject*)this);
        if (m_bClick2Form)
            bRet = false;
        break;
    case 27:    // Escape
        bRet = false;
        break;
    default:
        bRet = false;
        break;
    }
          

    return bRet;
}

////////////////////////////////////////////////////////////////////////////////
// CECEdit
int CECEdit::m_nCount = 0;

CECEdit::CECEdit(int nCols, int begin_y, int begin_x, int nMaxLen)
    :CECControl::CECControl(1, nCols, begin_y, begin_x)
{
    m_nForeColor = COLOR_NORMAL;
    m_nType = CT_EDIT;
    m_nCount ++;
    m_bVisible = true;
    m_strTitle.Format("Edit%d", m_nCount);
    m_strText = m_strTitle;
    //OnKeyPress.Object = this;
    //OnKeyPress.Method = (CECControl::TDoKeyPress)&CECEdit::DoKeyPress;
    OnExitFocus.Object = NULL;
    OnExitFocus.Method = NULL;
    
    m_bDigital = false;
    m_nMaxLen = nMaxLen;
    m_nMinValue = 0;
    m_nMaxValue = 0;
    
    LockPaint();
    m_pField[1] = NULL;
    m_pField[0] = new_field(1, nCols, 0, 0, 0, 0);

    set_field_back(m_pField[0], A_UNDERLINE | m_nForeColor);// | m_nForeColor);
    if (m_nMaxLen < 0)
        m_nMaxLen = nCols;

    if (m_nMaxLen == 0)
        field_opts_off(m_pField[0], O_STATIC);
    else if (m_nMaxLen > nCols)
    {
        field_opts_off(m_pField[0], O_STATIC);
        set_max_field(m_pField[0], m_nMaxLen);
    }
    field_opts_off(m_pField[0], O_BLANK);
    m_pForm = new_form(m_pField);
    set_form_sub(m_pForm, m_pWin);
    SetText(m_strTitle);
    
    top_panel(m_pPnl);
    post_form(m_pForm);
    m_bShowCurs = false;
    UnlockPaint();
}

CECEdit::~CECEdit()
{
    LockPaint();
    unpost_form(m_pForm);
    free_field(m_pField[0]);
    free_form(m_pForm);
    UnlockPaint();
    m_pForm = NULL;
    m_nCount --;
}

void CECEdit::SetEnabled(bool bEnable)
{
    LockPaint();
    if (bEnable)
    {
        set_field_back(m_pField[0], A_UNDERLINE | COLOR_CUR);//COLOR_PAIR(2));
        m_bTabStop = true;
        m_bEnabled = true;
    }
    else
    {
        set_field_back(m_pField[0], A_UNDERLINE | COLOR_CUR);
        m_bTabStop = false;
        m_bEnabled = false;
    }
    UnlockPaint();
    Paint(true);
}

void CECEdit::SetText(const KYString& strText)
{
    LockPaint();
    if ((m_nMaxLen > 0) && (strText.Length() > m_nMaxLen))
        m_strText = Copy(strText, 1, m_nMaxLen);
    else
        m_strText = strText;
    set_field_buffer(m_pField[0], 0, (const char*)m_strText);
    UnlockPaint();
    Paint(true);
}

void CECEdit::SetDigital(bool bDigital)
{
    m_bDigital = bDigital;
}

void CECEdit::SetValueRange(int nMin, int nMax)
{
    if (m_bDigital && (nMin != nMax))
    {
        m_nMinValue = nMin;
        m_nMaxValue = nMax;
    }
}

// void CECEdit::SetMaxLen(int nMaxLen)
// {
//     if (nMaxLen < 0)
//         m_nMaxLen = 0;
//     else
//         m_nMaxLen = nMaxLen;
// }

void CECEdit::DoExitFocus(TObject* Sender)
{
    LockPaint();
    curs_set(0);
    if (m_bDigital)
        SetIntValue(IntValue());
    else
        SetText(TrimedText());

    m_bShowCurs = false;
    UnlockPaint();
    if (OnExitFocus.Method != NULL)
        ((TObject*)OnExitFocus.Object->*OnExitFocus.Method)(Sender);
}

bool CECEdit::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;
    int nLen = 0;
    
    // 非修改状态不处理键盘消息，按Enter键 进入编辑模式
    if (!m_bShowCurs && nKey != 10)
        return false;

    switch(nKey)
    {
    case 9:     // Table
    case KEY_UP:
    case KEY_DOWN:
    case KEY_NPAGE:
    case KEY_PPAGE:
        form_driver(m_pForm, REQ_VALIDATION);
        SetText(field_buffer(m_pField[0], 0));
        form_driver(m_pForm, REQ_BEG_LINE);
        m_bShowCurs = false;
        m_bActive = false;
        DoExitFocus((TObject*)this);
        bRet = false;
        break;
    case 10:    // Enter
        form_driver(m_pForm, REQ_VALIDATION);
        SetText(field_buffer(m_pField[0], 0));
        m_bShowCurs = true;
        break;
    case 27:    // Escape
        SetText(field_buffer(m_pField[0], 0));
        bRet = false;
        m_bShowCurs = false;
        break;
    case KEY_LEFT:
        if (m_bShowCurs)
            form_driver(m_pForm, REQ_PREV_CHAR);
        else
            bRet = false;//bshowcurs = true;
        break;
    case KEY_RIGHT:
        if (m_bShowCurs)
            form_driver(m_pForm, REQ_NEXT_CHAR);
        else
            bRet = false;//bshowcurs = true;
        break;
    case KEY_BACKSPACE:
    case 8:     // CentOS 5.4 BackSpace Key Value
        form_driver(m_pForm, REQ_DEL_PREV);
        form_driver(m_pForm, REQ_VALIDATION);
        m_bShowCurs = true;
        break;
    case KEY_DC:
        form_driver(m_pForm, REQ_DEL_CHAR);
        form_driver(m_pForm, REQ_VALIDATION);
        m_bShowCurs = true;
        break;
    default:
        if (nKey < 255)
        {
            if (m_bDigital)
            {
                if (nKey >= '0' && nKey <= '9')  
                    form_driver(m_pForm, nKey);

                bRet = true;
            }
            else
            {
                form_driver(m_pForm, nKey);
                bRet = true;
            }
            m_bShowCurs = true;
        }
        else
        {
            bRet = false;
            SetText(field_buffer(m_pField[0], 0));
            form_driver(m_pForm, REQ_BEG_LINE);
            m_bShowCurs = false;
        }
        /*if (m_bDigital)
        {
            char* pszText = field_buffer(m_pField[0], 0);
            nLen = strlen(pszText);
            if (  (nKey >= '0' && nKey <= '9') || // 输入数字
                  // 第1个字符允许输入'-'
                  (nLen == 0 && nKey == '-') ||
                  // 第1个字符不为'-'时第2个才允许接着输入'.'
                  (nLen == 1 && pszText[0] != '-' && nKey == '.') ||
                  // 2个字符后如果没有'.'则可以输入'.'
                  (nLen > 1 && strchr(pszText, '.') == NULL && nKey == '.')  )  
            {
                if (m_nMaxLen != 0)
                {
                    if (nLen < m_nMaxLen)
                        form_driver(m_pForm, nKey);
                }
                else
                {
                    form_driver(m_pForm, nKey);
                }
            }
        }*/
        /*else
        {
            if (m_nMaxLen != 0)
            {
                nLen = strlen(field_buffer(m_pField[0], 0));
                if (nLen < m_nMaxLen)
                    form_driver(m_pForm, nKey);
            }
            else
            {
                form_driver(m_pForm, nKey);
            }
        }*/
        break;
    }
    
    Paint(true);
    if (m_bShowCurs)
        curs_set(2);
    else
        curs_set(0);
        
    return bRet;
}

bool CECEdit::Checked()
{
    return false;//E_OK == form_driver(m_pForm, REQ_VALIDATION);
}

void CECEdit::SetRegExp(const KYString& strRegExp)
{
    /*m_strRegExp = strRegExp;
    if (field_type(m_pField[0]) == TYPE_REGEXP)
        set_field_type(m_pField[0], TYPE_REGEXP, (char*)m_strRegExp);*/
}

void CECEdit::SetType(FIELDTYPE* ft)
{
    /*m_nFieldType = ft;
    if (ft == TYPE_REGEXP && m_strRegExp.Length() > 0)
        set_field_type(m_pField[0], ft, (char*)m_strRegExp);
    else if (ft == TYPE_INTEGER)
        set_field_type(m_pField[0], ft, 0, -9999999, 9999999);*/
}

void CECEdit::Paint(bool bRefresh)
{
    if (Visible())
    {
        LockPaint();
        set_field_back(m_pField[0], A_UNDERLINE | COLOR_CUR);
        set_field_fore(m_pField[0], A_UNDERLINE | COLOR_CUR);
        post_form(m_pForm);
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}

void CECEdit::SetIntValue(int nInt, bool bSigned)
{
    if (bSigned)
        SetText(Format("%d", nInt));
    else
        SetText(Format("%u", (DWord)nInt));
}

int CECEdit::IntValue() const
{
    return StrToInt(Trim(m_strText));
}
////////////////////////////////////////////////////////////////////////////////
// CECListView
int CECListView::m_nCount = 0;

CECListView::CECListView(int nLines, int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(nLines, nCols, begin_y, begin_x)
{
    m_bEnter = false;
    m_nType = CT_LISTVIEW;
    m_nCount ++;
    m_bVisible = true;
    m_strTitle.Format("ListView%d", m_nCount);
    m_bMutliSelect = true;
    m_pLock = new TKYCritSect();
    m_pDataList = new TKYList();
    m_nAvailData    = 0;
    m_nCurPage      = 1;
    m_nSelIndex     = -1;
    m_nCountCurPage = 0;
    m_nActLine      = 0;
    m_nCurLine      = 1;
    m_nCountPerPage = nLines - 2;
    m_nAvailData    = 0;
    m_nScrollPos    = 1;
    getmaxyx(m_pWin, m_nMaxY, m_nMaxX);
    m_pActData = NULL;
    OnItemSelect.Object = NULL;
    OnItemSelect.Method = NULL;
    OnItemEnter.Object  = NULL;
    OnItemEnter.Method  = NULL;
    OnKeyPress.Object = NULL;//this;
    OnKeyPress.Method = NULL;//(CECControl::TDoKeyPress)&CECListView::DoKeyPress;
    m_pHeader   = new TKYStringList();

    //top_panel(m_pPnl);
}

CECListView::~CECListView()
{
    m_nCount --;
    Clear();
    FreeAndNil(m_pDataList);
    FreeAndNil(m_pHeader);
    FreeAndNil(m_pLock);
}

void CECListView::SetSelectMode(bool bMultiSelect)
{
    m_bMutliSelect = bMultiSelect;
    if (!m_bMutliSelect)
        SelectAll(false);
}

int CECListView::AddItem(const KYString& strName, void* pData)
{
    Lock();
    m_nCountPerPage = m_nHeight - 2 + (m_bShowTitle ? -2 : 0);
    
    ListData* pItem = new ListData;
    pItem->strText = strName;
    pItem->bSelected = false;
    pItem->pData = pData;
    pItem->bVisible = true;
    pItem->pSubItems = new TKYStringList();
    
    int nRet = m_pDataList->Add(pItem);
    if (nRet < 0)
    {
        delete pItem->pSubItems;
        delete pItem;
        pItem = NULL;
    }
    m_nAvailData = m_pDataList->Count();
    if (m_nAvailData == 1)
        m_nCurLine = 1;
    
    CalcScroll();
    Unlock();
    Paint(true);
    return nRet;
}

int CECListView::DeleteByName(const KYString& strName)
{
    int nRet = -1;
    
    if (strName.Length() == 0)
        return nRet;
    
    Lock();
    
    ListData* pItem = NULL;
    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        pItem = (ListData*)(m_pDataList->Item(i));
        if (pItem != NULL && CompareText(pItem->strText, strName) == 0)
        {
            int nRet = m_pDataList->Remove(pItem);
            if (nRet >= 0)
            {
                delete pItem->pSubItems;
                delete pItem;
                pItem = NULL;
            }
            break;
        }
    }
    m_nAvailData = m_pDataList->Count();
    
    Unlock();
    Paint(true);
    
    return nRet;
}

void CECListView::DeleteSelected()
{
    Lock();
    
    ListData* pItem = NULL;
    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        pItem = (ListData*)(m_pDataList->Item(i));
        if (pItem != NULL && pItem->bSelected)
        {
            m_pDataList->Remove(pItem);
            delete pItem->pSubItems;
            delete pItem;
            pItem = NULL;
            m_nSelIndex = -1;
            
            i--;
        }
    }
    m_nAvailData = m_pDataList->Count();
    
    Unlock();
    Paint(true);
}

void CECListView::Clear()
{
    Lock();
    
    ListData* pItem = NULL;
    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        pItem = (ListData*)(m_pDataList->Item(i));
        if (pItem != NULL)
        {
            m_pDataList->Remove(pItem);
            delete pItem->pSubItems;
            delete pItem;
            pItem = NULL;
            
            i--;
        }
    }
    m_nAvailData = m_pDataList->Count();
    m_nCurPage      = 1;
    m_nSelIndex     = -1;
    m_nCountCurPage = 0;
    m_nActLine      = 0;
    m_nCurLine      = 1;
    m_nScrollPos    = 1;
    
    Unlock();
}

void CECListView::Select(int nIndex)
{
    ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
    if (pItem)
    {
        pItem->bSelected = !pItem->bSelected;
        if (pItem->bSelected)
        {
            if (m_nSelIndex != -1)
            {
                if (!m_bMutliSelect)
                {
                    pItem = (ListData*)(m_pDataList->Item(m_nSelIndex));
                    if (pItem && m_nSelIndex != nIndex)
                        pItem->bSelected = false;
                    //m_nActLine = nIndex;
                }
            }
            m_nSelIndex = nIndex;
            DoItemSelect((TObject*)this, nIndex);
        }
    }
}

void CECListView::Select(int nIndex, bool bSelected)
{
    ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
    if (pItem && pItem->bSelected != bSelected)
    {
        pItem->bSelected = bSelected;
        if (pItem->bSelected)
        {
            if (m_nSelIndex != -1)
            {
                if (!m_bMutliSelect)
                {
                    pItem = (ListData*)(m_pDataList->Item(m_nSelIndex));
                    if (pItem && m_nSelIndex != nIndex)
                        pItem->bSelected = false;
                    //m_nActLine = nIndex;
                }
            }

            m_nSelIndex = nIndex;
            DoItemSelect((TObject*)this, nIndex);
           // Paint(true);
        }
    }
}

void CECListView::SelectAll(bool bSelected, int nExceptIndex)
{
    if (!m_bMutliSelect)
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(m_nSelIndex));
        if (pItem)
            pItem->bSelected = bSelected;
        return;
    }

    Lock();
    
    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        if (i != nExceptIndex)
        {
            ListData* pItem = (ListData*)(m_pDataList->Item(i));
            if (pItem)
                pItem->bSelected = bSelected;
        }
    }
    
    Unlock();
}

int CECListView::GetNextIndex(int nStartIndex, bool bSelected)
{
    int nRet = -1;
    
    Lock();    
    for (int i = nStartIndex; i < m_pDataList->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(i));
        if ((pItem != NULL) && (pItem->bSelected == bSelected))
        {
            nRet = i;
            break;
        }
    }
    Unlock();
    
    return nRet;
}

KYString CECListView::Name(int nIndex)
{
    KYString strRet("");
    
    Lock();

    if (nIndex < m_pDataList->Count())
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
        if (pItem)
            strRet = pItem->strText;
    }

    Unlock();
    
    return strRet;
}

void* CECListView::ItemData(int nIndex)
{
    void* pRet = NULL;
    
    Lock();

    if (nIndex >= 0 && nIndex < m_pDataList->Count())
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
        if (pItem)
            pRet = pItem->pData;
    }

    Unlock();
    
    return pRet;
}

bool CECListView::SetName(int nIndex, const KYString& strName)
{
    bool bRet = false;
    
    if (strlen((const char*)strName) == 0)
        return false;
    
    Lock();
    if (nIndex >= 0 && nIndex < m_pDataList->Count())
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
        if (pItem)
        {
            pItem->strText = strName;
            bRet = true;
        }
    }    
    Unlock();
    PaintLine(nIndex, true);
    
    return bRet;
}

bool CECListView::SetData(int nIndex, void* pData)
{
    bool bRet = false;
    
    Lock();

    if (nIndex >= 0 && nIndex < m_pDataList->Count())
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
        if (pItem)
        {
            pItem->pData = pData;
            bRet = true;
        }
    }

    Unlock();
    
    return bRet;
}

int CECListView::IndexOfName(const KYString& strName)
{
    int nRet = -1;
    
    if (strName.Length() == 0)
        return nRet;
    
    Lock();    
    ListData* pItem = NULL;
    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        pItem = (ListData*)(m_pDataList->Item(i));
        if (pItem != NULL && CompareText(pItem->strText, strName) == 0)
        {
            nRet = i;
            break;
        }
    }    
    Unlock();
    
    return nRet;
}

void CECListView::GetNames(TKYStringList& NameList)
{
    Lock();

    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(i));
        if (pItem)
        {
            NameList.Add(pItem->strText);
        }
    }

    Unlock();
}

void CECListView::CalcScroll()
{
    if (m_nAvailData - m_nCountPerPage <= 0)
        m_nScrollPos = m_bShowTitle ? 3 : 1;
    else
        m_nScrollPos = m_nCurLine * m_nCountPerPage / (m_nAvailData - m_nCountPerPage) + (m_bShowTitle ? 2 : 0);

    /*
    if (m_nScrollPos > m_nCountPerPage - 1)
        m_nScrollPos = m_nCountPerPage - 1;
    */
    if (m_nScrollPos > m_nCountPerPage + (m_bShowTitle ? 2 : 0))
        m_nScrollPos = m_nCountPerPage + (m_bShowTitle ? 2 : 0);
        
    if (m_nScrollPos <= (m_bShowTitle ? 3 : 1))
    {
        m_nScrollPos = m_bShowTitle ? 3 : 1;
        if (m_nCurLine > 1)
            m_nScrollPos ++;
    }
    else if (m_nScrollPos == m_nCountPerPage + (m_bShowTitle ? 3 : 1) - 1)
    {
        if (m_nCurLine + m_nCountPerPage <= m_nAvailData)
            m_nScrollPos --;
    }

    //refresh();
}

void CECListView::DrawScroll()
{
    if (m_nAvailData > m_nCountPerPage)
    {
        wattron(m_pWin, COLOR_CUR);
        mvwaddch(m_pWin, m_nScrollPos, Width() -1, ACS_CKBOARD);
        wattroff(m_pWin, COLOR_CUR);
    }
}

int CECListView::NextLine()
{
    if (m_nAvailData < m_nCountPerPage)
        return m_nCurLine;
    
    if (m_nCurLine + m_nCountPerPage > m_nAvailData)
        return m_nCurLine;
    
    m_nCurLine ++;

    m_nCurPage = (m_nCurLine - 1) / m_nCountPerPage + 1;
    
    m_pActData = (void*)(m_nActLine + m_nCurLine -1);
    return m_nCurLine;
}

int CECListView::NextActLine()
{
    if (m_nActLine + 1 < m_nCountCurPage)
        m_nActLine ++;
    else
        NextLine();
    
    CalcScroll();
    m_pActData = (void*)(m_nActLine + m_nCurLine -1);
    //Paint(true);
    return m_nActLine;
}

int CECListView::PriorLine()
{
    if (m_nAvailData < m_nCountPerPage)
        return m_nCurLine;
    
    if (m_nCurLine > 1)
        m_nCurLine --;
    else
        return m_nCurLine;

    m_nCurPage = (m_nCurLine - 1) / m_nCountPerPage + 1;
    
    m_pActData = (void*)(m_nActLine + m_nCurLine -1);
    return m_nCurLine;
}

int CECListView::PriorActLine()
{
    if (m_nActLine > 0)
        m_nActLine --;
    else
        PriorLine();
    
    m_pActData = (void*)(m_nActLine + m_nCurLine -1);

    CalcScroll();
    return m_nActLine;
}

int CECListView::NextPage()
{
    if (m_nCountPerPage * m_nCurPage >= m_nAvailData)
        return m_nCurPage;

    m_nCurPage ++;
    if (m_nCountPerPage * m_nCurPage > m_nAvailData)
        m_nCurLine = m_nAvailData - m_nCountPerPage + 1;
    else
        m_nCurLine += m_nCountPerPage;
    
    CalcScroll();
    if (m_nCurLine == 0)
        m_nCurLine = 1;
    
    m_pActData = (void*)(m_nActLine + m_nCurLine -1);
    return m_nCurPage;
}

int CECListView::PriorPage()
{
    if (m_nCurPage == 1)
    {
        m_nCurLine = 1;
        return m_nCurPage;
    }
    
    m_nCurPage --;
    m_nCurLine = (m_nCurPage - 1) * m_nCountPerPage + 1;
    if (m_nCurLine == 0)
        m_nCurLine = 1;

    CalcScroll();
    
    m_pActData = (void*)(m_nActLine + m_nCurLine -1);
    return m_nCurPage;
}

void CECListView::FirstLine()
{
    m_nCurPage      = 1;
    m_nActLine      = 0;
    m_nCurLine      = 1;
    m_pActData = NULL;
    Paint(true);
}

void CECListView::DoItemSelect(TObject* Sender, int nIndex)
{
    if (OnItemSelect.Method != NULL)
        ((TObject*)OnItemSelect.Object->*OnItemSelect.Method)(Sender, nIndex);
}

bool CECListView::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = false;
    
    if (m_bVisible && m_bEnabled && OnKeyPress.Method != NULL)
        bRet = ((TObject*)OnKeyPress.Object->*OnKeyPress.Method)(Sender, nKey);

    if (bRet)
        return true;

    bRet = true;
    switch(nKey)
    {
    case KEY_UP:
        if (m_bEnter)
        {
            PriorActLine();

            if (!m_bMutliSelect)
            {
                SelectAll(false);
                Select((long)m_pActData, true);
            }
            else
                Select((long)m_pActData);
        }
        else
            bRet = false;
        break;
    case KEY_DOWN:
        if (m_bEnter)
        {
            NextActLine();
            if (!m_bMutliSelect)
            {
                SelectAll(false);
                Select((long)m_pActData, true);
            }
            else
                Select((long)m_pActData);
        }
        else
            bRet = false;
        break;
    case KEY_NPAGE:
        if (m_bEnter)
        {
            NextPage();
            if (!m_bMutliSelect)
            {
                SelectAll(false);
                Select((long)m_pActData, true);
            }
            else
                Select((long)m_pActData);
        }
        else
            bRet = false;
        break;
    case KEY_PPAGE:
        if (m_bEnter)
        {
            PriorPage();
            if (!m_bMutliSelect)
            {
                SelectAll(false);
                Select((long)m_pActData, true);
            }
            else
                Select((long)m_pActData);
        }
        else
            bRet = false;
        break;
    case 1:  // Ctrl + A
        if (m_bEnter)
        {
            if (m_bMutliSelect)
                SelectAll(true);
        }
        break;
    case 'I':
        if (m_bEnter)
        {
            if (m_bMutliSelect)
                SelectInv();
        }
        break;
    case 9:     // Table
        //SelectAll(false);
        bRet = false;
        m_bEnter = false;
        break;
    case 10:    // Enter              
        if (!m_bEnter)
        {
            m_pActData = (void*)(m_nActLine + m_nCurLine -1);
            
            //SelectAll(false, (int)m_pActData);
            //Select((int)m_pActData, true);
            if (!m_bMutliSelect)
            {
                SelectAll(false);
                Select((long)m_pActData, true);
            }
            else
                Select((long)m_pActData, true);
            m_bEnter = true;
        }
        else
        {
            //增加 OnEnter 事件, 用来表示在 ListView 中按下Enter键
            DoItemEnter((TObject*)this, SelectedItemIndex());
        }
        break;
    case 27:    // Escape
        SelectAll(false);
        if (m_bEnter)
            m_bEnter = false;
        else
            bRet = false;
        break;
    case 32:    // Space
        m_pActData = (void*)(m_nActLine + m_nCurLine -1);
        if (!m_bMutliSelect)
            SelectAll(false, (long)m_pActData);
        else
            Select((long)m_pActData);
        break;
    case 'd':
    case 'D':
    case KEY_DC:
        //DeleteSelected();
        break;
    default:
        bRet = false;
        break;
    }

    Paint(true);

    return bRet;
}

void CECListView::Paint(bool bRefresh)
{
    if (Visible())
    {
        LockPaint();
        curs_set(0);
        int startx, starty, height, width;
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        m_nCountCurPage = Min(m_nAvailData, m_nCountPerPage);
        wmove(m_pWin, 0, 0);
        wclrtobot(m_pWin);
        
        if (m_bShowBorder)
        {
            wattron(m_pWin, COLOR_CUR);
            box(m_pWin, 0, 0);
            wattroff(m_pWin, COLOR_CUR);
        }
        
        if (m_bShowTitle)
        {
            KYString    strHdr;
            
            for (int i = 0; i < m_pHeader->Count(); i ++)
            {
                int nWidth = (long)m_pHeader->Data(i);
                strHdr += Format(Format("%%-%ds", nWidth), (const char*)LimitCpyStr(m_pHeader->Item(i), nWidth));
            }
            
            wattron(m_pWin, COLOR_CUR);
            mvwprintw(m_pWin, 1, 1, (const char*)LimitCpyStr(strHdr, Width() - 2));
            mvwhline(m_pWin, 2, 2, ACS_HLINE, width -4);
            wattroff(m_pWin, COLOR_CUR);
        }
        
        for (Word w = 0; w < m_nCountPerPage; w ++)
        {
            int nY = w + (m_bShowTitle ? 3 : 1);
            if (w + m_nCurLine > m_nAvailData)
                break;
            
            bool bSelected = false;
            if (w + m_nCurLine -1 >= m_pDataList->Count() || w + m_nCurLine -1 < 0)
                break;
            
            KYString strText = GetItemText(w + m_nCurLine -1, bSelected);
            
            if (m_nActLine == w)
                wattron(m_pWin, A_REVERSE);
            
            if (bSelected)
                wattron(m_pWin, COLOR_LV_SELECT);
            else
                wattron(m_pWin, COLOR_LV_NOSELECT);
            
            mvwprintw(m_pWin, nY, 1, (const char*)Format("%%-%ds", width-2),
                (const char*)LimitCpyStr(strText, width-2));
            
            if (m_nActLine == w)
                wattroff(m_pWin, A_REVERSE);
            if (bSelected)
                wattroff(m_pWin, COLOR_LV_SELECT);
            else
                wattroff(m_pWin, COLOR_LV_NOSELECT);
        }
        DrawScroll();
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
    //wrefresh(m_pWin);
    //refresh();
}


void CECListView::PaintLine(int nIndex, bool bRefresh)
{
    if (Visible())
    {
        if (nIndex >= m_nAvailData)
            return;
        
        m_nCountCurPage = Min(m_nAvailData, m_nCountPerPage);
        Word w = nIndex - m_nCurLine + 1;
        if (w >= m_nCountPerPage)
            return;

        LockPaint();
        curs_set(0);
        int startx, starty, height, width;
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        
        int nY = w + (m_bShowTitle ? 3 : 1);
        bool bSelected = false;
        KYString strText = GetItemText(w + m_nCurLine -1, bSelected);
        
        if (m_nActLine == w)
            wattron(m_pWin, A_REVERSE);
        
        if (bSelected)
            wattron(m_pWin, COLOR_LV_SELECT);
        else
            wattron(m_pWin, COLOR_LV_NOSELECT);
        
        mvwprintw(m_pWin, nY, 1, (const char*)Format("%%-%ds", width-2),
            (const char*)LimitCpyStr(strText, width-2));
        
        if (m_nActLine == w)
            wattroff(m_pWin, A_REVERSE);
        if (bSelected)
            wattroff(m_pWin, COLOR_LV_SELECT);
        else
            wattroff(m_pWin, COLOR_LV_NOSELECT);
        
        update_panels();
        doupdate();
        
        UnlockPaint();
    }
}


void CECListView::DoItemEnter(TObject* Sender, int nIndex)
{
    if (OnItemEnter.Method != NULL)
        ((TObject*)OnItemEnter.Object->*OnItemEnter.Method)(Sender, nIndex);
}

int CECListView::AddHdr(const KYString& strText, int nWidth)
{
    int result = -1;
    Lock();
    result = m_pHeader->Add(strText, (void*)nWidth);
    Unlock();
    return result;
}

bool CECListView::SetHdr(int nIndex, const KYString& strText, int nWidth)
{
    bool result = false;
    Lock();
    if (nIndex >= 0 && nIndex < m_pHeader->Count())
    {
        m_pHeader->SetItem(nIndex, strText);
        m_pHeader->SetData(nIndex, (void*)nWidth);
    }
    Unlock();
    return result;
}

KYString CECListView::GetHdr(int nIndex)
{
    return m_pHeader->Item(nIndex);
}

void CECListView::DelHdr(int nIndex)
{
    Lock();
    m_pHeader->Delete(nIndex);
    Unlock();
}

int CECListView::AddSubItem(int nItemIndex, const KYString& strText, void* pData)
{
    int result = -1;
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
    {
        pItem->pSubItems->Add(strText, pData);
    }
    Unlock();

    return result;
}

bool CECListView::SetSubItem(int nItemIndex, int nSubIndex, const KYString& strText)
{
    bool result = false;
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
    {
        pItem->pSubItems->SetItem(nSubIndex, strText);
    }
    Unlock();

    PaintLine(nItemIndex, true);
    
    return result;
}

void CECListView::DelSubItem(int nItemIndex, int nSubIndex)
{
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
    {
        pItem->pSubItems->Delete(nSubIndex);
    }
    Unlock();
}

KYString CECListView::GetItemText(int nIndex, bool& bSelected)
{
    KYString result;
    ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
    if (pItem != NULL)
    {
        bSelected = pItem->bSelected;
        int nWidth = (long)m_pHeader->Data(0);
        result = Format(Format("%%-%ds", nWidth), (const char*)LimitCpyStr(pItem->strText, nWidth));
        
        for (int i = 0; i < pItem->pSubItems->Count(); i ++)
        {
            nWidth = (long)m_pHeader->Data(i + 1);
            result += Format(Format("%%-%ds", nWidth),
                (const char*)LimitCpyStr(pItem->pSubItems->Item(i), nWidth));
        }
    }
    return result;
}

KYString CECListView::GetSubItem(int nItemIndex, int nSubIndex)
{
    KYString result;
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
    {
        result = pItem->pSubItems->Item(nSubIndex);
    }
    Unlock();
    return result;
}

int CECListView::SelectedItemIndex()
{
    int result = -1;
    if (m_pDataList->Count() > 0)
    {
        result = m_nActLine + m_nCurLine -1;
        if (result >= m_pDataList->Count())
            result = m_pDataList->Count() -1;

        if (m_nCurLine >= m_pDataList->Count())
        {
            m_nCurLine = m_pDataList->Count() -1;
            if (m_nCurLine == 0)
                m_nCurLine = 1;
        }
    }
    
    return result;
}

void CECListView::DeleteItem(int nIndex)
{
    Lock();
    
    ListData* pItem = (ListData*)(m_pDataList->Item(nIndex));
    if (pItem != NULL)
    {
        m_pDataList->Remove(pItem);
        delete pItem->pSubItems;
        delete pItem;
        PriorActLine();
        pItem = NULL;
    }
    m_nAvailData = m_pDataList->Count();
    
    CalcScroll();

    Unlock();
    Paint(true);
}


bool CECListView::ExchangeItem(int nIndex1, int nIndex2)
{
    if (nIndex1 == nIndex2)
        return false;

    ListData* pItem1 = (ListData*)(m_pDataList->Item(nIndex1));
    ListData* pItem2 = (ListData*)(m_pDataList->Item(nIndex2));

    if (pItem1 == NULL || pItem2 == NULL)
        return false;

    bool bSel = pItem2->bSelected;
    pItem2->bSelected = pItem1->bSelected;
    pItem1->bSelected = bSel;
    
    m_pDataList->SetItem(nIndex1, pItem2);
    m_pDataList->SetItem(nIndex2, pItem1);

    Paint(true);
    return true;
}

void CECListView::SelectInv()
{
    Lock();
    
    for (int i = 0; i < m_pDataList->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pDataList->Item(i));
        if (pItem)
            pItem->bSelected = !pItem->bSelected;
    }
    
    Unlock();
}

void CECListView::NextCursor()
{
    NextActLine();
    if (!m_bMutliSelect)
    {
        SelectAll(false);
        Select((long)m_pActData, true);
    }
    else
        Select((long)m_pActData);
    Paint(true);
}

void CECListView::PriorCursor()
{
    PriorActLine();
    
    if (!m_bMutliSelect)
    {
        SelectAll(false);
        Select((long)m_pActData, true);
    }
    else
        Select((long)m_pActData);
    Paint(true);
}


void CECListView::NextCircleCursor()
{
    if (SelectedItemIndex() == Count() -1)
    {
        FirstLine();
        CalcScroll();
        
        if (!m_bMutliSelect)
        {
            SelectAll(false);
            Select((long)m_pActData, true);
        }
        else
            Select((long)m_pActData);
        Paint(true);
    }
    else
        NextCursor();
}

int CECListView::InsertItem(int nIndex, const KYString& strName, void* pData /*= NULL*/)
{
    Lock();
    m_nCountPerPage = m_nHeight - 2 + (m_bShowTitle ? -2 : 0);
    
    ListData* pItem = new ListData;
    pItem->strText = strName;
    pItem->bSelected = false;
    pItem->pData = pData;
    pItem->pSubItems = new TKYStringList();
    
    int nRet = m_pDataList->Insert(nIndex, pItem);
    if (nRet < 0)
    {
        delete pItem->pSubItems;
        delete pItem;
        pItem = NULL;
    }
    m_nAvailData = m_pDataList->Count();
    if (m_nAvailData == 1)
        m_nCurLine = 1;
    
    CalcScroll();
    Unlock();
    Paint(true);
    return nRet;
}

bool CECListView::SetSubData(int nItemIndex, int nSubIndex, void* pData /*= NULL*/)
{
    bool result = false;
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
        result = pItem->pSubItems->SetData(nSubIndex, pData);
    Unlock();
    
    return result;
}

void* CECListView::GetSubData(int nItemIndex, int nSubIndex)
{
    void* result = NULL;
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
        result = pItem->pSubItems->Data(nSubIndex);
    Unlock();
    
    return result;
}

int CECListView::SetItemVisible(int nItemIndex, bool bVisible)
{
    bool result = false;
    bool bRefresh = false;
    Lock();
    ListData*   pItem = (ListData*)m_pDataList->Item(nItemIndex);
    if (pItem != NULL)
    {
        if (pItem->bVisible != bVisible)
        {
            pItem->bVisible = bVisible;
            bRefresh = true;
        }
    }
    Unlock();
    
    if (bRefresh)
        Paint(true);
    
    return result;
}

////////////////////////////////////////////////////////////////////////////////
// CECComboBox
int CECComboBox::m_nCount = 0;

CECComboBox::CECComboBox(int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(1, nCols, begin_y, begin_x)
{
    m_nForeColor = COLOR_NORMAL;
    m_nDropDownCount = 8;
    m_nType = CT_COMBOBOX;
    m_nCount ++;
    m_bVisible = true;
    m_strTitle.Format("ComboBox%d", m_nCount);
    //OnKeyPress.Object = this;
    //OnKeyPress.Method = (CECControl::TDoKeyPress)&CECComboBox::DoKeyPress;
    
    OnChange.Object = NULL;
    OnChange.Method = NULL;
    
    m_strText = "";
    m_nCurrentItemIndex = -1;
    m_nItemCount = 0;
    for (int i = 0; i < 1024; i++)
        m_pItem[i] = NULL;
    m_pMenu = new_menu(&m_pItem[0]);
    
    set_menu_format(m_pMenu, m_nDropDownCount, 1);

    m_pField[1] = NULL;
    m_pField[0] = new_field(1, nCols, 0, 0, 0, 0);
    //set_field_buffer(m_pField[0], 0, (const char*)m_strTitle);
    set_field_back(m_pField[0], A_UNDERLINE | m_nForeColor);//COLOR_PAIR(2));// | m_nForeColor);
    field_opts_off(m_pField[0], O_STATIC);
    
    m_pForm = new_form(m_pField);
    set_form_sub(m_pForm, m_pWin);
    
    top_panel(m_pPnl);
    post_form(m_pForm);
}

void CECComboBox::SetDropDownCount(int nCount)
{
    if (nCount < 0)
        nCount = -1;
    m_nDropDownCount = nCount;
    set_menu_format(m_pMenu, m_nDropDownCount, 1);
}

CECComboBox::~CECComboBox()
{
    for (int i = 0; i < 1024; i ++)
    {
        if (m_pItem[i])
        {
            char* pszName = (char*)item_name(m_pItem[i]);
            if (pszName)
            {
                delete [] pszName;
                pszName = NULL;
            }
            free_item(m_pItem[i]);
        }
            
        m_pItem[i] = NULL;
    }   
    free_menu(m_pMenu);
    m_pMenu = NULL;
    
    unpost_form(m_pForm);
    free_field(m_pField[0]);
    free_form(m_pForm);
    m_pForm = NULL;

    m_nCount --;
}

void CECComboBox::SetEnabled(bool bEnable)
{
    if (bEnable)
    {
        set_field_back(m_pField[0], A_UNDERLINE | m_nForeColor);//COLOR_PAIR(2));
        m_bTabStop = true;
        m_bEnabled = true;
    }
    else
    {
        set_field_back(m_pField[0], A_UNDERLINE | COLOR_DISABLE);
        m_bTabStop = false;
        m_bEnabled = false;
    }
    Paint(true);
}

void CECComboBox::DoChange(TObject* Sender, int nIndex)
{
    if (OnChange.Method != NULL)
        ((TObject*)OnChange.Object->*OnChange.Method)(Sender, nIndex);
}

bool CECComboBox::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;
    m_bChanged = false;
    switch(nKey)
    {
    case 10:    // Enter
        Show();
        if (m_bChanged)
            DoChange((TObject*)this, m_nCurrentItemIndex);
        break;
        
    case 27:    // Escape
        bRet = false;
        break;
    default:
        bRet = false;
        break;
    }
    
    return bRet;
}

void CECComboBox::Paint(bool bRefresh)
{
    if (Visible())
    {
        LockPaint();
        int startx, starty, height, width;
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        if (m_nItemCount > 0)
        {
            if (m_nCurrentItemIndex < 0)
                m_nCurrentItemIndex = -1;    
            else if (m_nCurrentItemIndex >= m_nItemCount)
                m_nCurrentItemIndex = m_nItemCount - 1;
            
            if (m_nCurrentItemIndex >= 0)
            {
                if (m_pItem[m_nCurrentItemIndex])
                {
                    m_strText = item_name(m_pItem[m_nCurrentItemIndex]);
                }
            }
            else
            {
                m_strText = "";
            }
        }
        else
        {
            m_strText = m_strTitle;
            m_nCurrentItemIndex = -1;
        }
        
        set_field_buffer(m_pField[0], 0, (const char*)m_strText);
        set_field_opts(m_pField[0], (int)field_opts(m_pField[0]) & ~O_EDIT);
        set_field_back(m_pField[0], A_UNDERLINE | COLOR_CUR);
        set_field_fore(m_pField[0], A_UNDERLINE | COLOR_CUR);
        
        post_form(m_pForm);
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        mvwaddch(m_pWin, 0, width -3, '[' | A_UNDERLINE | COLOR_CUR);
        mvwaddch(m_pWin, 0, width -2, ACS_DIAMOND | A_UNDERLINE | COLOR_CUR);
        mvwaddch(m_pWin, 0, width -1, ']' | A_UNDERLINE | COLOR_CUR);
        
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}

void CECComboBox::Show()
{
    if (m_pMenu && m_nItemCount > 0)
    {
        LockPaint();
        MENU*   my_menu = NULL;
        ITEM*   mitem[1024 + 1] = {NULL};
        for (int i = 0; i < m_nItemCount; i ++)
        {
            mitem[i] = new_item(item_name(m_pItem[i]), NULL);
            set_item_userptr(mitem[i], item_userptr(m_pItem[i]));
        }    
        my_menu = new_menu(&mitem[0]);
        
        curs_set(0);

        set_menu_mark(my_menu, "");
        //set_menu_format(my_menu, m_nItemCount, 1);
        set_menu_format(my_menu, m_nDropDownCount, 1);
        //WINDOW* menu_win = newwin(m_nItemCount + 1, Width() -1, m_nTop, m_nLeft);
        WINDOW* menu_win = newwin(m_nDropDownCount + 1, Width(), m_nTop + 1, m_nLeft);
        WINDOW* ms = subwin(menu_win, m_nDropDownCount + 1, Width() -1, m_nTop + 1, m_nLeft+1);
//         wattron(menu_win, A_BOLD);
//         wattron(ms, A_BOLD);
        set_menu_win(my_menu, ms);
        set_menu_back(my_menu, COLOR_CUR);
        if (m_nCurrentItemIndex >= 0)
            set_current_item(my_menu, mitem[m_nCurrentItemIndex]);
        box(menu_win, 0, 0);
        mvwaddch(menu_win, 0, Width()-1, ACS_RTEE);
        mvwaddch(menu_win, 0, 0, ACS_LTEE);
        keypad(menu_win, TRUE);
        keypad(ms, TRUE);
        post_menu(my_menu);

        // 菜单PANEL
        PANEL* pMenuPan = new_panel(menu_win);
        top_panel(pMenuPan);
        
        ITEM* curItem = NULL;
        wrefresh(menu_win);
        
        int c = 0;
        bool bExit = false;
        while((c = wgetch(ms)) && !bExit)
        {
            switch(c)
            {
            case KEY_UP:
                menu_driver(my_menu, REQ_UP_ITEM);
                break;
            case KEY_DOWN:
                menu_driver(my_menu, REQ_DOWN_ITEM);
                break;
            case KEY_PPAGE:
                menu_driver(my_menu, REQ_SCR_UPAGE);
                break;
            case KEY_NPAGE:
                menu_driver(my_menu, REQ_SCR_DPAGE);
                break;
            case 10:    // Enter
                bExit = true;
                curItem = current_item(my_menu);
                break;
            case 27:    // Esc
                bExit = true;
                break;
            default:
                break;
            }
        
            if (bExit)
                break;
        }
    
        if (NULL != curItem)
        {
            int nIndex = (long)item_userptr(curItem);
            if (nIndex >= m_nItemCount)
                nIndex = m_nItemCount - 1;
            m_strText = item_name(m_pItem[nIndex]);
            if (m_nCurrentItemIndex != nIndex)
            {
                m_nCurrentItemIndex = nIndex;
                m_bChanged = true;
            }
        }

//         wattroff(menu_win, A_BOLD);
//         wattroff(ms, A_BOLD);
        unpost_menu(my_menu);
        del_panel(pMenuPan);
        delwin(menu_win);
        delwin(ms);
        UnlockPaint();
        Paint(true);
    }
}

int CECComboBox::AddItem(const KYString& strItemName)
{
    int nRet = -1;
    
    if (m_nItemCount >= 1023)
        return -1;

    char* pszName = new char[strItemName.Length() + 1];
    StrLCopy(pszName, strItemName, strItemName.Length());
    
    m_pItem[m_nItemCount] = new_item(pszName, NULL);
    
    if (m_pItem[m_nItemCount])
    {
        set_item_userptr(m_pItem[m_nItemCount], (void*)m_nItemCount);
        
        nRet = m_nItemCount;
        m_nItemCount++;
    }
    
    return nRet;
}

bool CECComboBox::DeleteItem(const KYString& strItemName)
{
    bool bRet = false;
    
    int nIndex = IndexByName(strItemName);
    
    if (nIndex >= 0)
        bRet = DeleteItem(nIndex);

    return bRet;
}

bool CECComboBox::DeleteItem(int nItemIndex)
{
    bool bRet = false;
    int i = 0;
    
    if (nItemIndex >= 0 && nItemIndex < m_nItemCount)
    {
        if (m_pItem[nItemIndex])
        {
            char* pszName = (char*)item_name(m_pItem[nItemIndex]);
            if (pszName)
            {
                delete [] pszName;
                pszName = NULL;
            }
            free_item(m_pItem[nItemIndex]);
            m_pItem[nItemIndex] = NULL;
        }
        
        if (nItemIndex < m_nItemCount - 1)
        {
            for (i = nItemIndex + 1; i < m_nItemCount; i++)
            {
                m_pItem[i -1] = m_pItem[i];
                set_item_userptr(m_pItem[i -1], (void*)(i -1));
                m_pItem[i] = NULL;
            }
        }
        
        m_nItemCount--;
    }
    
    return bRet;
}

int CECComboBox::IndexByName(const KYString& strItemName)
{
    int nRet = -1;
    
    for (int i = 0; i < m_nItemCount; i++)
    {
        if (m_pItem[i] && CompareText(strItemName, item_name(m_pItem[i])) == 0)
        {
            nRet = i;
            break;
        }
    }
    
    return nRet;
}

bool CECComboBox::SetItemIndex(int nIndex)
{
    bool bRet = false;

    if (m_nCurrentItemIndex != nIndex)
    {
        if (nIndex >= 0 && nIndex < m_nItemCount)
        {
            if (m_pItem[nIndex])
            {
                m_nCurrentItemIndex = nIndex;
                DoChange((TObject*)this, nIndex);
            }
        }
        else if (nIndex < 0)
        {
            m_nCurrentItemIndex = -1;
        }
    }
    
    return bRet;
}

void CECComboBox::Clear()
{
    for (int i = 0; i < m_nItemCount; i++)
    {
        if (m_pItem[i])
        {
            char* pszName = (char*)item_name(m_pItem[i]);
            if (pszName)
            {
                delete [] pszName;
                pszName = NULL;
            }
            free_item(m_pItem[i]);
            m_pItem[i] = NULL;
        }
    }
    m_nItemCount = 0;
}

////////////////////////////////////////////////////////////////////////////////
// CECGroupBox
int CECGroupBox::m_nCount = 0;

CECGroupBox::CECGroupBox(int nLines, int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(nLines, nCols, begin_y, begin_x)
{
    m_nType = CT_GROUPBOX;
    m_nCount ++;
    m_bVisible = true;
    m_strTitle.Format("GroupBox%d", m_nCount);
    m_bTabStop = false;
    m_pCheckBoxs = new TKYList();
    m_pRadioBoxs = new TKYList();
    top_panel(m_pPnl);
}

CECGroupBox::~CECGroupBox()
{
    m_nCount --;
    FreeAndNil(m_pCheckBoxs);
    FreeAndNil(m_pRadioBoxs);
}

bool CECGroupBox::AddItem(CECControl* pItem)
{
    bool bRet = false;
    int nIndex = -1;
    
    if (pItem->Type() == CT_CHECKBOX)
    {
        nIndex = m_pCheckBoxs->IndexOf(pItem);
        if (nIndex < 0)
            nIndex = m_pCheckBoxs->Add(pItem);
            
        bRet = true;
    }
    else if (pItem->Type() == CT_RADIOBOX)
    {
        nIndex = m_pRadioBoxs->IndexOf(pItem);
        if (nIndex < 0)
            nIndex = m_pRadioBoxs->Add(pItem);
            
        bRet = true;
    }
    
    return bRet;
}

void CECGroupBox::DeleteItem(CECControl* pItem)
{
    if (pItem->Type() == CT_CHECKBOX)
    {
        m_pCheckBoxs->Delete(pItem);
    }
    else if (pItem->Type() == CT_RADIOBOX)
    {
        m_pRadioBoxs->Delete(pItem);
    }
}

bool CECGroupBox::RadioBoxCheck(CECControl* pItem)
{
    if (pItem->Type() != CT_RADIOBOX)
        return false;
        
    int nIndex = m_pRadioBoxs->IndexOf(pItem);
    
    if (nIndex < 0)
        return false;
    
    CECRadioBox* pRadioBox = NULL;
    for (int i = 0; i < m_pRadioBoxs->Count(); i++)
    {
        pRadioBox = (CECRadioBox*)m_pRadioBoxs->Item(i);
        
        if (pRadioBox != NULL && i != nIndex && pRadioBox->IsChecked())
        {
            pRadioBox->SetChecked(false);
        }
        
        pRadioBox = NULL;
    }

    return true;
}

void CECGroupBox::Paint(bool bRefresh)
{
    if (Visible())
    {
        int startx, starty, height, width;
        
        LockPaint();
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);    
        box(m_pWin, 0, 0);
        
        print_in_yx(m_pWin, 0, 1, m_strTitle, COLOR_NORMAL);
        
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}

////////////////////////////////////////////////////////////////////////////////
// CECCheckBox
int CECCheckBox::m_nCount = 0;

CECCheckBox::CECCheckBox(int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(1, nCols, begin_y, begin_x)
{
    m_nType             = CT_CHECKBOX;
    m_nCount++;
    m_bVisible          = true;
    m_strTitle.Format("CheckBox%d", m_nCount);
    //OnKeyPress.Object   = this;
    //OnKeyPress.Method   = (CECControl::TDoKeyPress)&CECCheckBox::DoKeyPress;
        
    OnClick.Object = NULL;
    OnClick.Method = NULL;
        
    m_pGroupBox         = NULL;
    m_strCaption        = m_strTitle;
    m_strPrefix1        = "[ ]";
    m_strPrefix2        = "[*]";
    m_bChecked          = false;
    top_panel(m_pPnl);
    scrollok(m_pWin, TRUE);
}

CECCheckBox::~CECCheckBox()
{
    m_nCount --;
}

void CECCheckBox::SetEnabled(bool bEnable)
{
    if (bEnable)
    {
        m_bTabStop = true;
        m_bEnabled = true;
    }
    else
    {
        m_bTabStop = false;
        m_bEnabled = false;
    }
    Paint(true);
}

void CECCheckBox::SetCaption(const KYString& strCaption)
{
    if (m_strCaption != strCaption)
    {
        m_strCaption = strCaption;
        //Paint(true);
    }
}

void CECCheckBox::SetChecked(bool bChecked, bool bRefresh)
{
    if (m_bChecked != bChecked)
    {
        m_bChecked = bChecked;
        DoClick((TObject*)this, m_bChecked);
        if (bRefresh)
            Paint(true);
    }
}

void CECCheckBox::SetGroupBox(CECGroupBox *pGroupBox)
{
    if (m_pGroupBox != pGroupBox)
    {
        if (NULL != pGroupBox)
        {
            pGroupBox->AddItem(this);
        }
        else if (NULL != m_pGroupBox)
        {
            pGroupBox->DeleteItem(this);
        }
        m_pGroupBox = pGroupBox;
    }
}

void CECCheckBox::Paint(bool bRefresh)
{
    if (Visible())
    {
        KYString strText = m_strPrefix1;
        int startx, starty, height, width;
        
        LockPaint();
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        if (m_bChecked)
            strText = m_strPrefix2;
        
        strText += m_strCaption;
        
        print_in_left(m_pWin, 0, strText, COLOR_CUR);
        
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}

void CECCheckBox::DoClick(TObject* Sender, bool bChecked)
{
    if (OnClick.Method != NULL)
        ((TObject*)OnClick.Object->*OnClick.Method)(Sender, bChecked);
}

bool CECCheckBox::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;
    
    switch(nKey)
    {
    case 10:    // Enter
        /*if (!m_bChecked)
        {
            SetChecked(true);
            DoClick((TObject*)this);
        }
        break;*/
    case 32:    // Space
        SetChecked(!m_bChecked);
        
        break;
    case 27:    // Escape
        bRet = false;
        break;
    default:
        bRet = false;
        break;
    }
        
    
    return bRet;
}

////////////////////////////////////////////////////////////////////////////////
// CECRadioBox
int CECRadioBox::m_nCount = 0;

CECRadioBox::CECRadioBox(int nCols, int begin_y, int begin_x)
    :CECControl::CECControl(1, nCols, begin_y, begin_x)
{
    OnClick.Object      = NULL;
    OnClick.Method      = NULL;
    m_nType             = CT_RADIOBOX;
    m_nCount++;
    m_bVisible          = true;
    m_strTitle.Format("RadioBox%d", m_nCount);
    //OnKeyPress.Object   = this;
    //OnKeyPress.Method   = (CECControl::TDoKeyPress)&CECRadioBox::DoKeyPress;
    m_pGroupBox         = NULL;
    m_strCaption        = m_strTitle;
    m_strPrefix1        = "( )";
    m_strPrefix2        = "(*)";
    m_bChecked          = false;
    scrollok(m_pWin, TRUE);
    top_panel(m_pPnl);
}

CECRadioBox::~CECRadioBox()
{
    m_nCount --;
}

void CECRadioBox::SetCaption(const KYString& strCaption)
{
    if (m_strCaption != strCaption)
    {
        m_strCaption = strCaption;
        //Paint(true);
    }
}

void CECRadioBox::SetChecked(bool bChecked)
{
    if (m_bChecked != bChecked)
    {
        if (m_pGroupBox != NULL && bChecked)
            m_pGroupBox->RadioBoxCheck(this);
        else if (m_pGroupBox == NULL && m_pParent != NULL && bChecked)
        {
            m_pParent->RadioBoxCheck(this);
        }
            
        m_bChecked = bChecked;
        if (m_bChecked)
            DoClick((TObject*)this);
        Paint(true);
    }
}

void CECRadioBox::SetGroupBox(CECGroupBox *pGroupBox)
{
    if (m_pGroupBox != pGroupBox)
    {
        if (NULL != pGroupBox)
        {
            pGroupBox->AddItem(this);
        }
        else if (NULL != m_pGroupBox)
        {
            pGroupBox->DeleteItem(this);
        }
        m_pGroupBox = pGroupBox;
    }
}

void CECRadioBox::Paint(bool bRefresh)
{
    if (Visible())
    {
        KYString strText = m_strPrefix1;
        int startx, starty, height, width;
     
        LockPaint();   
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        if (m_bChecked)
            strText = m_strPrefix2;
        
        strText += m_strCaption;
        
        print_in_left(m_pWin, 0, strText, COLOR_CUR);
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
        UnlockPaint();
    }
    else
    {
        LockPaint();
        hide_panel(m_pPnl);
        UnlockPaint();
    }
}

bool CECRadioBox::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;
    
    switch(nKey)
    {
    case 10:    // Enter
        SetChecked();
        break;
    case 32:    // Space
        SetChecked();
        break;
    case 27:    // Escape
        bRet = false;
        break;
    default:
        bRet = false;
        break;
    }
          
    
    return bRet;
}

void CECRadioBox::DoClick(TObject* Sender)
{
    if (OnClick.Method != NULL)
        ((TObject*)OnClick.Object->*OnClick.Method)(Sender);
}

////////////////////////////////////////////////////////////////////////////////
// CECListBox
int CECListBox::m_nCount = 0;

CECListBox::CECListBox(int nLines, int nCols, int begin_y, int begin_x, int nReserve1, int nReserve2)
    :CECControl::CECControl(nLines, nCols, begin_y, begin_x)
{
    m_nType = CT_LISTBOX;
    m_nCount ++;
    m_bVisible = true;
    m_strTitle.Format("ListBox%d", m_nCount);
    m_nFlag         = 0x00000001;
    m_nCurPage      = 1;
    m_nCurLine      = 1;
    m_nActLine      = 0;
    m_nCountCurPage = 0;
    m_nCountPerPage = nLines - 2;
    m_nAvailData    = 0;
    m_nScrollPos    = 1;
    getmaxyx(m_pWin, m_nMaxY, m_nMaxX);
    m_pActData      = (void*)(-1);
    
    m_pItems   = new TKYList();
    m_pLock = new TKYCritSect();
    m_pFrontBox     = NULL;
    m_pBackBox      = NULL;
    if (nReserve1 != 0xAFFFFFFA)
    {
        int startx, starty, height, width;
        int bleftx, brightx, btopy, bbottomy;        
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        bleftx      = startx - width + 1;
        brightx     = startx + 2*width - 1;
        btopy       = starty - height + 1;
        bbottomy    = starty + 2*height - 1;
        
        if (brightx < COLS - 1)
        {   // 画在右边
            m_pBackBox = new CECListBox(height, width,  starty + 1, startx + width, 0xAFFFFFFA, (long)this);
        }
        else if (bleftx >= 0)
        {   // 画在左边
            m_pBackBox = new CECListBox(height, width,  starty + 3, bleftx + 1, 0xAFFFFFFA, (long)this);
        }
        else if (bbottomy < LINES - 1)
        {   // 画在下边
            m_pBackBox = new CECListBox(height, width,  starty + height, startx + 1, 0xAFFFFFFA, (long)this);
        }
        else if (btopy >= 0)
        {   // 画在上边
            m_pBackBox = new CECListBox(height, width,  btopy + 1, startx + 1, 0xAFFFFFFA, (long)this);
        }
        else
        {   // 画在原来位置
            m_pBackBox = new CECListBox(height, width,  starty, startx, 0xAFFFFFFA, (long)this);
        }
    }
    else
    {
        m_pFrontBox = (CECListBox*)nReserve2;
    }
    
    //OnKeyPress.Object = this;
    //OnKeyPress.Method = (CECControl::TDoKeyPress)&CECListBox::DoKeyPress;

    top_panel(m_pPnl);
}

CECListBox::~CECListBox()
{
    m_nCount --;

    Clear();
    FreeAndNil(m_pItems);

    if (m_pBackBox)
        FreeAndNil(m_pBackBox);

    FreeAndNil(m_pLock);
}

void CECListBox::SetFlag(int nFlag)
{
    m_nFlag = nFlag;
}

void CECListBox::CalcScroll()
{
    if (m_nAvailData - m_nCountPerPage <= 0)
        m_nScrollPos = 1;
    else
        m_nScrollPos = m_nCurLine * m_nCountPerPage / (m_nAvailData - m_nCountPerPage);

    if (m_nScrollPos > m_nCountPerPage - 1)
        m_nScrollPos = m_nCountPerPage - 1;
    if (m_nScrollPos <= 0)
        m_nScrollPos = 1;

    refresh();
}

void CECListBox::DrawScroll()
{
    if (m_nAvailData > m_nCountPerPage)
    {
        wattron(m_pWin, COLOR_CUR);
            
        for (int i = 1; i < m_nCountPerPage; i++)
        {
            if (i == m_nScrollPos)
                mvwaddch(m_pWin, i, m_nMaxX -1, ACS_CKBOARD);
        }
        wattroff(m_pWin, COLOR_CUR);
    }
}

int CECListBox::NextPage()
{
    if (m_nCountPerPage * m_nCurPage >= m_nAvailData)
        return m_nCurPage;
    
    m_nCurPage ++;
    if (m_nCountPerPage * m_nCurPage > m_nAvailData)
        m_nCurLine = m_nAvailData - m_nCountPerPage + 1;
    else
        m_nCurLine += m_nCountPerPage;
    
    CalcScroll();
    
    return m_nCurPage;
}

int CECListBox::PriorPage()
{
    if (m_nCurPage == 1)
    {
        m_nCurLine = 1;
        return m_nCurPage;
    }
    
    m_nCurPage --;
    m_nCurLine = (m_nCurPage - 1) * m_nCountPerPage + 1;

    CalcScroll();
    
    return m_nCurPage;
}

int CECListBox::NextLine()
{
    if (m_nAvailData < m_nCountPerPage)
        return m_nCurLine;
    
    if (m_nCurLine + m_nCountPerPage > m_nAvailData)
        return m_nCurLine;
    
    m_nCurLine ++;

    m_nCurPage = (m_nCurLine - 1) / m_nCountPerPage + 1;
    
    CalcScroll();
        
    return m_nCurLine;
}

int CECListBox::NextActLine()
{
    if (m_nActLine + 1 < m_nCountCurPage)
    {
        m_nActLine ++;
    }
    else
    {
        NextLine();
    }
    
    return m_nActLine;
}

int CECListBox::PriorLine()
{
    if (m_nAvailData < m_nCountPerPage)
        return m_nCurLine;
    
    if (m_nCurLine > 1)
        m_nCurLine --;
    else
        return m_nCurLine;

    m_nCurPage = (m_nCurLine - 1) / m_nCountPerPage + 1;
    CalcScroll();
    
    return m_nCurLine;
}

int CECListBox::PriorActLine()
{
    if (m_nActLine > 0)
    {
        m_nActLine --;
    }
    else
    {
        PriorLine();
    }
    
    return m_nActLine;
}

bool CECListBox::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;
    
    switch(nKey)
    {
    case KEY_UP:
        PriorActLine();
        break;
    case KEY_DOWN:
        NextActLine();
        break;
    case KEY_NPAGE:
        NextPage();
        break;
    case KEY_PPAGE:
        PriorPage();
        break;
    case 9:     // Table
        if (m_pFrontBox == NULL && m_pBackBox != NULL)
        {
            bRet = false;
        }
        break;
    case 10:    // Enter
        if (m_pFrontBox == NULL && m_pBackBox != NULL)
        {
            if (m_pBackBox->ItemCount() > 0)
                m_pBackBox->ShowBackBox();
        }
        else if (m_pFrontBox != NULL && m_pBackBox == NULL)
        {
            Back2Front();
            bRet = false;
        }
        break;
    case 27:    // Escape
        if (m_pFrontBox != NULL && m_pBackBox == NULL)
        {
            SelectAll(false);
        }
        bRet = false;
        break;
    case 32:    // Space
        Select((long)m_pActData);
        break;
    case 'd':
    case 'D':
    case KEY_DC:
        if ((m_nFlag & 0x01) == 0x01)
            DeleteFrontItems();
        break;
    default:
        bRet = false;
        break;
    }

    Paint(true);

    
    return bRet;
}

void CECListBox::DeleteFrontItems()
{
    bool bDel = false;
    Lock();
    for (int i = 0; i < m_pItems->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pItems->Item(i));
        if (pItem && pItem->bSelected)
        {
            pItem->bSelected = !pItem->bSelected;
            
            if (m_pFrontBox == NULL && m_pBackBox != NULL)
            {
                m_pItems->Delete(i);
                m_pBackBox->AddItem(pItem);
            }
            else if (m_pFrontBox != NULL && m_pBackBox == NULL)
            {
                DeleteItem(i);
            }
            else
            {
                //mvprintw(0, 30, "DeleteFrontItems Error!");
                break;
            }

            i--;
            bDel = true;
        }
    }
    
    if (bDel)
    {
        m_nCurPage      = 1;
        m_nCurLine      = 1;
        m_nActLine      = 0;
        m_nCountCurPage = 0;
        m_nAvailData    = m_pItems->Count();
        m_nScrollPos    = 1;
    }
    Unlock();
}

void CECListBox::Select(int nIndex)
{
    Lock();
    ListData* pItem = (ListData*)(m_pItems->Item(nIndex));
    if (pItem)
    {
        pItem->bSelected = !pItem->bSelected;
    }
    Unlock();
}

void CECListBox::SelectAll(bool bSelected)
{
    int i = 0;
    Lock();
    for (i = 0; i < m_pItems->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pItems->Item(i));
        if (pItem)
        {
            pItem->bSelected = bSelected;
        }
    }
    Unlock();
}

void CECListBox::Back2Front()
{
    bool bDel = false;
    Lock();
    for (int i = 0; i < m_pItems->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pItems->Item(i));
        if (pItem && pItem->bSelected)
        {
            pItem->bSelected = false;
            
            if (m_pFrontBox != NULL && m_pBackBox == NULL)
            {
                m_pItems->Delete(i);
                m_pFrontBox->AddItem(pItem);
            }
            else
            {
                //mvprintw(0, 30, "Back2Front Error!");
                break;
            }

            i--;
            bDel = true;
        }
    }
    
    if (bDel)
    {
        m_nCurPage      = 1;
        m_nCurLine      = 1;
        m_nActLine      = 0;
        m_nCountCurPage = 0;
        m_nAvailData    = m_pItems->Count();
        m_nScrollPos    = 1;
    }
    Unlock();
}

int CECListBox::ShowBackBox()
{
    int c = 0;
    bool bExit = false;
    int nLastKey = 0;
    
    Paint(true);
    
    while((c = wgetch(m_pWin)) && !bExit)
    {
        bExit = !DoKeyPress((TObject*)this, c);
        if (bExit)
            break;
    }
    
    hide_panel(m_pPnl);
    m_pFrontBox->Paint(true);
}

void CECListBox::Paint(bool bRefresh)
{
    if (Visible())
    {
        curs_set(0);
        int startx, starty, height, width;
        getbegyx(m_pWin, starty, startx);
        getmaxyx(m_pWin, height, width);
        
        m_nCountCurPage = MIN(m_nAvailData, m_nCountPerPage);
        wmove(m_pWin, 0, 0);
        wclrtobot(m_pWin);
        
        if (m_bActive)
        {
            wattron(m_pWin, COLOR_PAIR(3));
            box(m_pWin, 0, 0);
            wattroff(m_pWin, COLOR_PAIR(3));
        }
        else
        {
            if (m_pFrontBox != NULL && m_pBackBox == NULL)
                wattron(m_pWin, COLOR_PAIR(2));
            else
                wattron(m_pWin, COLOR_PAIR(0));
            
            box(m_pWin, 0, 0);
            
            if (m_pFrontBox != NULL && m_pBackBox == NULL)
                wattroff(m_pWin, COLOR_PAIR(2));
            else
                wattroff(m_pWin, COLOR_PAIR(0));
        }
        
        for (Word w = 0; w < m_nCountPerPage; w ++)
        {
            int nY = w + 1;
            if (w + m_nCurLine > m_nAvailData)
                break;
            
            ListData* pItem = (ListData*)(m_pItems->Item(w + m_nCurLine -1));
            if (pItem == NULL)
            {
                break;
            }
            
            if (m_nActLine == w)
            {
                m_pActData = (void*)(w + m_nCurLine -1);
                wattron(m_pWin, A_REVERSE);
            }
            
            if (pItem->bSelected)
                wattron(m_pWin, COLOR_PAIR(3));
            else
                wattron(m_pWin, COLOR_PAIR(0));
            
            mvwprintw(m_pWin, nY, 1, (const char*)Format("%%-%ds", width-2), (const char*)LimitCpyStr(pItem->strText, width-2));
            
            if (pItem->bSelected)
                wattroff(m_pWin, COLOR_PAIR(3));
            else
                wattroff(m_pWin, COLOR_PAIR(0));
            
            if (m_nActLine == w)
                wattroff(m_pWin, A_REVERSE);
        }
        DrawScroll();
        show_panel(m_pPnl);
        top_panel(m_pPnl);
        if (bRefresh)
        {
            update_panels();
            doupdate();
        }
    }
    else
        hide_panel(m_pPnl);
    
    //wrefresh(m_pWin);
    //refresh();
}

bool CECListBox::AddItem(ListData* pItem)
{
    if (pItem)
    {
        Lock();
        m_pItems->Add(pItem);
        m_nAvailData = m_pItems->Count();
        Unlock();
    }
}

bool CECListBox::AddItem(const KYString &strItem, bool bFront)
{
    if (strItem.Length() == 0)
        return false;

    ListData* pItem = new ListData;
    pItem->strText = strItem;
    pItem->bSelected = false;
    
    if (bFront)
    {
        Lock();
        m_pItems->Add(pItem);
        m_nAvailData = m_pItems->Count();
        Unlock();
    }
    else if (m_pBackBox)
    {
        m_pBackBox->AddItem(strItem);
    }
    
    return true;
}

void CECListBox::DeleteItem(int nIndex)
{
    Lock();
    ListData* pItem = (ListData*)(m_pItems->Item(nIndex));
    if (pItem)
    {
        delete pItem;
        pItem = NULL;
    }
    m_pItems->Delete(nIndex);    
    m_nAvailData = m_pItems->Count();
    Unlock();
}

void CECListBox::Clear()
{
    Lock();
    
    ListData* pItem = NULL;
    for (int i = 0; i < m_pItems->Count(); i++)
    {
        pItem = (ListData*)(m_pItems->Item(i));
        if (pItem != NULL)
        {
            delete pItem;
            pItem = NULL;
        }
    }
    m_pItems->Clear();
    m_nAvailData = 0;
    
    Unlock();
    
    if (m_pBackBox != NULL)
    {
        m_pBackBox->Clear();
    }
}

int CECListBox::ItemIndex(const KYString& strItem)
{
    int nRet = -1;
    int i = 0;
    Lock();
    for (i = 0; i < m_pItems->Count(); i++)
    {
        ListData* pItem = (ListData*)(m_pItems->Item(i));
        if (pItem != NULL && CompareText(pItem->strText, strItem) == 0)
        {
            nRet = i;
            break;
        }
    }
    Unlock();
    return nRet;
}

////////////////////////////////////////////////////////////////////////////////
// CECInputBox
int CECInputBox::m_nCount = 0;

CECInputBox::CECInputBox(CECForm* pOwner, const char* pszCaption, bool bDigital, const char* pszDefalutStr)
{
    m_pOwner = NULL;
    if (pOwner != NULL)
        m_pOwner = pOwner;
    
    memset(m_szCaption, 0, sizeof(m_szCaption));
    if (pszCaption == NULL)
    {
        sprintf(m_szCaption, "InputBox%d", m_nCount);
    }
    else
    {
        snprintf(m_szCaption, sizeof(m_szCaption)-1, "%s", pszCaption);
    }
    
    m_nModalResult = MR_CANCEL;
    m_strText.Format("");
    if (pszDefalutStr != NULL)
        m_strText.Format("%s", pszDefalutStr);
    
    m_bDigital = bDigital;
}

CECInputBox::~CECInputBox()
{
}

int CECInputBox::ShowModal()
{
    CECForm*        pFrm = new CECForm(13, 42, 10, 50);
    pFrm->SetTitle(Format("%s", m_szCaption));
    //pFrm->OnKeyPress.Object = this;
    //pFrm->OnKeyPress.Method = (CECControl::TDoKeyPress)&CECInputBox::DoKeyPress;

    CECEdit*        pEdit0 = new CECEdit(38, 5, 2);
    pEdit0->SetParent(pFrm);
    pEdit0->SetText(m_strText);
    if (m_bDigital)
        pEdit0->SetDigital();
    
    CECButton*      pBtnOK = new CECButton(10, 7, 8);
    pBtnOK->m_nTag = 1;
    pBtnOK->SetClick2Form(true);
    pBtnOK->SetTitle(Format("%s", "OK"));
    pBtnOK->SetParent(pFrm);
    pBtnOK->OnClick.Object = this;
    pBtnOK->OnClick.Method = (CECButton::TDoClick)&CECInputBox::DoClick;
    CECButton*      pBtnCancel = new CECButton(10, 7, 24);
    pBtnCancel->m_nTag = 0;
    pBtnCancel->SetClick2Form(true);
    pBtnCancel->SetTitle(Format("%s", "Cancel"));
    pBtnCancel->SetParent(pFrm);
    pBtnCancel->OnClick.Object = this;
    pBtnCancel->OnClick.Method = (CECButton::TDoClick)&CECInputBox::DoClick;
    pFrm->First();
    
    if (m_pOwner != NULL)
        m_pOwner->Paint(true);
    
    m_nModalResult = MR_CANCEL;
    if (pFrm->ShowModal() == MR_OK)
    {
        m_strText = pEdit0->Text();
        m_nModalResult = MR_OK;
    }

    FreeAndNil(pEdit0);
    FreeAndNil(pBtnOK);
    FreeAndNil(pBtnCancel);
    FreeAndNil(pFrm);
    
    return m_nModalResult;
}

bool CECInputBox::DoKeyPress(TObject* Sender, int nKey)
{
    bool bRet = true;

    CECControl* pFrm = (CECControl*)Sender;

    switch(nKey)
    {
    case KEY_UP:
        break;
    case KEY_DOWN:
        break;
    case KEY_LEFT:
        break;
    case KEY_RIGHT:
        break;
    case KEY_BACKSPACE:
        break;
    case KEY_DC:
        break;
    case 9:     // Tab
        pFrm->Next();
        break;
    case 10:    // Enter
        bRet = false;
        break;
    case 27:    // Escape
        bRet = false;
        break;
    default:
        break;
    }
    
    return bRet;
}

void CECInputBox::DoClick(TObject* Sender)
{
    int i = 0;
    CECControl* p = (CECControl*)Sender;
    if (p->Type() == CT_BUTTON)
    {
        CECButton* pBtn = (CECButton*)p;
        if (pBtn->m_nTag == 1 && pBtn->Parent() != NULL)
        {
            CECControl* pParent = (CECControl*)pBtn->Parent();
            if (pParent->Type() == CT_FORM)
            {
                ((CECForm*)pParent)->m_nModalResult = MR_OK;
            }
        }
   }
}


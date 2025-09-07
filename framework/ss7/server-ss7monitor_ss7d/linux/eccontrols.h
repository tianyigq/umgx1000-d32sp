/*******************************************************************
* 文件名称: eccontrols.h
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
#ifndef _eccontrols_H_
#define _eccontrols_H_

#include "./kylib/include/KYLib.h"
#include "panel.h"
#include "form.h"
#include "menu.h"
#include "curses.h"

enum CECControlType
{
    CT_BASE         = 0,
    CT_FORM         = 1,
    CT_LABLE        = 2,
    CT_BUTTON       = 3,
    CT_EDIT         = 4,
    CT_LISTVIEW     = 5,
    CT_COMBOBOX     = 6,
    CT_GROUPBOX     = 7,
    CT_CHECKBOX     = 8,
    CT_RADIOBOX     = 9,
    CT_LISTBOX      = 10
};

enum ModalResult
{
    MR_CANCEL       = 0,
    MR_OK           = 1
};

enum CMsgType
{
    MB_OK               = 0,
    MB_OKCANCEL         = 1,
    MB_ABORTRETRYIGNORE = 2,
    MB_YESNOCANCEL      = 3,
    MB_YESNO            = 4,
    MB_RETRYCANCEL      = 5
};

enum CMsgDefButton
{
    MB_DEFBUTTON1       = 0,
    MB_DEFBUTTON2       = 0x100,
    MB_DEFBUTTON3       = 0x200,
    MB_DEFBUTTON4       = 0x300
};

enum CMsgBoxResult
{
    IDNONE      = 0,    // 未使用
    IDOK        = 1,
    IDCANCEL    = 2,
    IDABORT     = 3,
    IDRETRY     = 4,
    IDIGNORE    = 5,
    IDYES       = 6,
    IDNO        = 7,
    IDCLOSE     = 8
};

typedef struct tagListData
{
    KYString    strText;
    bool        bSelected;
    void*       pData;
    TKYStringList*  pSubItems;
    bool        bVisible;
} ListData;

typedef struct tagListHdr
{
    KYString    strText;
    int         nWidth;
} ListHdr;

class CECButton;
class CECForm;


////////////////////////////////////////////////////////////////////////////////
// CECControl
class CECControl
{
    friend class CECButton;
    friend class CECForm;
public:
    static void InitStatic();
    static void FreeStatic();
    
    typedef bool (TObject::*TDoKeyPress)(TObject* Sender, int nKey);
    typedef struct
    {
        TDoKeyPress Method;
        void*       Object;
    } TOnKeyPress;

    typedef bool (TObject::*TDoActiveChildChanged)(TObject* Sender);
    typedef struct
    {
        TDoActiveChildChanged   Method;
        void*                   Object;
    } TOnActiveChildChanged;

public:
    CECControl();
    CECControl(int nLines, int nCols, int begin_y, int begin_x);    
    virtual ~CECControl();

    KYString    Title() const       { return m_strTitle; }
    KYString    Hint() const        { return m_strHint; }
    int     Left() const;
    int     Top() const;
    int     Width() const           { return m_nWidth; }
    int     Height() const          { return m_nHeight; }
    int     Bottom() const          { return Top() + m_nHeight; }
    int     Right() const           { return Left() + m_nWidth; }
    virtual bool    Visible() const;
    int     TabOrder() const        { return m_nTabOrder; }
    void    SetHint(const KYString& strHint)    { m_strHint = strHint; }
    CECControl* Parent() const      { return m_pParent; }
    void*   Data() const            { return m_pData; }
    virtual bool    IsEnabled() const       { return m_bEnabled; }
    virtual void    SetEnabled(bool bEnabled) { m_bEnabled = bEnabled; }
    bool    CanFocus()  { return m_bEnabled && m_bVisible && m_bTabStop; }
    void    SetTitle(const KYString& strTitle);
    void    SetWindow(WINDOW* pWin);
    void    SetTop(int nTop);
    void    SetLeft(int nLeft);
    void    SetWidth(int nWidth);
    void    SetHeight(int nHeight);
    void    SetForeColor(chtype ch);
    void    SetBackColor(chtype ch);
    void    SetVisible(bool bVisible);
    void    SetTabStop(bool bStop);
    void    SetShowTitle(bool bShowTitle);
    void    SetShowBorder(bool bShowBorder);
    void    SetParent(CECControl* pParent);
    void    SetData(void* pData)    { m_pData = pData; }
    virtual void Refresh();
    virtual void Paint(bool bRefresh = false) = 0;
    bool    First();
    bool    Next();
    bool    Prior();
    bool    LeftCtrl();
    bool    RightCtrl();
    bool    TopCtrl();
    bool    BottomCtrl();
    int     Type()                  { return m_nType; }
    bool    RadioBoxCheck(CECControl* pItem);
    bool    IsChildActive(CECControl* pChild);
    bool    SetActiveChild(CECControl* pChild);
    bool    SetDefaultChild(CECControl* pChild);
    CECControl* ActiveChild();
    int     ActiveChildIndex() { return m_nActiveChild; }
    int     ChildCount()        { return m_pChilds->Count(); }
    bool    HasChild()          { return m_pChilds->Count() > 0; }
    void    SetLeftCtrl(CECControl* pCtrl)      { m_pLeftCtrl = pCtrl; }
    void    SetRightCtrl(CECControl* pCtrl)     { m_pRightCtrl = pCtrl; }
    void    SetTopCtrl(CECControl* pCtrl)       { m_pTopCtrl = pCtrl; }
    void    SetBottomCtrl(CECControl* pCtrl)    { m_pBottomCtrl = pCtrl; }

public:
    TOnKeyPress OnKeyPress;
    TOnActiveChildChanged   OnActiveChildChanged;
    virtual bool        DoKeyPress(TObject* Sender, int nKey);
protected:
    int         AddChild(CECControl* pChild);
    void        DelChild(CECControl* pChild);
    void        DoActiveChildChanged(TObject* Sender);
    static void LockPaint()     { m_pLock->Enter(); }
    static void UnlockPaint()   { m_pLock->Leave(); }
protected:
    CECControl* m_pParent;
    KYString    m_strTitle;
    int         m_nLeft;
    int         m_nTop;
    int         m_nWidth;
    int         m_nHeight;
    chtype      m_nForeColor;
    chtype      m_nBackColor;
    bool        m_bVisible;
    bool        m_bShowTitle;
    bool        m_bShowBorder;
    bool        m_bEnabled;
    
    WINDOW*     m_pWin;
    PANEL*      m_pPnl;
    //CECControl* m_pParent;
    TKYList*    m_pChilds;
    int         m_nActiveChild;
    int         m_nTabOrder;
    bool        m_bActive;
    bool        m_bTabStop;
    int         m_nType;
    KYString    m_strHint;
    int         m_nDefChild;
    void*       m_pData;
    CECControl* m_pLeftCtrl;
    CECControl* m_pRightCtrl;
    CECControl* m_pTopCtrl;
    CECControl* m_pBottomCtrl;
private:
    static      TKYCritSect* m_pLock;
};

////////////////////////////////////////////////////////////////////////////////
// CECForm  todo
class CECForm : public CECControl
{
public:
    CECForm(int nLines, int nCols, int begin_y, int begin_x);
    virtual ~CECForm();
    void    Show();
    void    Hide();
    void    Close();
    int     ShowModal();
    virtual void Paint(bool bRefresh = false);
protected:
    virtual void OnShow() {};
public:
    int     m_nModalResult;
private:
    static int  m_nCount;
};


////////////////////////////////////////////////////////////////////////////////
// CECLabel
class CECLabel : public CECControl
{
public:
    CECLabel(int nRows, int nCols, int begin_y, int begin_x);
    virtual ~CECLabel();
    virtual void Paint(bool bRefresh = false);
    void    Show();
protected:
private:
    static int  m_nCount;

};

////////////////////////////////////////////////////////////////////////////////
// CECMsgBox  todo
class CECMsgBox : public CECForm
{
public:
    static int  MsgBox(CECControl* pOwner, const KYString& strCaption = "",
                       const KYString& strMsg = "", DWord uType = 0,
                       Word wLines = 15, Word wCols = 40);
    static void SetBtnText(const KYString& strBtnTest); // 按照 CMsgBoxResult 的顺序 以 | 分隔
protected:
    CECMsgBox();
    virtual ~CECMsgBox();

protected:
    void    DoBtnClick(TObject* Sender);
    virtual bool    DoKeyPress(TObject* Sender, int nKey);
private:
    CECLabel*   m_pMsg;
    CECButton*  m_pBtn1;
    CECButton*  m_pBtn2;
    CECButton*  m_pBtn3;
    int         m_nEsc;

    static KYString m_strBtnText[9];
};

////////////////////////////////////////////////////////////////////////////////
// CECButton
class CECButton : public CECControl
{
public:
   typedef void (TObject::*TDoClick)(TObject* Sender);
   typedef struct
   {
      TDoClick      Method;
      void*         Object;
   } TOnClick;
public:
    CECButton(int nCols, int begin_y, int begin_x);
    virtual ~CECButton();
    virtual void Paint(bool bRefresh = false);
    void    Show();
    void    SetEnabled(bool bEnable = true);
    bool    Click2Form()    { return m_bClick2Form; }
    void    SetClick2Form(bool bClick2Form) { m_bClick2Form = bClick2Form; }
public:
    TOnClick    OnClick;
    int         m_nTag;
protected:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
    void DoClick(TObject* Sender);
protected:
private:
    static int  m_nCount;
    bool        m_bDefault;
    bool        m_bClick2Form;
};

////////////////////////////////////////////////////////////////////////////////
// CECEdit  todo
class CECEdit : public CECControl
{
public:
   typedef void (TObject::*TDoExitFocus)(TObject* Sender);
   typedef struct
   {
      TDoExitFocus  Method;
      void*         Object;
   } TOnExitFocus;
   
   TOnExitFocus     OnExitFocus;   
public:
    CECEdit(int nCols, int begin_y, int begin_x, int nMaxLen = -1);
    virtual ~CECEdit();
    virtual void Paint(bool bRefresh = false);
    
    void SetEnabled(bool bEnable = true);
    KYString  Text() const    { return m_strText; }
    KYString  TrimedText() const { return Trim(m_strText); }
    int       IntValue() const;
    void  SetText(const KYString& strText);
    void  SetIntValue(int nInt, bool bSigned = true);
    void  SetDigital(bool bDigital = true);
    //void  SetMaxLen(int nMaxLen);
    void  SetValueRange(int nMin, int nMax);
    void  SetRegExp(const KYString& strRegExp);
    void  SetType(FIELDTYPE* ft);
    bool  Checked();
protected:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
    void DoExitFocus(TObject* Sender);
private:
    static int  m_nCount;
    FIELD*      m_pField[2];
    KYString    m_strText;
    FORM*       m_pForm;
    bool        m_bDigital;
    int         m_nMaxLen;
    int         m_nMinValue;
    int         m_nMaxValue;
    FIELDTYPE*  m_nFieldType;
    KYString    m_strRegExp;
    bool        m_bShowCurs;
};

////////////////////////////////////////////////////////////////////////////////
// CECListView  todo
class CECListView : public CECControl
{
public:
    typedef void (TObject::*TDoItemSelect)(TObject* Sender, int nIndex);
    typedef struct
    {
        TDoItemSelect   Method;
        void*           Object;
    } TOnItemSelect;
    
    TOnItemSelect OnItemSelect;

    typedef void (TObject::*TDoItemEnter)(TObject* Sender, int nIndex);
    typedef struct
    {
        TDoItemEnter    Method;
        void*           Object;
    } TOnItemEnter;
    
    TOnItemEnter OnItemEnter;
public:
    CECListView(int nLines, int nCols, int begin_y, int begin_x);
    virtual ~CECListView();
    virtual void Paint(bool bRefresh = false) ;
    
    int         AddHdr(const KYString& strText, int nWidth);
    bool        SetHdr(int nIndex, const KYString& strText, int nWidth);
    KYString    GetHdr(int nIndex);
    void        DelHdr(int nIndex);

    int         AddItem(const KYString& strName, void* pData = NULL);
    int         SetItemVisible(int nItemIndex, bool bVisible);
    int         AddSubItem(int nItemIndex, const KYString& strText, void* pData = NULL);
    bool        SetSubItem(int nItemIndex, int nSubIndex, const KYString& strText);
    bool        SetSubData(int nItemIndex, int nSubIndex, void* pData = NULL);
    void*       GetSubData(int nItemIndex, int nSubIndex);
    void        DelSubItem(int nItemIndex, int nSubIndex);
    KYString    GetSubItem(int nItemIndex, int nSubIndex);
    int         SelectedItemIndex();
    bool        ExchangeItem(int nIndex1, int nIndex2);
    int         InsertItem(int nIndex, const KYString& strName, void* pData = NULL);

    KYString    Name(int nIndex);
    void*       ItemData(int nIndex);
    bool        SetName(int nIndex, const KYString& strName);
    bool        SetData(int nIndex, void* pData = NULL);
    int         IndexOfName(const KYString& strName);
    void        Select(int nIndex);
    void        SelectAll(bool bSelected, int nExceptIndex = -1);
    void        SelectInv();
    int         GetNextIndex(int nStartIndex = 0, bool bSelected = true);
    int         DeleteByName(const KYString& strName);
    void        DeleteItem(int nIndex);
    void        DeleteSelected();
    void        Clear();
    int         Count() { return m_nAvailData; }
    void        SetSelectMode(bool bMultiSelect = true);
    void        GetNames(TKYStringList& NameList);
    void        NextCursor();
    void        PriorCursor();
    void        NextCircleCursor();
    void        SetEnter(bool bEnter)   { m_bEnter = bEnter; }
protected:
    void        FirstLine();
    
    int         NextPage();
    int         PriorPage();
    int         NextLine();
    int         PriorLine();
    int         NextActLine();
    int         PriorActLine();

    void        Lock() { if (NULL != m_pLock) m_pLock->Enter(); }
    void        Unlock() { if (NULL != m_pLock) m_pLock->Leave(); }
    void        Select(int nIndex, bool bSelected);
    void        CalcScroll();
    void        DrawScroll();
    virtual bool        DoKeyPress(TObject* Sender, int nKey);
    void        DoItemSelect(TObject* Sender, int nIndex);
    void        DoItemEnter(TObject* Sender, int nIndex);
    KYString    GetItemText(int nIndex, bool& bSelected);
    void        PaintLine(int nIndex, bool bRefresh = false);
protected:
    TKYList*    m_pDataList;
private:
    bool        m_bMutliSelect;
    static int  m_nCount;
    TKYCritSect* m_pLock;
    int         m_nCurPage;
    int         m_nCurLine;
    int         m_nCountPerPage;
    int         m_nCountCurPage;
    int         m_nActLine;         // 当前可见的活动行(从0开始)
    int         m_nScrollPos;
    int         m_nAvailData;       // 有效数据个数，即m_pDataList->Count();
    int         m_nMaxX;
    int         m_nMaxY;
    void*       m_pActData;
    bool        m_bEnter;
    int         m_nSelIndex;
    TKYStringList*  m_pHeader;
};

////////////////////////////////////////////////////////////////////////////////
// CECComboBox  todo
class CECComboBox : public CECControl
{
public:
   typedef void (TObject::*TDoChange)(TObject* Sender, int nIndex);
   typedef struct
   {
      TDoChange     Method;
      void*         Object;
   } TOnChange;
public:
   TOnChange        OnChange;
public:
    CECComboBox(int nCols, int begin_y, int begin_x);
    virtual ~CECComboBox();
    virtual void Paint(bool bRefresh = false) ;
    
    void SetDropDownCount(int nCount);
    int DropDownCount() const   { return m_nDropDownCount; }

    void SetEnabled(bool bEnable = true);
    void Show();
    KYString Text() const { return m_strText; }
    int AddItem(const KYString& strItemName);
    bool DeleteItem(const KYString& strItemName);
    bool DeleteItem(int nItemIndex);
    int Count() { return m_nItemCount; }
    int ItemIndex() { return m_nCurrentItemIndex; }
    int IndexByName(const KYString& strItemName);
    bool SetItemIndex(int nIndex);
    void Clear();
protected:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
    void DoChange(TObject* Sender, int nIndex);
private:
    bool        m_bChanged;
    static int  m_nCount;
    FIELD*      m_pField[2];
    FORM*       m_pForm;
    ITEM*       m_pItem[1024];
    MENU*       m_pMenu;
    int         m_nCurrentItemIndex;
    int         m_nItemCount;
    KYString    m_strText;
    int         m_nDropDownCount;
};

////////////////////////////////////////////////////////////////////////////////
// CECGroupBox  todo
class CECGroupBox : public CECControl
{
public:
    CECGroupBox(int nLines, int nCols, int begin_y, int begin_x);
    virtual ~CECGroupBox();
    virtual void Paint(bool bRefresh = false);
    bool    AddItem(CECControl* pItem);
    void    DeleteItem(CECControl* pItem);
    bool    RadioBoxCheck(CECControl* pItem);
protected:
    TKYList*        m_pCheckBoxs;
    TKYList*        m_pRadioBoxs;
private:
    static int  m_nCount;
};

////////////////////////////////////////////////////////////////////////////////
// CECCheckBox  todo
class CECCheckBox : public CECControl
{
    friend class CECGroupBox;
public:
   typedef void (TObject::*TDoClick)(TObject* Sender, bool bChecked);
   typedef struct
   {
      TDoClick      Method;
      void*         Object;
   } TOnClick;
   TOnClick    OnClick;
public:
    CECCheckBox(int nCols, int begin_y, int begin_x);
    virtual ~CECCheckBox();
    virtual void Paint(bool bRefresh = false) ;
    
    virtual void SetEnabled(bool bEnable = true);
    virtual bool IsEnabled() { return m_bTabStop; }
    KYString Caption() const { return m_strCaption; }
    void SetCaption(const KYString& strCaption);
    void SetChecked(bool bChecked = true, bool bRefresh = true);
    bool IsChecked() { return m_bChecked; }
    void SetGroupBox(CECGroupBox *pGroupBox);
protected:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
    void DoClick(TObject* Sender, bool bChecked);
private:
    static int      m_nCount;
    KYString        m_strPrefix1;
    KYString        m_strPrefix2;
    KYString        m_strCaption;
    bool            m_bChecked;
    CECGroupBox    *m_pGroupBox;
};

////////////////////////////////////////////////////////////////////////////////
// CECRadioBox  todo
class CECRadioBox : public CECControl
{
    friend class CECGroupBox;
public:
    typedef void (TObject::*TDoClick)(TObject* Sender);
    typedef struct
    {
        TDoClick      Method;
        void*         Object;
    } TOnClick;
    TOnClick    OnClick;
public:
    CECRadioBox(int nCols, int begin_y, int begin_x);
    virtual ~CECRadioBox();
    virtual void Paint(bool bRefresh = false);
    
    KYString Caption() const { return m_strCaption; }
    void SetCaption(const KYString& strCaption);
    void SetChecked(bool bChecked = true);
    bool IsChecked() { return m_bChecked; }
    void SetGroupBox(CECGroupBox *pGroupBox);
protected:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
    void DoClick(TObject* Sender);
public:
    CECGroupBox    *m_pGroupBox;
private:
    static int  m_nCount;
    KYString    m_strPrefix1;
    KYString    m_strPrefix2;
    KYString    m_strCaption;
    bool        m_bChecked;
};

////////////////////////////////////////////////////////////////////////////////
// CECListBox  todo
class CECListBox : public CECControl
{
public:
    CECListBox(int nLines, int nCols, int begin_y, int begin_x,
               int nReserve1 = 0, int nReserve2 = 0);
    virtual     ~CECListBox();
    virtual     void Paint(bool bRefresh = false) ;

    bool        AddItem(const KYString& strItem, bool bFront = true);
    void        DeleteItem(int nIndex);
    int         ItemIndex(const KYString& strItem);
    int         ItemCount() { return m_nAvailData; }
    void        Clear();
    int         NextPage();
    int         PriorPage();
    int         NextLine();
    int         PriorLine();
    int         NextActLine();
    int         PriorActLine();
    void        SetFlag(int nFlag = 0x00000001);
protected:
    void        Lock() { if (NULL != m_pLock) m_pLock->Enter(); }
    void        Unlock() { if (NULL != m_pLock) m_pLock->Leave(); }
    int         ShowBackBox();
    bool        AddItem(ListData* pItem);
    void        CalcScroll();
    void        DrawScroll();
    void        Select(int nIndex);
    void        SelectAll(bool bSelected = true);
    void        Back2Front();
    void        DeleteFrontItems();
    virtual bool        DoKeyPress(TObject* Sender, int nKey);
protected:
    int         m_nCurPage;
    int         m_nCurLine;
    int         m_nCountPerPage;
    int         m_nCountCurPage;
    int         m_nActLine;         // 当前可见的活动行(从0开始)
    void*       m_pActData;
    int         m_nScrollPos;
    int         m_nAvailData;
    int         m_nMaxX;
    int         m_nMaxY;
    TKYList*    m_pItems;
private:
    static int  m_nCount;
    int         m_nFlag;
    CECListBox* m_pFrontBox;
    CECListBox* m_pBackBox;
    TKYCritSect* m_pLock;
};

////////////////////////////////////////////////////////////////////////////////
// CECInputBox  todo
class CECInputBox
{
public:
    CECInputBox(CECForm* pOwner, const char* pszCaption, bool bDigital = false,
                const char* pszDefalutStr = NULL);
    virtual ~CECInputBox();
    int     ShowModal();
    KYString Text() const { return m_strText; }
protected:
    virtual bool DoKeyPress(TObject* Sender, int nKey);
    void DoClick(TObject* Sender);
private:
    static int  m_nCount;
    char        m_szCaption[40];
    int         m_nModalResult;
    KYString    m_strText;
    bool        m_bDigital;
    CECForm*    m_pOwner;
};

////////////////////////////////////////////////////////////////////////////////
// CECPageControl
class CECPageControl : public CECControl
{
public:
    CECPageControl(int nLines, int nCols, int begin_y, int begin_x);
    virtual ~CECPageControl();
    virtual void Paint(bool bRefresh = false);
public:
private:
    static int  m_nCount;
};

////////////////////////////////////////////////////////////////////////////////
// CECTabSheet
class CECTabSheet : public CECControl
{
public:
    CECTabSheet(int nLines, int nCols, int begin_y, int begin_x);
    virtual ~CECTabSheet();
    virtual void Paint(bool bRefresh = false);
public:
private:
    static int  m_nCount;
};

#endif

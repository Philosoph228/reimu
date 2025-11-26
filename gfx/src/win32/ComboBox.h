#pragma once

#include "Window.h"

class ComboBox : public Window {
public:
    ComboBox() {};
    ComboBox(HWND hwnd);
    virtual ~ComboBox() {};

    int AddItem(PCWSTR text, LPARAM data);
    int AddString(PCWSTR text);
    int DeleteString(int index);
    int FindItemData(LPARAM data);
    int GetCount();
    LRESULT GetItemData(int index);
    int GetCurSel();
    void ResetContent();
    BOOL SetCueBannerText(PCWSTR text);
    int SetCurSel(int index);
    BOOL SetEditSel(int start, int end);
    int SetItemData(int index, LPARAM data);

protected:
    virtual void PreCreate(CREATESTRUCT& cs);
    virtual void OnCreate(HWND hwnd, LPCREATESTRUCT lpcs);
};

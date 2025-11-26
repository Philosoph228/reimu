#include "Base.h"

#include "ComboBox.h"

ComboBox::ComboBox(HWND hwnd) {
    SetHWND(hwnd);
}

int ComboBox::AddItem(PCWSTR text, LPARAM data) {
    int index = ComboBox_AddString(m_hwnd, text);
    return ComboBox_SetItemData(m_hwnd, index, data);
}

int ComboBox::AddString(PCWSTR text) {
    return ComboBox_AddString(m_hwnd, text);
}

int ComboBox::DeleteString(int index) {
    return ComboBox_DeleteString(m_hwnd, index);
}

int ComboBox::FindItemData(LPARAM data) {
    for (int i = 0; i < GetCount(); ++i) {
        if (data == GetItemData(i)) {
            return i;
        }
    }

    return CB_ERR;
}

int ComboBox::GetCount() {
    return ComboBox_GetCount(m_hwnd);
}

LRESULT ComboBox::GetItemData(int index) {
    return ComboBox_GetItemData(m_hwnd, index);
}

int ComboBox::GetCurSel() {
    return ComboBox_GetCurSel(m_hwnd);
}

void ComboBox::ResetContent() {
    ComboBox_ResetContent(m_hwnd);
}

BOOL ComboBox::SetCueBannerText(PCWSTR text) {
    return ComboBox_SetCueBannerText(m_hwnd, text);
}

int ComboBox::SetCurSel(int index) {
    return ComboBox_SetCurSel(m_hwnd, index);
}

BOOL ComboBox::SetEditSel(int start, int end) {
    return SendMessage(CB_SETEDITSEL, start, end);
}

int ComboBox::SetItemData(int index, LPARAM data) {
    return ComboBox_SetItemData(m_hwnd, index, data);
}

void ComboBox::PreCreate(CREATESTRUCT& cs) {
    cs.dwExStyle = WS_EX_CLIENTEDGE;
    cs.lpszClass = WC_COMBOBOX;
    cs.style = CBS_DROPDOWN | CBS_HASSTRINGS | WS_CHILD | WS_TABSTOP | WS_VISIBLE;
}

void ComboBox::OnCreate(HWND hwnd, LPCREATESTRUCT lpcs) {
    Window::OnCreate(hwnd, lpcs);
}

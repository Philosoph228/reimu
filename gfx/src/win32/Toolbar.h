#ifndef TOOLBAR_H
#define TOOLBAR_H

#include "Window.h"

#include <vector>

class Toolbar : public Window {
public:
    Toolbar() {};

    Toolbar(HWND hWnd) {
        SetHWND(hWnd);
    }

    virtual ~Toolbar() {};

    void OnPaint(HDC hdc, LPPAINTSTRUCT ps) override {
    }

    BOOL EnableButton(int commandId, bool enabled) {
        TBBUTTONINFO tbbi{};
        tbbi.cbSize = sizeof(TBBUTTONINFO);
        tbbi.dwMask = TBIF_STATE;

        SendMessage(TB_GETBUTTONINFO, commandId, reinterpret_cast<LPARAM>(&tbbi));

        if (enabled) {
            tbbi.fsState |= TBSTATE_ENABLED;
            tbbi.fsState &= ~TBSTATE_INDETERMINATE;
        } else {
            tbbi.fsState |= TBSTATE_INDETERMINATE;
            tbbi.fsState &= ~TBSTATE_ENABLED;
        }

        return SendMessage(TB_SETBUTTONINFO, commandId, reinterpret_cast<LPARAM>(&tbbi));
    }

    int GetHeight() {
        RECT rect;
        SendMessage(TB_GETITEMRECT, 1, reinterpret_cast<LPARAM>(&rect));
        return rect.bottom;
    }

    BOOL GetButton(int index, TBBUTTON& tbb) {
        return SendMessage(TB_GETBUTTON, index, reinterpret_cast<LPARAM>(&tbb));
    }

    int GetButtonCount() {
        return SendMessage(TB_BUTTONCOUNT, 0, 0);
    }

    int GetButtonIndex(int commandId) {
        TBBUTTONINFO tbbi{};
        tbbi.cbSize = sizeof(tbbi);
        tbbi.dwMask = TBIF_COMMAND;
        tbbi.idCommand = commandId;

        return SendMessage(TB_GETBUTTONINFO, commandId, reinterpret_cast<LPARAM>(&tbbi));
    }

    DWORD GetButtonSize() {
        return SendMessage(TB_GETBUTTONSIZE, 0, 0);
    }

    DWORD GetButtonStyle(int index) {
        TBBUTTON tbb{};
        SendMessage(TB_GETBUTTON, index, reinterpret_cast<LPARAM>(&tbb));
        return tbb.fsStyle;
    }

    PCWSTR GetButtonTooltip(int index) {
        if (index < static_cast<int>(m_tooltipText.size())) {
            if (!m_tooltipText[index].empty()) {
                return m_tooltipText[index].c_str();
            }
        }

        return nullptr;
    }

    int GetHotItem() {
        return SendMessage(TB_GETHOTITEM, 0, 0);
    }

    DWORD GetPadding() {
        return SendMessage(TB_GETPADDING, 0, 0);
    }

    INT HitTest(POINT& point) {
        return SendMessage(TB_HITTEST, 0, reinterpret_cast<LPARAM>(&point));
    }

    int InsertButton(int index, int bitmap, int commandId, BYTE state, BYTE style, DWORD_PTR data, LPCWSTR text,
        LPCWSTR tooltip) {
        TBBUTTON tbb{};
        tbb.iBitmap = (style == BTNS_SEP) ? 8 : bitmap;
        tbb.idCommand = commandId;
        tbb.fsState = state;
        tbb.fsStyle = style;
        tbb.dwData = data;

        if (text && *text) {
            tbb.iString = reinterpret_cast<INT_PTR>(text);
        }

        if (tooltip && *tooltip) {
            m_tooltipText.push_back(tooltip);
        } else {
            m_tooltipText.push_back(L"");
        }

        return SendMessage(TB_INSERTBUTTON, index, reinterpret_cast<LPARAM>(&tbb));
    }

    BOOL MapAcelerator(UINT character, UINT& commandId) {
        return SendMessage(TB_MAPACCELERATOR, character, reinterpret_cast<LPARAM>(&commandId));
    }

    BOOL PressButton(int commandId, BOOL press) {
        return SendMessage(TB_PRESSBUTTON, commandId, MAKELPARAM(press, 0));
    }

    BOOL SetButtonImage(int index, int image) {
        TBBUTTONINFO tbbi{};
        tbbi.cbSize = sizeof(TBBUTTONINFO);
        tbbi.dwMask = TBIF_BYINDEX | TBIF_IMAGE;
        tbbi.iImage = image;

        return SendMessage(TB_SETBUTTONINFO, index, reinterpret_cast<LPARAM>(&tbbi));
    }

    BOOL SetButtonText(int index, PCWSTR text) {
        TBBUTTONINFO tbbi{};
        tbbi.cbSize = sizeof(TBBUTTONINFO);
        tbbi.dwMask = TBIF_BYINDEX | TBIF_TEXT;
        tbbi.pszText = const_cast<PWSTR>(text);

        return SendMessage(TB_SETBUTTONINFO, index, reinterpret_cast<LPARAM>(&tbbi));
    }

    BOOL SetButtonTooltip(int index, PCWSTR tooltip) {
        if (index > static_cast<int>(m_tooltipText.size())) {
            return FALSE;
        } else {
            m_tooltipText[index] = tooltip;
            return TRUE;
        }
    }

    int SetHotItem(int index) {
        return SendMessage(TB_SETHOTITEM, index, 0);
    }

    int SetHotItem(int index, DWORD flags) {
        return SendMessage(TB_SETHOTITEM2, index, flags);
    }

    void SetImageList(HIMAGELIST hImageList) {
        // SendMessage(TB_SETBITMAPSIZE, 0, MAKELONG(dx, dy));
        SendMessage(TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(hImageList));
    }

protected:
    virtual void PreCreate(CREATESTRUCT& cs) {
        cs.dwExStyle = 0;
        cs.lpszClass = TOOLBARCLASSNAME;
        cs.style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | CCS_NODIVIDER | CCS_NOPARENTALIGN | TBSTYLE_FLAT |
                   TBSTYLE_LIST | TBSTYLE_TOOLTIPS | TBSTYLE_TRANSPARENT;
    }

    virtual void OnCreate(HWND hWnd, LPCREATESTRUCT lpcs) {
        SendMessage(TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);
        SendMessage(TB_SETEXTENDEDSTYLE, 0, TBSTYLE_EX_DRAWDDARROWS | TBSTYLE_EX_MIXEDBUTTONS);
        SetImageList(nullptr);
        Window::OnCreate(hWnd, lpcs);
    }

private:
    std::vector<std::wstring> m_tooltipText;
};

#endif // TOOLBAR_H

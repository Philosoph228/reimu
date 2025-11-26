#pragma once

#include "Window.h"

class Dialog : public Window {
public:
    virtual ~Dialog();
    INT_PTR Create(UINT resource_id, HWND parent, bool modal);
    virtual void EndDialog(INT_PTR result);
    HWND GetDlgItem(int id_item) const;

protected:
    virtual void OnCancel();
    virtual BOOL OnClose();
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    INT_PTR DlgProcDefault(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
    virtual INT_PTR DlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

private:
    static INT_PTR CALLBACK StaticDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);
    bool m_modal;
    int m_resourceId;

protected:
    using Window::m_hwnd;
};

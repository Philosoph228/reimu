#include "Base.h"

#include "Window.h"

#include "Dialog.h"

#include "WindowMap.h"

Dialog::~Dialog() {
    EndDialog(0);
}

INT_PTR Dialog::Create(UINT resource_id, HWND parent, bool modal) {
    m_resourceId = resource_id;
    m_modal = modal;

    if (modal) {
        INT_PTR result = ::DialogBoxParam(::GetModuleHandle(nullptr), MAKEINTRESOURCE(resource_id), parent,
            StaticDlgProc, reinterpret_cast<LPARAM>(this));
        m_hwnd = nullptr;
        return result;
    } else {
        m_hwnd = ::CreateDialogParam(::GetModuleHandle(nullptr), MAKEINTRESOURCE(resource_id), parent, StaticDlgProc,
            reinterpret_cast<LPARAM>(this));
        return reinterpret_cast<INT_PTR>(m_hwnd);
    }
}

void Dialog::EndDialog(INT_PTR result) {
    if (IsWindow()) {
        if (m_modal) {
            ::EndDialog(m_hwnd, result);
        } else {
            Destroy();
        }
    }
    m_hwnd = nullptr;
}

HWND Dialog::GetDlgItem(int id_item) const {
    return ::GetDlgItem(m_hwnd, id_item);
}

void Dialog::OnCancel() {
    EndDialog(IDCANCEL);
}

BOOL Dialog::OnClose() {
    return FALSE;
}

BOOL Dialog::OnInitDialog() {
    LoadDynamicLayoutResource(MAKEINTRESOURCE(m_resourceId));
    return TRUE;
}

void Dialog::OnOK() {
    EndDialog(IDOK);
}

INT_PTR Dialog::DlgProcDefault(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CLOSE: {
        return OnClose();
    }
    case WM_COMMAND: {
        switch (LOWORD(wParam)) {
        case IDOK:
            OnOK();
            return TRUE;
        case IDCANCEL:
            OnCancel();
            return TRUE;
        default:
            return OnCommand(wParam, lParam);
        }
        break;
    }
    case WM_INITDIALOG:
        return OnInitDialog();

    case WM_SIZE: {
        SIZE size = {LOWORD(lParam), HIWORD(lParam)};
        OnSize(message, static_cast<UINT>(wParam), size);
        break;
    }
    }

    return FALSE;
}

INT_PTR Dialog::DlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    return DlgProcDefault(hDlg, message, wParam, lParam);
}

INT_PTR Dialog::StaticDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
    Dialog* window = reinterpret_cast<Dialog*>(WindowMap::Instance().GetWindow(hDlg));

    if (!window && message == WM_INITDIALOG) {
        window = reinterpret_cast<Dialog*>(lParam);
        if (window) {
            window->SetHWND(hDlg);
            WindowMap::Instance().Add(hDlg, window);
        }
    }

    if (window) {
        return window->DlgProc(hDlg, message, wParam, lParam);
    } else {
        return FALSE;
    }
}

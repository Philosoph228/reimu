#include "Base.h"

#include "Window.h"

#include "ListView.h"

#include "DynamicDLL.h"
#include <stdexcept>

void ListView::InitListView() {
    // Enable Explorer-style theme
    SetExplorerTheme();

    // Enable grouping in the ListView
    ListView_SetExtendedListViewStyle(m_hwnd, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
}

void ListView::Attach(HWND hwnd) {
    Window::Attach(hwnd);
    InitListView();
}

int ListView::InsertColumn(int index, int width, int width_min, int align, PCWSTR text) {
    if (!(m_hwnd && ::IsWindow(m_hwnd))) {
        throw std::runtime_error("Invalid window handle");
    }

    // If index is -1 and below, get column count and insert column as last column at the end
    if (index < 0) {
        HWND hHeader = reinterpret_cast<HWND>(::SendMessage(m_hwnd, LVM_GETHEADER, 0, 0));
        if (!hHeader) {
            throw std::runtime_error("Unable to get ListView header window handle. Can't count columns.");
            return 0;
        }
        index = ::SendMessage(hHeader, HDM_GETITEMCOUNT, 0, 0);
    }

    LVCOLUMN lvc{};
    lvc.cx = width;
    lvc.cxMin = width_min;
    lvc.fmt = align;
    lvc.mask = LVCF_FMT | LVCF_TEXT | LVCF_WIDTH | (width_min ? LVCF_MINWIDTH : 0);
    lvc.pszText = const_cast<PWSTR>(text);
    return ListView_InsertColumn(m_hwnd, index, &lvc);
}

int ListView::InsertGroup(int index, PCWSTR text, bool collapsable, bool collapsed) {
    LVGROUP lvg{};
    lvg.cbSize = sizeof(lvg);
    lvg.iGroupId = index;
    lvg.mask = LVGF_HEADER | LVGF_GROUPID;
    lvg.pszHeader = const_cast<PWSTR>(text);

    if (collapsable) {
        lvg.mask |= LVGF_STATE;
        lvg.state - LVGS_COLLAPSIBLE;
        if (collapsed) {
            lvg.state |= LVGS_COLLAPSED;
        }
    }

    return ListView_InsertGroup(m_hwnd, index, &lvg);
}

int ListView::InsertItem(const LVITEM& lvi) {
    return ListView_InsertItem(m_hwnd, &lvi);
}

int ListView::InsertItem(int item, int group, int image, UINT column_count, PUINT columns, LPCWSTR text,
    LPARAM lParam) {
    LVITEM lvi = {0};
    lvi.cColumns = column_count;
    lvi.iGroupId = group;
    lvi.iImage = image;
    lvi.iItem = item;
    lvi.lParam = lParam;
    lvi.puColumns = columns;
    lvi.pszText = const_cast<LPWSTR>(text);

    if (column_count != 0)
        lvi.mask |= LVIF_COLUMNS;
    if (group > -1)
        lvi.mask |= LVIF_GROUPID;
    if (image > -1)
        lvi.mask |= LVIF_IMAGE;
    if (lParam != 0)
        lvi.mask |= LVIF_PARAM;
    if (text != nullptr)
        lvi.mask |= LVIF_TEXT;

    // PostMessage(m_hwnd, LVM_INSERTITEM, 0, reinterpret_cast<WPARAM>(&lvi));
    return ListView_InsertItem(m_hwnd, &lvi);
}

HIMAGELIST ListView::GetImageList(int type) {
    return ListView_GetImageList(m_hwnd, type);
}

void ListView::SetImageList(HIMAGELIST image_list, int type) {
    ListView_SetImageList(m_hwnd, image_list, type);
}

int ListView::GetItemCount() const {
    return ListView_GetItemCount(m_hwnd);
}

void ListView::GetItemText(int item, int subitem, LPWSTR output, int max_length) {
    ListView_GetItemText(m_hwnd, item, subitem, output, max_length);
}

BOOL ListView::SetItem(int index, int subitem, LPCWSTR text) {
    LVITEM lvi{};
    lvi.iItem = index;
    lvi.iSubItem = subitem;
    lvi.mask = LVIF_TEXT;
    lvi.pszText = const_cast<LPWSTR>(text);

    return ListView_SetItem(m_hwnd, &lvi);
}

void ListView::SetItemCount(int count) const {
    ListView_SetItemCount(m_hwnd, count);
}

int ListView::SetView(DWORD view) {
    return ListView_SetView(m_hwnd, view);
}

void ListView::SetExplorerTheme() {
    if (!(m_hwnd && ::IsWindow(m_hwnd))) {
        throw std::runtime_error("Invalid window handle");
    }

    auto uxtheme = DynamicDLL(L"uxtheme.dll", true);
    uxtheme.CallOnce<HRESULT(__stdcall*)(HWND, PCWSTR, PCWSTR)>("SetWindowTheme", m_hwnd, L"Explorer", nullptr);
}

void ListView::SetIconSpacing(int horizontal, int vertical) {
    if (!(m_hwnd && ::IsWindow(m_hwnd))) {
        throw std::runtime_error("Invalid window handle");
    }

    ListView_SetIconSpacing(m_hwnd, horizontal, vertical);
}

void ListView::EnableGroupView(bool flag) const {
    if (!(m_hwnd && ::IsWindow(m_hwnd))) {
        throw std::runtime_error("Invalid window handle");
    }

    ::SendMessage(m_hwnd, LVM_ENABLEGROUPVIEW, static_cast<BOOL>(flag), 0);
}

void ListView::Clear() const {
    ListView_DeleteAllItems(m_hwnd);
}

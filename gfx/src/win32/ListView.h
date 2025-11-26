#pragma once

#include "Window.h"

class ListView : public Window {
public:
    virtual void InitListView();
    void Attach(HWND hwnd) override;
    int InsertColumn(int index, int width, int width_min, int align, PCWSTR text);
    int InsertGroup(int index, PCWSTR text, bool collapsable, bool collapsed);
    int InsertItem(const LVITEM& lvi);
    int InsertItem(int item, int group, int image, UINT column_count, PUINT columns, LPCWSTR text, LPARAM lParam);
    HIMAGELIST GetImageList(int type = LVSIL_NORMAL);
    void SetImageList(HIMAGELIST image_list, int type);
    int GetItemCount() const;
    void GetItemText(int item, int subitem, LPWSTR output, int max_length);
    BOOL SetItem(int index, int subitem, LPCWSTR text);
    void SetItemCount(int count) const;
    int SetView(DWORD view);
    void SetExplorerTheme();
    void SetIconSpacing(int horizontal, int vertical);
    void EnableGroupView(bool flag) const;
    void Clear() const;
};

#pragma once

#include <vector>

class DynamicLayoutItem;
class DynamicLayoutData;
class Window;

class DynamicLayout {
public:
    struct MoveSettings {
        MoveSettings() : m_nXRatio(0), m_nYRatio(0) {
        }

        bool IsHorizontal() const {
            return m_nXRatio > 0;
        }
        bool IsVertical() const {
            return m_nYRatio > 0;
        }
        bool IsNone() const {
            return !IsHorizontal() && !IsVertical();
        };

        int m_nXRatio;
        int m_nYRatio;
    };

    struct SizeSettings {
        SizeSettings() : m_nXRatio(0), m_nYRatio(0) {
        }

        bool IsHorizontal() const {
            return m_nXRatio > 0;
        }
        bool IsVertical() const {
            return m_nYRatio > 0;
        }
        bool IsNone() const {
            return !IsHorizontal() && !IsVertical();
        };

        int m_nXRatio;
        int m_nYRatio;
    };

public:
    DynamicLayout() : m_pHostWnd(nullptr) {
    }
    virtual ~DynamicLayout() = default;

    BOOL Create(Window* pHostWnd);
    UINT AdjustItemRect(const DynamicLayoutItem& item, RECT& rc);
    void Adjust();
    BOOL AddItem(HWND hWnd, MoveSettings moveSettings, SizeSettings sizeSettings);
    DynamicLayoutItem* FindItem(HWND hWnd);
    BOOL PrepareItem(DynamicLayoutItem& item) const;
    RECT GetItemRect(DynamicLayoutItem& item) const;

    // This method the dynamic layout from AFX_DIALOG_LAYOUT resource and then applies the layout to the host window.
    static BOOL LoadResource(Window* pHostWnd, PVOID pResource, DWORD dwSize);

private:
    std::vector<DynamicLayoutItem*> m_listWnd;
    HWND m_hwnd;
    Window* m_pHostWnd;
};

struct DynamicLayoutItem {
public:
    struct Point {
        Point() : x(0.0), y(0.0) {
        }
        double x;
        double y;
    };

    DynamicLayoutItem(HWND hWnd, const DynamicLayout::MoveSettings& moveSettings,
        const DynamicLayout::SizeSettings& sizeSettings) :
        hwnd(hWnd), m_moveSettings(moveSettings), m_sizeSettings(sizeSettings) {};

    HWND hwnd;
    Point m_ptInit;
    Point m_szInit;
    DynamicLayout::MoveSettings m_moveSettings;
    DynamicLayout::SizeSettings m_sizeSettings;
    double x;
};

class DynamicLayoutData {
public:
    struct Item {
        DynamicLayout::MoveSettings m_moveSettings;
        DynamicLayout::SizeSettings m_sizeSettings;
    };

    void CleanUp();
    BOOL ReadResource(PVOID pResource, UINT nSize);
    BOOL ApplyLayoutDataTo(Window* pHostWnd, BOOL bUpdate);

protected:
    std::vector<Item> m_listCtrls;
};

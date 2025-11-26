#include "Base.h"

#include <vector>

#include "DynamicLayout.h"

#include "Window.h"

#include <algorithm>
#include <stdexcept>

#include "Util.h"

void DynamicLayoutData::CleanUp() {
    m_listCtrls.clear();
}

BOOL DynamicLayoutData::ReadResource(PVOID pResource, UINT nSize) {
    if (!(pResource && nSize)) {
        return FALSE;
    }

    CleanUp();

    const BYTE* const pBuf = (BYTE*)pResource;
    const WORD* const pwEnd = (WORD*)(pBuf + nSize);
    const WORD* pw = (WORD*)pBuf;

    // header
    WORD wVersion = *pw++;

    if (wVersion == 0) {
        // data
        while (pw + 4 <= pwEnd) {
            Item itemData;

            itemData.m_moveSettings.m_nXRatio = std::clamp(static_cast<int>(*pw++), 0, 100);
            itemData.m_moveSettings.m_nYRatio = std::clamp(static_cast<int>(*pw++), 0, 100);
            itemData.m_sizeSettings.m_nXRatio = std::clamp(static_cast<int>(*pw++), 0, 100);
            itemData.m_sizeSettings.m_nYRatio = std::clamp(static_cast<int>(*pw++), 0, 100);

            m_listCtrls.push_back(itemData);
        }

        return !m_listCtrls.empty();
    }

    return FALSE;
}

BOOL DynamicLayoutData::ApplyLayoutDataTo(Window* pHostWnd, BOOL bUpdate) {
    if (!pHostWnd->GetHWND() || m_listCtrls.empty()) {
        return FALSE;
    }

    if (!pHostWnd->IsWindow()) {
        throw std::runtime_error("ApplyLayoutDataTo: Window is invalid");
    }

    pHostWnd->EnableDynamicLayout(FALSE);
    pHostWnd->EnableDynamicLayout();

    auto pLayout = pHostWnd->GetDynamicLayout();
    if (!pLayout) {
        return FALSE;
    }

    if (!pLayout->Create(pHostWnd)) {
        return FALSE;
    }

    HWND hwndChild = ::GetWindow(pHostWnd->GetHWND(), GW_CHILD);
    for (auto& item : m_listCtrls) {
        if (!hwndChild) {
            break;
        }

        if (!item.m_moveSettings.IsNone() || !item.m_sizeSettings.IsNone()) {
            pLayout->AddItem(hwndChild, item.m_moveSettings, item.m_sizeSettings);
        }

        hwndChild = ::GetNextWindow(hwndChild, GW_HWNDNEXT);
    }

    if (bUpdate) {
        pLayout->Adjust();
    }

    return TRUE;
}

BOOL DynamicLayout::Create(Window* pHostWnd) {
    if (!pHostWnd->GetHWND()) {
        throw std::runtime_error("Failed to create dynamic layout for window");
        return FALSE;
    }

    m_pHostWnd = pHostWnd;
    return TRUE;
}

UINT DynamicLayout::AdjustItemRect(const DynamicLayoutItem& item, RECT& rc) {
    if (!m_pHostWnd || !::IsWindow(m_pHostWnd->GetHWND())) {
        throw std::runtime_error("Invalid host window");
    }

    ::SetRectEmpty(&rc);

    RECT rcHost;
    ::GetClientRect(m_pHostWnd->GetHWND(), &rcHost);

    if (rcHost.left == 0 && rcHost.right == 0 && rcHost.top == 0 && rcHost.bottom == 0) {
        return SWP_NOMOVE | SWP_NOSIZE;
    }

    UINT uiFlags = 0;
    const double deltaX = 0.01 * RECTWIDTH(&rcHost);
    const double deltaY = 0.01 * RECTHEIGHT(&rcHost);

    DynamicLayoutItem::Point point(item.m_ptInit);
    DynamicLayoutItem::Point size(item.m_szInit);

    // Is horizontal
    if (item.m_moveSettings.IsHorizontal()) {
        point.x += deltaX * item.m_moveSettings.m_nXRatio;
    }

    // Is vertical
    if (item.m_moveSettings.IsVertical()) {
        point.y += deltaY * item.m_moveSettings.m_nYRatio;
    }

    // Is horizontal
    if (item.m_sizeSettings.IsHorizontal()) {
        size.x += deltaX * item.m_sizeSettings.m_nXRatio;
    }

    if (item.m_sizeSettings.IsVertical()) {
        size.y += deltaY * item.m_sizeSettings.m_nYRatio;
    }

    rc.left = (long)point.x + rcHost.left;
    rc.top = (long)point.y + rcHost.top;
    rc.right = rc.left + (long)size.x;
    rc.bottom = rc.top + (long)size.y;

    if (rc.left == (item.m_ptInit.x + rcHost.left) && rc.top == (item.m_ptInit.y + rcHost.top)) {
        uiFlags |= SWP_NOMOVE;
    }

    if (RECTWIDTH(&rc) == item.m_szInit.x && RECTHEIGHT(&rc) == item.m_szInit.y) {
        uiFlags |= SWP_NOSIZE;
    }

    return uiFlags;
}

void DynamicLayout::Adjust() {
    if (m_listWnd.empty()) {
        return;
    }

    HDWP hdwp = ::BeginDeferWindowPos(static_cast<int>(m_listWnd.size()));

    for (auto& item : m_listWnd) {
        if (::IsWindow(item->hwnd)) {
            RECT rcItem;
            UINT uiFlags = AdjustItemRect(*item, rcItem);

            if ((uiFlags & (SWP_NOMOVE | SWP_NOSIZE)) != (SWP_NOMOVE | SWP_NOSIZE)) {
                ::DeferWindowPos(hdwp, item->hwnd, HWND_TOP, rcItem.left, rcItem.top, RECTWIDTH(&rcItem),
                    RECTHEIGHT(&rcItem), uiFlags | SWP_NOZORDER | SWP_NOREPOSITION | SWP_NOACTIVATE | SWP_NOCOPYBITS);
            }
        }
    }

    ::EndDeferWindowPos(hdwp);
}

BOOL DynamicLayout::AddItem(HWND hWnd, MoveSettings moveSettings, SizeSettings sizeSettings) {
    if (!(hWnd && ::IsWindow(hWnd) && ::IsChild(m_pHostWnd->GetHWND(), hWnd))) {
        throw;
        return FALSE;
    }

    // Item already exists
    DynamicLayoutItem* pItem = FindItem(hWnd);
    if (pItem) {
        throw;
        return FALSE;
    }

    pItem = new DynamicLayoutItem(hWnd, moveSettings, sizeSettings);
    if (PrepareItem(*pItem)) {
        m_listWnd.push_back(pItem);
    }

    return TRUE;
}

DynamicLayoutItem* DynamicLayout::FindItem(HWND hWnd) {
    for (auto& item : m_listWnd) {
        if (item->hwnd == hWnd) {
            return item;
        }
    }
    return nullptr;
}

BOOL DynamicLayout::PrepareItem(DynamicLayoutItem& item) const {
    RECT rcHost;
    ::GetClientRect(m_pHostWnd->GetHWND(), &rcHost);

    // Is rect null
    if (rcHost.left == 0 && rcHost.right == 0 && rcHost.top == 0 && rcHost.bottom == 0) {
        throw;
        return FALSE;
    }

    RECT rcChild = GetItemRect(item);

    const double deltaX = 0.01 * RECTWIDTH(&rcHost);
    const double deltaY = 0.01 * RECTHEIGHT(&rcHost);

    item.m_ptInit.x = (double)rcChild.left;
    item.m_ptInit.y = (double)rcChild.top;

    if (item.m_moveSettings.IsHorizontal()) {
        item.m_ptInit.x -= deltaX * item.m_moveSettings.m_nXRatio;
    }

    if (item.m_moveSettings.IsVertical()) {
        item.m_ptInit.y -= deltaY * item.m_moveSettings.m_nYRatio;
    }

    item.m_szInit.x = (double)RECTWIDTH(&rcChild);
    item.m_szInit.y = (double)RECTHEIGHT(&rcChild);

    if (item.m_sizeSettings.IsHorizontal()) {
        item.m_szInit.x -= deltaX * item.m_sizeSettings.m_nXRatio;
    }

    if (item.m_sizeSettings.IsVertical()) {
        item.m_szInit.y -= deltaY * item.m_sizeSettings.m_nYRatio;
    }

    return TRUE;
}

RECT DynamicLayout::GetItemRect(DynamicLayoutItem& item) const {
    RECT rcChild{};

    if (!m_pHostWnd) {
        throw;
        return RECT{};
    }

    ::GetWindowRect(item.hwnd, &rcChild);
    m_pHostWnd->ScreenToClient(&rcChild);

    return rcChild;
}

BOOL DynamicLayout::LoadResource(Window* pHostWnd, PVOID pResource, DWORD dwSize) {
    if (!(pHostWnd->GetHWND() && ::IsWindow(pHostWnd->GetHWND()) && pResource)) {
        return FALSE;
    }

    DynamicLayoutData layoutData;
    BOOL bResult = layoutData.ReadResource(pResource, (UINT)dwSize);
    layoutData.ApplyLayoutDataTo(pHostWnd, FALSE);

    return bResult;
}

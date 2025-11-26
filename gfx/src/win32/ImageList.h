#ifndef IMAGELIST_H
#define IMAGELIST_H

class ImageList {
public:
    ImageList() : m_hImageList(nullptr) {
    }

    ~ImageList() {
        Destroy();
    }

    void operator=(const HIMAGELIST hImageList) {
        SetHandle(hImageList);
    }

    int AddBitmap(HBITMAP hBitmap, COLORREF mask) {
        if (mask != CLR_NONE) {
            return ::ImageList_AddMasked(m_hImageList, hBitmap, mask);
        } else {
            return ::ImageList_Add(m_hImageList, hBitmap, nullptr);
        }
    }

    BOOL BeginDrag(int track, int hotspotX, int hotspotY) {
        return ::ImageList_BeginDrag(m_hImageList, track, hotspotX, hotspotY);
    }

    BOOL Create(int cx, int cy) {
        Destroy();

        m_hImageList = ::ImageList_Create(cx, cy, ILC_COLOR32 | ILC_MASK, 0, 0);

        return m_hImageList != nullptr;
    }

    VOID Destroy() {
        if (m_hImageList) {
            ::ImageList_Destroy(m_hImageList);
            m_hImageList = nullptr;
        }
    }

    BOOL DragEnter(HWND hWndLock, int x, int y) {
        return ::ImageList_DragEnter(hWndLock, x, y);
    }

    BOOL DragLeave(HWND hWndLock) {
        return ::ImageList_DragLeave(hWndLock);
    }

    BOOL DragMove(int x, int y) {
        return ::ImageList_DragMove(x, y);
    }

    BOOL Draw(int index, HDC hdc, int x, int y) {
        return ::ImageList_Draw(m_hImageList, index, hdc, x, y, ILD_NORMAL);
    }

    void Duplicate(HIMAGELIST hImageList) {
        Destroy();

        m_hImageList = ::ImageList_Duplicate(hImageList);
    }

    VOID EndDrag() {
        ::ImageList_EndDrag();
    }

    HIMAGELIST GetHandle() {
        return m_hImageList;
    }

    HICON GetIcon(int index) {
        return ::ImageList_GetIcon(m_hImageList, index, ILD_NORMAL);
    }

    BOOL GetIconSize(int& cx, int& cy) {
        return ::ImageList_GetIconSize(m_hImageList, &cx, &cy);
    }

    BOOL Remove(int index) {
        return ::ImageList_Remove(m_hImageList, index);
    }

    VOID SetHandle(HIMAGELIST hImageList) {
        Destroy();

        m_hImageList = hImageList;
    }

private:
    HIMAGELIST m_hImageList;
};

#endif // IMAGELIST_H

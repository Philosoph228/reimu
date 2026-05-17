#pragma once

// Win32CanvasHost
class Win32CanvasHost : public gfx::ui::CanvasHost {
public:
    Win32CanvasHost(HWND hwnd);

public:
    void InvalidateRegion(const gfx::math::Rect& r) override;
    void PaintNow() override;
    void SetMouseCursor(gfx::ui::MouseCursor cursor) override;

private:
    HWND m_hwnd{nullptr};
};

// GfxHostWnd
class GfxHostWnd : public Window {
public:
    GfxHostWnd() = default;
    virtual ~GfxHostWnd() override = default;

protected:
    void PreCreate(CREATESTRUCT& cs) override;
    void PreRegisterClass(WNDCLASSEX& wcex) override;

    void OnCreate(HWND hwnd, LPCREATESTRUCT lpcs) override;
    void OnSize(UINT message, UINT type, SIZE size) override;
    BOOL OnDestroy() override;
    void OnLButtonDown(int x, int y, UINT keyFlags);
    void OnLButtonUp(int x, int y, UINT keyFlags);
    void OnLButtonDoubleClick(int x, int y, UINT keyFlags);
    void OnMouseMove(int x, int y, UINT keyFlags);
    void OnKeyDown(UINT virtualKey, LPARAM lParam);
    void OnKeyUp(UINT virtualKey, LPARAM lParam);
    void OnChar(WPARAM wParam, LPARAM lParam);
    void OnPaint(HDC hdc, PPAINTSTRUCT pps) override;

    LRESULT WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

    bool NotifyDisplayChange(gfx::ui::WidgetImpl* pWidgetImpl, void* lParam);

private:
    // std::shared_ptr<MyGfxApp> m_gfxApp;
    std::shared_ptr<Win32CanvasHost> m_canvasHost;
};

#include "precomp.hpp"

#include <gfx/ui/EnvBase.hpp> // Using EnvBase

GFX_INLINE gfx::ui::WidgetImpl* AppFrame::Create(gfx::ui::WidgetImpl* hParent) {
    using namespace gfx::ui;

    WidgetImpl* hAppFrame = Widget::Create(hParent);

    m_edit.Create(nullptr);
    m_edit.SetParent(hAppFrame);
    m_edit.SetText("/mnt/share/panitent-1.1.0/panitent/");

    // m_spinner.Create(nullptr);
    // m_spinner.SetParent(hAppFrame);

    m_btnBack.Create(nullptr);
    m_btnBack.SetParent(hAppFrame);
    m_btnBack.SetText("<");

    m_btnForward.Create(nullptr);
    m_btnForward.SetParent(hAppFrame);
    m_btnForward.SetText(">");

    m_btnGo.Create(nullptr);
    m_btnGo.SetParent(hAppFrame);
    m_btnGo.SetText("Go!");

    auto rcFrame = GetClientRect();

    m_listView.Create(nullptr);
    m_listView.SetParent(hAppFrame);

    // m_spinner.Show(true);
    m_btnGo.Show(true);
    m_listView.Show(true);

    return hAppFrame;
}

GFX_INLINE void AppFrame::OnCreate() {
    SetText("Explorer");
    m_points = this->generateRandomPoints(32, 400, 400);
    m_edges = this->generateEdges(m_points, 4);
}

GFX_INLINE void AppFrame::OnCommand(void* wParam, void* lParam) {
    m_points = this->generateRandomPoints(32, 400, 400);
    m_edges = this->generateEdges(m_points, 16);
    Invalidate();
}

GFX_INLINE void AppFrame::OnSize(int newWidth, int newHeight) {
    UpdateLayout();
}

GFX_INLINE void AppFrame::PreCreate(gfx::ui::WidgetCreateStruct& wcs) {
    wcs.style = gfx::ui::WidgetStyle::Overlapped;
}

GFX_INLINE void AppFrame::OnPaint(gfx::GraphicsContext& gc) {

    Widget::OnPaint(gc);
    gfx::math::Rect rcClient = GetClientRect();

    // uint32_t prevColor = gc.GetColor();
    // gc.SetColor(0xFFFFFFFF);
    // gc.DrawRectangle(rcClient, true);
    // gc.SetColor(prevColor);

    constexpr auto PI = std::numbers::pi_v<float>;
    if (true) {
        int segments = m_spinner.GetCount();

        float radius = 100.0f;
        float cx = 200.0f;
        float cy = 200.0f;

        float step = (2.0f * PI) / static_cast<float>(segments);

        // Первая точка
        float prevX = cx + std::cosf(0) * radius;
        float prevY = cy + std::sinf(0) * radius;

        for (size_t i = 1; i <= segments; ++i) {

            float angle = step * i;

            int x = cx + std::cosf(angle) * radius;
            int y = cy + std::sinf(angle) * radius;

            // Соединяем соседние точки линиями
            gc.DrawLine(static_cast<int>(prevX), static_cast<int>(prevY), static_cast<int>(x), static_cast<int>(y));

            prevX = x;
            prevY = y;
        }
    }

    // DrawGraph(gc, m_points, m_edges);
}

GFX_INLINE void AppFrame::OnNcMouseMove(int x, int y) {
    gfx::math::Rect rcClient = GetClientRect();

    gfx::math::Point pt = {x, y};
    gfx::ui::EnvBase::ClientToScreen(m_hwnd, pt);
    int sx = pt.x;
    int sy = pt.y;

    if (m_isDragged) {
        // Compute delta in the same coordinates space as GetWidgetRect().
        // If x,y are client coords, convert them to screen coords first.
        // Here we'll assume x,y are in screen coords; if not, call MapToScreen(x,y).

        int dx = sx - m_lastMousePos.x;
        int dy = sy - m_lastMousePos.y;

        if (dx != 0 || dy != 0) {
            // Get widget rect in screen coordinates
            gfx::math::Rect rcWidget = GetWidgetRect(); // screen coords

            // Apply delta to widget screen position
            int newWidgetScreenX = rcWidget.x1 + dx;
            int newWidgetScreenY = rcWidget.y1 + dy;

            // If we have a parent, convert to parent-relative coords expected by SetWidgetPos
            gfx::ui::WidgetImpl* pParent = GetParent();
            int setX = newWidgetScreenX;
            int setY = newWidgetScreenY;

            if (pParent) {
                gfx::math::Rect rcParent{};
                gfx::ui::EnvBase::GetWidgetRect(pParent, rcParent);
                setX = newWidgetScreenX - rcParent.x1;
                setY = newWidgetScreenY - rcParent.y1;
            }
            // Update widget position relative to parent (or screen if no parent)
            gfx::ui::EnvBase::SetWidgetPos(m_hwnd, setX, setY);

            // remember last mouse in the same coords as x,y (screen coords here)
            m_lastMousePos = {sx, sy};
        }
    }

    Invalidate();
}

GFX_INLINE void AppFrame::OnNcMouseDown(int x, int y) {
    using namespace gfx::ui;

    EnvBase::SetCapture(m_hwnd);

    m_isPressed = true;
    m_isDragged = true;

    gfx::math::Point pt = {x, y};
    EnvBase::ClientToScreen(m_hwnd, pt);
    m_lastMousePos = {pt.x, pt.y};
    Invalidate();
}

GFX_INLINE void AppFrame::OnNcMouseUp(int x, int y) {
    using namespace gfx::ui;

    m_isPressed = false;
    m_isDragged = false;

    EnvBase::ReleaseCapture();

    Invalidate();
}

GFX_INLINE std::vector<gfx::math::Point> AppFrame::generateRandomPoints(int N, int width, int height) {
    std::vector<gfx::math::Point> points;
    points.reserve(N);

    // Seed with high-resolution clock
    std::mt19937 rng(std::chrono::steady_clock::now().time_since_epoch().count());

    std::uniform_int_distribution<int> distX(0, width);
    std::uniform_int_distribution<int> distY(0, height);

    for (int i = 0; i < N; ++i) {
        points.push_back({distX(rng), distY(rng)});
    }

    return points;
}

GFX_INLINE bool AppFrame::ccw(gfx::math::Point A, gfx::math::Point B, gfx::math::Point C) {
    return (C.y - A.y) * (B.x - A.x) > (B.y - A.y) * (C.x - A.x);
}

GFX_INLINE bool AppFrame::intersect(Line l1, Line l2) {
    return ccw(l1.p1, l2.p1, l2.p2) != ccw(l1.p2, l2.p1, l2.p2) && ccw(l1.p1, l1.p2, l2.p1) != ccw(l1.p1, l1.p2, l2.p2);
}

GFX_INLINE double AppFrame::distance(gfx::math::Point a, gfx::math::Point b) {
    return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
}

GFX_INLINE std::vector<AppFrame::Edge> AppFrame::generateEdges(const std::vector<gfx::math::Point>& pts,
    int maxNeighbors) {
    std::vector<Edge> edges;

    for (size_t i = 0; i < pts.size(); ++i) {
        for (size_t j = 0; j < pts.size(); ++j) {
            Line candidate = {pts[i], pts[j]};
            bool ok = true;
            for (auto& e : edges) {
                Line existing = {pts[e.from], pts[e.to]};
                if (intersect(candidate, existing)) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                edges.push_back({int(i), int(j), distance(pts[i], pts[j])});
            }
        }
    }
    return edges;
}

GFX_INLINE void AppFrame::DrawGraph(gfx::GraphicsContext& gc, const std::vector<gfx::math::Point>& pts,
    const std::vector<Edge>& edges) {
    // Draw edges
    for (auto& e : edges) {
        gc.DrawLine(pts[e.from].x, pts[e.from].y, pts[e.to].x, pts[e.to].y);
    }

    for (auto& p : pts) {
        gc.DrawRectangle(p.x - 3, p.y - 3, 7, 7, false);
    }
}

GFX_INLINE void AppFrame::UpdateLayout() {
    using namespace gfx::ui;

    // m_spinner.SetWidgetSize(100, 30);
    // EnvBase::SetWidgetPos(m_spinner.GetHandle(), 0, 0);
    //
    // m_btnGo.SetWidgetSize(100, 30);
    // EnvBase::SetWidgetPos(m_btnGo.GetHandle(), 0, 30);

    auto rcClient = GetClientRect();

    gfx::math::Rect rcButton{};
    rcButton.x2 = 24;
    rcButton.y2 = 24;

    EnvBase::SetWidgetPos(m_btnBack.GetHandle(), rcButton.x1, rcButton.y1);
    m_btnBack.SetWidgetSize(rcButton.Width(), rcButton.Height());

    rcButton.Translate(24, 0);
    EnvBase::SetWidgetPos(m_btnForward.GetHandle(), rcButton.x1, rcButton.y1);
    m_btnForward.SetWidgetSize(rcButton.Width(), rcButton.Height());

    rcButton.Translate(24, 0);
    rcButton.x2 = rcClient.x2;
    rcButton.x2 -= 50;
    EnvBase::SetWidgetPos(m_edit.GetHandle(), rcButton.x1, rcButton.y1);
    m_edit.SetWidgetSize(rcButton.Width(), rcButton.Height());

    EnvBase::SetWidgetPos(m_btnGo.GetHandle(), rcClient.Width() - 50, 0);
    m_btnGo.SetWidgetSize(50, 24);

    m_listView.SetWidgetSize(rcClient.Width(), rcClient.Height() - 24);
    EnvBase::SetWidgetPos(m_listView.GetHandle(), 0, 24);
}

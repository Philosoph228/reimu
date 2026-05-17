#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

#include <gfx/ui/widgets/Button2.hpp>
#include <gfx/ui/widgets/GfxEdit.hpp>
#include <gfx/ui/widgets/GfxListView.hpp>
#include <gfx/ui/widgets/Spinner2.hpp>

class AppFrame : public gfx::ui::Widget {
public:
    AppFrame() = default;
    ~AppFrame() override = default;

    gfx::ui::WidgetImpl* Create(gfx::ui::WidgetImpl* hParent) override;
    void OnCreate() override;
    void OnCommand(void* wParam, void* lParam) override;
    void OnSize(int newWidth, int newHeight) override;
    void PreCreate(gfx::ui::WidgetCreateStruct& wcs) override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnNcMouseMove(int x, int y) override;
    void OnNcMouseDown(int x, int y) override;
    void OnNcMouseUp(int x, int y) override;

    bool m_isPressed{false};
    bool m_isDragged{false};
    gfx::math::Point m_lastMousePos{0, 0};

    struct Edge {
        int from;
        int to;
        double weight;
    };

    struct Line {
        gfx::math::Point p1;
        gfx::math::Point p2;
    };

    std::vector<gfx::math::Point> m_points;
    std::vector<Edge> m_edges;

    std::vector<gfx::math::Point> generateRandomPoints(int N, int width, int height);
    bool ccw(gfx::math::Point A, gfx::math::Point B, gfx::math::Point C);
    bool intersect(Line l1, Line l2);
    double distance(gfx::math::Point a, gfx::math::Point b);
    std::vector<Edge> generateEdges(const std::vector<gfx::math::Point>& pts, int maxNeighbors);
    void DrawGraph(gfx::GraphicsContext& gc, const std::vector<gfx::math::Point>& pts, const std::vector<Edge>& edges);

    gfx::ui::widgets::Spinner2 m_spinner;
    gfx::ui::widgets::Button2 m_btnGo;
    gfx::ui::widgets::Button2 m_btnBack;
    gfx::ui::widgets::Button2 m_btnForward;
    gfx::ui::widgets::GfxListView m_listView;
    gfx::ui::widgets::GfxEdit m_edit;

private:
    void UpdateLayout();
};

#include "AppFrame.inl"

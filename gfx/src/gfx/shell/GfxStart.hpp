#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

namespace gfx::shell {

class GfxStart : public gfx::ui::Widget {
public:
    static constexpr int START_ITEM_HEIGHT = 48;

    struct StartItem final {
        StartItem() = default;
        StartItem(std::string label, int commandId = 0)
            : m_label(label)
            , m_commandId(commandId) {}

        gfx::math::Rect m_rc{};
        std::string m_label = "";
        int m_commandId = 0;
    };

    GfxStart() = default;
    virtual ~GfxStart() = default;

protected:
    void OnCreate() override;
    void OnDestroy() override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnCommand(void* wParam, void* lParam) override;

private:
    void OnMouseDown(int x, int y) override;
    void OnMouseMove(int xLocal, int yLocal) override;

    void MeasureStartItems();
    int ItemHitTest(int x, int y);

    std::vector<StartItem> m_startItems;
    int m_hoverIdx = -1;
};

} // namespace gfx::shell

#include "./GfxStart.inl"

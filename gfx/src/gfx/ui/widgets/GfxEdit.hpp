#pragma once

#include <gfx/math/Math.hpp> // Using gfx::math::Rect
#include <gfx/ui/Widget.hpp> // Using gfx::ui::Widget

namespace gfx {
namespace ui {
namespace widgets {

class GfxEditStyle {
public:
    static constexpr unsigned int Multiline = 1;
};

class GfxEdit : public gfx::ui::Widget {
public:
    GfxEdit() = default;
    ~GfxEdit() override = default;

    void SetEditStyle(unsigned int style);
    unsigned int GetEditStyle() const;

protected:
    void OnCreate() override;
    void OnPaint(gfx::GraphicsContext& gc) override;
    void OnSetFocus() override;
    void OnKillFocus() override;
    void OnKeyDown(const KeyEvent& event) override;
    void OnChar(const CharEvent& event) override;

private:
    void OnMouseDown(int x, int y) override;
    void OnMouseMove(int x, int y) override;
    void OnMouseUp(int x, int y) override;

    bool IsMultiline() const;
    bool HasSelection() const;
    std::pair<size_t, size_t> GetSelectionRange() const;
    std::string GetSelectedText() const;
    void SelectAll();
    void CollapseSelectionTo(size_t offset);
    void MoveCaretTo(size_t offset, bool extendSelection);
    void InsertText(std::string text);
    bool DeleteSelection();
    void DeleteBackward();
    void DeleteForward();
    void EnsureCaretVisible();
    void NormalizeState();
    std::string FilterInputText(const std::string& input) const;
    size_t HitTest(int x, int y) const;
    size_t GetLineStart(size_t offset) const;
    size_t GetLineEnd(size_t lineStart) const;
    size_t GetLineStartByIndex(int targetLine) const;
    int GetLineIndex(size_t offset) const;
    int GetLineCount() const;
    int GetColumn(size_t lineStart, size_t offset) const;
    size_t GetOffsetFromColumn(size_t lineStart, int column) const;
    size_t GetLineMoveOffset(int lineDelta) const;
    static size_t NextUtf8Offset(const std::string& text, size_t offset);
    static size_t PreviousUtf8Offset(const std::string& text, size_t offset);
    static size_t ClampUtf8Offset(const std::string& text, size_t offset);
    static uint32_t DecodeUtf8At(const std::string& text, size_t offset, size_t& nextOffset);
    static bool IsUtf8Continuation(unsigned char ch);
    static std::string DisplayGlyph(uint32_t codepoint);

    unsigned int m_editStyle = 0;
    size_t m_caretOffset = 0;
    size_t m_selectionAnchor = 0;
    int m_scrollX = 0;
    int m_scrollY = 0;
    bool m_hasFocus = false;
    bool m_isSelecting = false;
};

} // namespace widgets
} // namespace ui
} // namespace gfx

#include <gfx/ui/widgets/GfxEdit.inl>

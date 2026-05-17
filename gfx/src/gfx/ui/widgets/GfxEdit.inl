#pragma once

namespace gfx {
namespace ui {
namespace widgets {

static constexpr int GFX_EDIT_PADDING_X = 4;
static constexpr int GFX_EDIT_PADDING_Y = 3;
static constexpr int GFX_EDIT_CHAR_ADVANCE = 6;
static constexpr int GFX_EDIT_LINE_HEIGHT = 10;

GFX_INLINE void GfxEdit::SetEditStyle(unsigned int style) {
    m_editStyle = style;
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE unsigned int GfxEdit::GetEditStyle() const {
    return m_editStyle;
}

GFX_INLINE void GfxEdit::OnCreate() {
}

GFX_INLINE void GfxEdit::OnPaint(gfx::GraphicsContext& gc) {
    NormalizeState();
    EnsureCaretVisible();

    gfx::math::Rect rcClient = GetClientRect();

    uint32_t prevColor = gc.GetColor();
    gc.SetColor(0xFFFFFFFF);
    gc.DrawRectangle(rcClient, true);
    gc.SetColor(prevColor);

    auto bitmapFont = gfx::Bitmap::FromRawData(gfx::g_fontData, 80, 84, gfx::Bitmap::Depth::Bpp1);
    gfx::BitmapFont tilemap(&bitmapFont, gfx::math::SizeI(5, 9));
    std::string text = GetText();
    auto [selectionStart, selectionEnd] = GetSelectionRange();

    int lineCount = IsMultiline() ? GetLineCount() : 1;
    for (int line = 0; line < lineCount; ++line) {
        size_t lineStart = IsMultiline() ? GetLineStartByIndex(line) : 0;
        size_t lineEnd = GetLineEnd(lineStart);
        int y = IsMultiline() ? (GFX_EDIT_PADDING_Y - m_scrollY + line * GFX_EDIT_LINE_HEIGHT)
                              : ((rcClient.Height() - 9) / 2);

        if (y > rcClient.y2 || y + GFX_EDIT_LINE_HEIGHT < rcClient.y1) {
            continue;
        }

        int column = 0;
        for (size_t offset = lineStart; offset < lineEnd;) {
            size_t nextOffset = offset;
            uint32_t codepoint = DecodeUtf8At(text, offset, nextOffset);
            int x = GFX_EDIT_PADDING_X - m_scrollX + column * GFX_EDIT_CHAR_ADVANCE;
            bool selected = selectionStart != selectionEnd && offset < selectionEnd && nextOffset > selectionStart;

            if (selected) {
                uint32_t save = gc.GetColor();
                gc.SetColor(0x000088FF);
                gc.DrawRectangle({x, y, x + GFX_EDIT_CHAR_ADVANCE, y + GFX_EDIT_LINE_HEIGHT}, true);
                gc.SetColor(save);
            }

            uint32_t save = gc.GetColor();
            gc.SetColor(selected ? 0xFFFFFFFF : 0x000000FF);
            tilemap.DrawString(gc, DisplayGlyph(codepoint), x, y);
            gc.SetColor(save);

            offset = nextOffset;
            ++column;
        }
    }

    if (m_hasFocus) {
        size_t lineStart = GetLineStart(m_caretOffset);
        int line = IsMultiline() ? GetLineIndex(m_caretOffset) : 0;
        int column = GetColumn(lineStart, m_caretOffset);
        int x = GFX_EDIT_PADDING_X - m_scrollX + column * GFX_EDIT_CHAR_ADVANCE;
        int y = IsMultiline() ? (GFX_EDIT_PADDING_Y - m_scrollY + line * GFX_EDIT_LINE_HEIGHT)
                              : ((rcClient.Height() - 9) / 2);

        uint32_t save = gc.GetColor();
        gc.SetColor(0x000000FF);
        gc.DrawLine(x, y, x, y + 9);
        gc.SetColor(save);
    }
}

GFX_INLINE void GfxEdit::OnSetFocus() {
    m_hasFocus = true;
    NormalizeState();
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::OnKillFocus() {
    m_hasFocus = false;
    m_isSelecting = false;
    m_selectionAnchor = m_caretOffset;
    EnvBase::ReleaseCapture();
    Invalidate();
}

GFX_INLINE void GfxEdit::OnKeyDown(const KeyEvent& event) {
    NormalizeState();

    if (event.ctrl && !event.alt) {
        switch (event.virtualKey) {
        case 'A':
            SelectAll();
            return;
        case 'C':
            if (HasSelection()) {
                EnvBase::SetClipboardText(GetSelectedText());
            }
            return;
        case 'X':
            if (HasSelection()) {
                EnvBase::SetClipboardText(GetSelectedText());
                DeleteSelection();
                EnsureCaretVisible();
                Invalidate();
            }
            return;
        case 'V':
            InsertText(EnvBase::GetClipboardText());
            return;
        case VK_HOME:
            MoveCaretTo(0, event.shift);
            return;
        case VK_END:
            MoveCaretTo(GetText().size(), event.shift);
            return;
        }
    }

    switch (event.virtualKey) {
    case VK_LEFT:
        MoveCaretTo(PreviousUtf8Offset(GetText(), m_caretOffset), event.shift);
        return;
    case VK_RIGHT:
        MoveCaretTo(NextUtf8Offset(GetText(), m_caretOffset), event.shift);
        return;
    case VK_HOME:
        MoveCaretTo(GetLineStart(m_caretOffset), event.shift);
        return;
    case VK_END:
        MoveCaretTo(GetLineEnd(GetLineStart(m_caretOffset)), event.shift);
        return;
    case VK_UP:
        if (IsMultiline()) {
            MoveCaretTo(GetLineMoveOffset(-1), event.shift);
        }
        return;
    case VK_DOWN:
        if (IsMultiline()) {
            MoveCaretTo(GetLineMoveOffset(1), event.shift);
        }
        return;
    case VK_BACK:
        DeleteBackward();
        return;
    case VK_DELETE:
        DeleteForward();
        return;
    }
}

GFX_INLINE void GfxEdit::OnChar(const CharEvent& event) {
    if (event.codepoint == '\r' || event.codepoint == '\n') {
        if (IsMultiline()) {
            InsertText("\n");
        }
        return;
    }

    if (event.codepoint < 32 || event.codepoint == 127) {
        return;
    }

    InsertText(event.utf8);
}

GFX_INLINE void GfxEdit::OnMouseDown(int x, int y) {
    EnvBase::SetFocus(m_hwnd);
    EnvBase::SetCapture(m_hwnd);
    m_isSelecting = true;

    size_t offset = HitTest(x, y);
    m_caretOffset = offset;
    m_selectionAnchor = offset;
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::OnMouseMove(int x, int y) {
    if (!m_isSelecting) {
        return;
    }

    m_caretOffset = HitTest(x, y);
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::OnMouseUp(int x, int y) {
    if (!m_isSelecting) {
        return;
    }

    m_caretOffset = HitTest(x, y);
    m_isSelecting = false;
    EnvBase::ReleaseCapture();
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE bool GfxEdit::IsMultiline() const {
    return (m_editStyle & GfxEditStyle::Multiline) != 0;
}

GFX_INLINE bool GfxEdit::HasSelection() const {
    return m_caretOffset != m_selectionAnchor;
}

GFX_INLINE std::pair<size_t, size_t> GfxEdit::GetSelectionRange() const {
    return {std::min(m_caretOffset, m_selectionAnchor), std::max(m_caretOffset, m_selectionAnchor)};
}

GFX_INLINE std::string GfxEdit::GetSelectedText() const {
    if (!HasSelection()) {
        return {};
    }

    std::string text = GetText();
    auto [start, end] = GetSelectionRange();
    return text.substr(start, end - start);
}

GFX_INLINE void GfxEdit::SelectAll() {
    std::string text = GetText();
    m_selectionAnchor = 0;
    m_caretOffset = text.size();
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::CollapseSelectionTo(size_t offset) {
    std::string text = GetText();
    m_caretOffset = ClampUtf8Offset(text, offset);
    m_selectionAnchor = m_caretOffset;
}

GFX_INLINE void GfxEdit::MoveCaretTo(size_t offset, bool extendSelection) {
    std::string text = GetText();
    m_caretOffset = ClampUtf8Offset(text, offset);
    if (!extendSelection) {
        m_selectionAnchor = m_caretOffset;
    }

    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::InsertText(std::string text) {
    text = FilterInputText(text);
    if (text.empty()) {
        return;
    }

    std::string current = GetText();
    auto [start, end] = GetSelectionRange();
    current.replace(start, end - start, text);
    SetText(current);
    CollapseSelectionTo(start + text.size());
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE bool GfxEdit::DeleteSelection() {
    if (!HasSelection()) {
        return false;
    }

    std::string text = GetText();
    auto [start, end] = GetSelectionRange();
    text.erase(start, end - start);
    SetText(text);
    CollapseSelectionTo(start);
    return true;
}

GFX_INLINE void GfxEdit::DeleteBackward() {
    if (DeleteSelection()) {
        EnsureCaretVisible();
        Invalidate();
        return;
    }

    std::string text = GetText();
    size_t start = PreviousUtf8Offset(text, m_caretOffset);
    if (start == m_caretOffset) {
        return;
    }

    text.erase(start, m_caretOffset - start);
    SetText(text);
    CollapseSelectionTo(start);
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::DeleteForward() {
    if (DeleteSelection()) {
        EnsureCaretVisible();
        Invalidate();
        return;
    }

    std::string text = GetText();
    size_t end = NextUtf8Offset(text, m_caretOffset);
    if (end == m_caretOffset) {
        return;
    }

    text.erase(m_caretOffset, end - m_caretOffset);
    SetText(text);
    CollapseSelectionTo(m_caretOffset);
    EnsureCaretVisible();
    Invalidate();
}

GFX_INLINE void GfxEdit::EnsureCaretVisible() {
    gfx::math::Rect rcClient = GetClientRect();
    int visibleWidth = std::max(0, rcClient.Width() - GFX_EDIT_PADDING_X * 2);
    int visibleHeight = std::max(0, rcClient.Height() - GFX_EDIT_PADDING_Y * 2);
    int line = IsMultiline() ? GetLineIndex(m_caretOffset) : 0;
    int column = GetColumn(GetLineStart(m_caretOffset), m_caretOffset);
    int caretX = column * GFX_EDIT_CHAR_ADVANCE;
    int caretY = line * GFX_EDIT_LINE_HEIGHT;

    if (caretX < m_scrollX) {
        m_scrollX = caretX;
    } else if (caretX > m_scrollX + visibleWidth - 1) {
        m_scrollX = std::max(0, caretX - visibleWidth + 1);
    }

    if (!IsMultiline()) {
        m_scrollY = 0;
        return;
    }

    if (caretY < m_scrollY) {
        m_scrollY = caretY;
    } else if (caretY + GFX_EDIT_LINE_HEIGHT > m_scrollY + visibleHeight) {
        m_scrollY = std::max(0, caretY + GFX_EDIT_LINE_HEIGHT - visibleHeight);
    }
}

GFX_INLINE void GfxEdit::NormalizeState() {
    std::string text = GetText();
    m_caretOffset = ClampUtf8Offset(text, m_caretOffset);
    m_selectionAnchor = ClampUtf8Offset(text, m_selectionAnchor);
    m_scrollX = std::max(0, m_scrollX);
    m_scrollY = std::max(0, m_scrollY);
}

GFX_INLINE std::string GfxEdit::FilterInputText(const std::string& input) const {
    std::string output;

    for (size_t offset = 0; offset < input.size();) {
        char ch = input[offset];
        if (ch == '\r') {
            if (IsMultiline()) {
                output.push_back('\n');
            }
            if (offset + 1 < input.size() && input[offset + 1] == '\n') {
                offset += 2;
            } else {
                ++offset;
            }
            continue;
        }

        if (ch == '\n') {
            if (IsMultiline()) {
                output.push_back('\n');
            }
            ++offset;
            continue;
        }

        size_t nextOffset = offset;
        uint32_t codepoint = DecodeUtf8At(input, offset, nextOffset);
        if (codepoint >= 32 && codepoint != 127) {
            output.append(input, offset, nextOffset - offset);
        }
        offset = nextOffset;
    }

    return output;
}

GFX_INLINE size_t GfxEdit::HitTest(int x, int y) const {
    std::string text = GetText();
    int column = std::max(0, (x + m_scrollX - GFX_EDIT_PADDING_X + GFX_EDIT_CHAR_ADVANCE / 2) / GFX_EDIT_CHAR_ADVANCE);

    if (!IsMultiline()) {
        return GetOffsetFromColumn(0, column);
    }

    int line = std::max(0, (y + m_scrollY - GFX_EDIT_PADDING_Y) / GFX_EDIT_LINE_HEIGHT);
    line = std::min(line, std::max(0, GetLineCount() - 1));
    return GetOffsetFromColumn(GetLineStartByIndex(line), column);
}

GFX_INLINE size_t GfxEdit::GetLineStart(size_t offset) const {
    if (!IsMultiline()) {
        return 0;
    }

    std::string text = GetText();
    offset = std::min(offset, text.size());
    size_t searchFrom = offset == 0 ? 0 : offset - 1;
    size_t newline = text.rfind('\n', searchFrom);
    return newline == std::string::npos ? 0 : newline + 1;
}

GFX_INLINE size_t GfxEdit::GetLineEnd(size_t lineStart) const {
    std::string text = GetText();
    size_t newline = IsMultiline() ? text.find('\n', lineStart) : std::string::npos;
    return newline == std::string::npos ? text.size() : newline;
}

GFX_INLINE size_t GfxEdit::GetLineStartByIndex(int targetLine) const {
    std::string text = GetText();
    if (!IsMultiline() || targetLine <= 0) {
        return 0;
    }

    int line = 0;
    for (size_t offset = 0; offset < text.size(); ++offset) {
        if (text[offset] == '\n') {
            ++line;
            if (line == targetLine) {
                return offset + 1;
            }
        }
    }

    return text.size();
}

GFX_INLINE int GfxEdit::GetLineIndex(size_t offset) const {
    if (!IsMultiline()) {
        return 0;
    }

    std::string text = GetText();
    offset = std::min(offset, text.size());
    int line = 0;
    for (size_t i = 0; i < offset; ++i) {
        if (text[i] == '\n') {
            ++line;
        }
    }
    return line;
}

GFX_INLINE int GfxEdit::GetLineCount() const {
    if (!IsMultiline()) {
        return 1;
    }

    std::string text = GetText();
    return 1 + static_cast<int>(std::count(text.begin(), text.end(), '\n'));
}

GFX_INLINE int GfxEdit::GetColumn(size_t lineStart, size_t offset) const {
    std::string text = GetText();
    offset = std::min(offset, text.size());
    int column = 0;
    for (size_t i = lineStart; i < offset;) {
        i = NextUtf8Offset(text, i);
        ++column;
    }
    return column;
}

GFX_INLINE size_t GfxEdit::GetOffsetFromColumn(size_t lineStart, int column) const {
    std::string text = GetText();
    size_t lineEnd = GetLineEnd(lineStart);
    size_t offset = std::min(lineStart, text.size());
    for (int i = 0; i < column && offset < lineEnd; ++i) {
        offset = NextUtf8Offset(text, offset);
    }
    return offset;
}

GFX_INLINE size_t GfxEdit::GetLineMoveOffset(int lineDelta) const {
    int currentLine = GetLineIndex(m_caretOffset);
    int targetLine = std::clamp(currentLine + lineDelta, 0, GetLineCount() - 1);
    int column = GetColumn(GetLineStart(m_caretOffset), m_caretOffset);
    return GetOffsetFromColumn(GetLineStartByIndex(targetLine), column);
}

GFX_INLINE size_t GfxEdit::NextUtf8Offset(const std::string& text, size_t offset) {
    if (offset >= text.size()) {
        return text.size();
    }

    size_t nextOffset = offset;
    DecodeUtf8At(text, offset, nextOffset);
    return std::max(offset + 1, nextOffset);
}

GFX_INLINE size_t GfxEdit::PreviousUtf8Offset(const std::string& text, size_t offset) {
    if (offset == 0 || text.empty()) {
        return 0;
    }

    offset = std::min(offset, text.size());
    --offset;
    while (offset > 0 && IsUtf8Continuation(static_cast<unsigned char>(text[offset]))) {
        --offset;
    }
    return offset;
}

GFX_INLINE size_t GfxEdit::ClampUtf8Offset(const std::string& text, size_t offset) {
    offset = std::min(offset, text.size());
    while (offset > 0 && offset < text.size() && IsUtf8Continuation(static_cast<unsigned char>(text[offset]))) {
        --offset;
    }
    return offset;
}

GFX_INLINE uint32_t GfxEdit::DecodeUtf8At(const std::string& text, size_t offset, size_t& nextOffset) {
    if (offset >= text.size()) {
        nextOffset = text.size();
        return 0;
    }

    unsigned char first = static_cast<unsigned char>(text[offset]);
    if (first < 0x80) {
        nextOffset = offset + 1;
        return first;
    }

    int length = 0;
    uint32_t codepoint = 0;
    if ((first & 0xE0) == 0xC0) {
        length = 2;
        codepoint = first & 0x1F;
    } else if ((first & 0xF0) == 0xE0) {
        length = 3;
        codepoint = first & 0x0F;
    } else if ((first & 0xF8) == 0xF0) {
        length = 4;
        codepoint = first & 0x07;
    } else {
        nextOffset = offset + 1;
        return 0xFFFD;
    }

    if (offset + static_cast<size_t>(length) > text.size()) {
        nextOffset = offset + 1;
        return 0xFFFD;
    }

    for (int i = 1; i < length; ++i) {
        unsigned char ch = static_cast<unsigned char>(text[offset + i]);
        if (!IsUtf8Continuation(ch)) {
            nextOffset = offset + 1;
            return 0xFFFD;
        }
        codepoint = (codepoint << 6) | (ch & 0x3F);
    }

    nextOffset = offset + static_cast<size_t>(length);
    return codepoint;
}

GFX_INLINE bool GfxEdit::IsUtf8Continuation(unsigned char ch) {
    return (ch & 0xC0) == 0x80;
}

GFX_INLINE std::string GfxEdit::DisplayGlyph(uint32_t codepoint) {
    if (codepoint >= ' ' && codepoint <= '~') {
        return std::string(1, static_cast<char>(codepoint));
    }

    return "?";
}

} // namespace widgets
} // namespace ui
} // namespace gfx

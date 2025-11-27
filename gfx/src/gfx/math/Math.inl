namespace gfx {
namespace math {

template<typename T>
GFX_INLINE void Vec2<T>::Translate(const Vec2<T>& other) {
    x += other.x;
    y += other.y;
}

template<typename T>
GFX_INLINE void Vec2<T>::Translate(T xOffset, T yOffset) {
    x += xOffset;
    y += yOffset;
}

template<typename T>
GFX_INLINE Rect Size<T>::ToRect() const {
    Rect rc{};
    rc.x2 = width;
    rc.y2 = height;
    return rc;
}

GFX_INLINE Rect Rect::FromPosSize(int x, int y, int width, int height) {
    Rect rc;
    rc.x1 = x;
    rc.y1 = y;
    rc.x2 = x + width;
    rc.y2 = y + height;

    return rc;
}

GFX_INLINE void Rect::Inflate(int x, int y) {
    x1 -= x;
    y1 -= y;
    x2 += x;
    y2 += y;
}

GFX_INLINE void Rect::Translate(const Vec2<int>& vec2) {
    x1 += vec2.x;
    y1 += vec2.y;
    x2 += vec2.x;
    y2 += vec2.y;
}

GFX_INLINE void Rect::Translate(int x, int y) {
    x1 += x;
    y1 += y;
    x2 += x;
    y2 += y;
}

GFX_INLINE int Rect::Width() const {
    return x2 - x1;
}

GFX_INLINE int Rect::Height() const {
    return y2 - y1;
}

GFX_INLINE SizeI Rect::Size() const {
    return SizeI{x2 - x1, y2 - y1};
}

GFX_INLINE bool Rect::IsPointIn(int x, int y) const {
    return (x >= x1) && (x <= x2) && (y >= y1) && (y <= y2);
}

GFX_INLINE bool Rect::IsPointIn(Point pt) const {
    return IsPointIn(pt.x, pt.y);
}

} // namespace math
} // namespace gfx

#pragma once

namespace gfx {
namespace math {

struct Rect;

template<typename T>
struct Vec2 {
    T x;
    T y;
    void Translate(const Vec2<T>& other);
    void Translate(T xOffset, T yOffset);

    Vec2 operator-() {
        return Vec2{-x, -y};
    }
};

template<typename T = int>
struct Size : public Vec2<T> {
    T& width;
    T& height;

    Size()
        : width(this->x)
        , height(this->y) {}
    Size(T w, T h)
        : Vec2<T>{w, h}
        , width(this->x)
        , height(this->y) {}
    Size(const Size& other)
        : Vec2<T>(other)
        , width(this->x)
        , height(this->y) {}
    Size(Size&& other) noexcept
        : Vec2<T>(std::move(other))
        , width(this->x)
        , height(this->y) {}
    Size& operator=(const Size& other) {
        Vec2<T>::operator=(other); // copy x,y
        width = this->x;
        height = this->y;
        return *this;
    }

    Size& operator=(Size&& other) noexcept {
        Vec2<T>::operator=(std::move(other));
        width = this->x;
        height = this->y;
        return *this;
    }

    [[nodiscard]] Rect ToRect() const;
};

using SizeF = Size<float>;
using SizeI = Size<int>;

using Point = Vec2<int>;

struct Rect {
    static Rect FromPosSize(int x, int y, int width, int height);

    void Inflate(int x, int y);
    void Translate(const Vec2<int>& vec2);
    void Translate(int x, int y);

    [[nodiscard]] int Width() const;
    [[nodiscard]] int Height() const;
    [[nodiscard]] SizeI Size() const;
    [[nodiscard]] bool IsPointIn(int x, int y) const;
    [[nodiscard]] bool IsPointIn(Point pt) const;
    [[nodiscard]] Point TopLeft() const {
        return Point{x1, y1};
    }
    [[nodiscard]] Point TopRight() const {
        return Point{x2, y1};
    }
    [[nodiscard]] Point BottomRight() const {
        return Point{x2, y2};
    }
    [[nodiscard]] Point BottomLeft() const {
        return Point{x1, y2};
    }

    int x1;
    int y1;
    int x2;
    int y2;
};

} // namespace math
} // namespace gfx

#include <gfx/math/Math.inl>

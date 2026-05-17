#pragma once

#include <gfx/math/Math.hpp> // Using Size, Rect

namespace gfx {

class Bitmap {
    using SizeT = math::SizeI;

    template<typename T>
    using base_type_t = std::remove_cv_t<std::remove_reference_t<T>>;

    using WidthT = base_type_t<decltype(SizeT::width)>;
    using HeightT = base_type_t<decltype(SizeT::height)>;

    static_assert(std::is_arithmetic<WidthT>::value, "WidthT bust be a numeric type");
    static_assert(std::is_arithmetic<HeightT>::value, "HeightT bust be a numeric type");

    friend class GraphicsContext;

#ifdef _WIN32
    friend void DrawBitmapOnDC(HDC hdc, const Bitmap& bitmap);
#endif

public:
    enum Depth {
        Bpp32,
        Bpp1
    };

    static Bitmap FromRawData(const uint8_t* data, int width, int height, Depth depth = Depth::Bpp32);

public:
    Bitmap(Bitmap&&) = default;
    Bitmap& operator=(Bitmap&&) = default;

    Bitmap(int width, int height, Depth depth = Depth::Bpp32);
    ~Bitmap() = default;

    WidthT Width() const;
    HeightT Height() const;
    SizeT GetSize() const;
    Depth GetDepth() const;
    size_t RowStride() const;
    uint8_t* Data() const;

    // Public uint32 color values use 0xRRGGBBAA; Bpp32 storage stays BGRA for Win32 DIBs.
    uint32_t GetPixel(int x, int y) const;
    void SetPixel(int x, int y, uint32_t color);
    void SetPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255);
    void PaintPixel(int x, int y, uint32_t color);
    void PaintPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a);

private:
    bool InBounds(int x, int y) const noexcept;
    uint8_t* RowPtr(int y) noexcept;
    const uint8_t* RowPtr(int y) const noexcept;
    void SetPixel1bpp(int x, int y, uint8_t bit) noexcept;
    uint8_t GetPixel1bpp(int x, int y) const noexcept;

    size_t m_rowStride{0};
    size_t m_bytesPerPixel{0};
    std::unique_ptr<uint8_t[]> m_pixbuf;
    SizeT m_size{};
    Depth m_depth{Depth::Bpp32};
};

} // namespace gfx

#include <gfx/Bitmap.inl>

#pragma once

namespace gfx {

GFX_INLINE Bitmap Bitmap::FromRawData(const uint8_t* data, int width, int height, Depth depth) {
    Bitmap bm(width, height, depth);
    bm.m_depth = depth;
    bm.m_size.width = width;
    bm.m_size.height = height;

    switch (depth) {
    case Depth::Bpp1:
        bm.m_bytesPerPixel = 0;
        bm.m_rowStride = static_cast<size_t>((bm.m_size.width + 7) / 8); // упакованные биты
        break;
    case Depth::Bpp32:
        bm.m_bytesPerPixel = 4;
        bm.m_rowStride = static_cast<size_t>(bm.m_size.width) * bm.m_bytesPerPixel;
    }

    const size_t pixelCount = static_cast<size_t>(bm.m_size.width) * static_cast<size_t>(bm.m_size.height);
    const size_t bufferSize = bm.m_rowStride * static_cast<size_t>(bm.m_size.height);

    bm.m_pixbuf = std::make_unique<uint8_t[]>(bufferSize);
    std::memcpy(bm.m_pixbuf.get(), data, bufferSize);

    if (depth == Depth::Bpp1) {
        // 1bpp: bytes are already packed, copy as-is
        std::memcpy(bm.m_pixbuf.get(), data, bufferSize);
    } else {
        // 32bpp: input is A,R,G,B per pixel (0xAARRGGBB as you stated).
        // Convert to R,G,B,A (0xRRGGBBAA) per pixel: dst = [src1, src2, src3, src0]
        const uint8_t* src = data;
        uint8_t* dst = bm.m_pixbuf.get();

        for (int y = 0; y < height; ++y) {
            const uint8_t* srcRow = src + static_cast<size_t>(y) * static_cast<size_t>(width) * 4u;
            uint8_t* dstRow = dst + static_cast<size_t>(y) * bm.m_rowStride;

            for (int x = 0; x < width; ++x) {
                const size_t s = static_cast<size_t>(x) * 4u;
                const uint8_t a = srcRow[s + 0];
                const uint8_t r = srcRow[s + 1];
                const uint8_t g = srcRow[s + 2];
                const uint8_t b = srcRow[s + 3];

                const size_t d = static_cast<size_t>(x) * 4u;
                dstRow[d + 0] = b;
                dstRow[d + 1] = g;
                dstRow[d + 2] = r;
                dstRow[d + 3] = a;
            }
        }
    }

    return bm;
}

GFX_INLINE Bitmap::Bitmap(int width, int height, Depth depth) {
    m_depth = depth;
    m_size = {width, height};

    switch (depth) {
    case Depth::Bpp1:
        m_bytesPerPixel = 0;
        m_rowStride = static_cast<size_t>((m_size.width + 7) / 8); // упакованные биты
        break;
    case Depth::Bpp32:
        m_bytesPerPixel = 4;
        m_rowStride = static_cast<size_t>(m_size.width) * m_bytesPerPixel;
    }

    const size_t pixelCount = static_cast<size_t>(m_size.width) * static_cast<size_t>(m_size.height);
    const size_t bufferSize = m_rowStride * static_cast<size_t>(m_size.height);

    m_pixbuf = std::make_unique<uint8_t[]>(bufferSize);
    std::memset(m_pixbuf.get(), 0, bufferSize);
}

GFX_INLINE Bitmap::WidthT Bitmap::Width() const {
    return m_size.width;
}

GFX_INLINE Bitmap::HeightT Bitmap::Height() const {
    return m_size.height;
}

GFX_INLINE Bitmap::SizeT Bitmap::GetSize() const {
    return m_size;
}

GFX_INLINE Bitmap::Depth Bitmap::GetDepth() const {
    return m_depth;
}

GFX_INLINE size_t Bitmap::RowStride() const {
    return m_rowStride;
}

GFX_INLINE uint8_t* Bitmap::Data() const {
    return m_pixbuf.get();
}

GFX_INLINE uint32_t Bitmap::GetPixel(int x, int y) const {
    if (!InBounds(x, y)) {
        return 0;
    }

    switch (m_depth) {
    case Depth::Bpp1: {
        size_t rowIndex = static_cast<size_t>(y) * m_rowStride;
        size_t byteIndex = rowIndex + static_cast<size_t>(x / 8);
        uint8_t mask = static_cast<uint8_t>(0x80u >> (x % 8));
        bool bitSet = (m_pixbuf[byteIndex] & mask) != 0;
        return bitSet ? 0xFFFFFFFF : 0x00000000; // white = 1, black = 0
    }

    case Depth::Bpp32: {
        const uint8_t* row = RowPtr(y);
        size_t idx = static_cast<size_t>(x) * 4;
        uint8_t b = row[idx + 0]; // B
        uint8_t g = row[idx + 1]; // G
        uint8_t r = row[idx + 2]; // R
        uint8_t a = row[idx + 3]; // A
        return (a << 24) | (r << 16) | (g << 8) | b;
    }
    }
}

GFX_INLINE void Bitmap::SetPixel(int x, int y, uint32_t color) {
    SetPixel(x, y, color >> 24, color >> 16 & 0xFF, color >> 8 & 0xFF, color & 0xFF);
}

GFX_INLINE void Bitmap::SetPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (!InBounds(x, y))
        return;
    switch (m_depth) {
    case Depth::Bpp1: {
        // Для 1bpp решаем: 0 = черный, 1 = белый. Преобразуем цвет в бинарный.
        // Простая пороговая: если яркость > 128 => 1
        uint8_t luminance = static_cast<uint8_t>(
            (static_cast<int>(r) * 299 + static_cast<int>(g) * 587 + static_cast<int>(b) * 114) / 1000);
        SetPixel1bpp(x, y, luminance > 128 ? 1u : 0u);
        break;
    }

    case Depth::Bpp32: {
        uint8_t* row = RowPtr(y);
        size_t idx = static_cast<size_t>(x) * 4;
        row[idx + 0] = b; // B
        row[idx + 1] = g; // G
        row[idx + 2] = r; // R
        row[idx + 3] = a; // A
        break;
    }
    }
}

GFX_INLINE void Bitmap::PaintPixel(int x, int y, uint32_t color) {
    SetPixel(x, y, color >> 24, color >> 16 & 0xFF, color >> 8 & 0xFF, color & 0xFF);
}

GFX_INLINE void Bitmap::PaintPixel(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (!InBounds(x, y))
        return;

    switch (m_depth) {
    case Depth::Bpp1: {
        // Treat dst as black (0) or white (255). Blend src over that, then threshold.
        uint8_t* row = RowPtr(y);
        size_t byteIndex = static_cast<size_t>(x) / 8;
        uint8_t bitMask = static_cast<uint8_t>(0x80 >> (x & 7));
        uint8_t dstBit = (row[byteIndex] & bitMask) ? 1u : 0u;
        uint8_t dstVal = dstBit ? 255u : 0u;

        if (a == 0)
            return;     // nothing to do
        if (a == 255) { // full overwrite
            SetPixel1bpp(x, y,
                (static_cast<int>(
                     (static_cast<int>(r) * 299 + static_cast<int>(g) * 587 + static_cast<int>(b) * 114) / 1000) > 128)
                    ? 1u
                    : 0u);
            return;
        }

        // Blend each channel (integer, with rounding)
        uint32_t invA = 255u - static_cast<uint32_t>(a);
        uint8_t outR =
            static_cast<uint8_t>((static_cast<uint32_t>(r) * a + static_cast<uint32_t>(dstVal) * invA + 127u) / 255u);
        uint8_t outG =
            static_cast<uint8_t>((static_cast<uint32_t>(g) * a + static_cast<uint32_t>(dstVal) * invA + 127u) / 255u);
        uint8_t outB =
            static_cast<uint8_t>((static_cast<uint32_t>(b) * a + static_cast<uint32_t>(dstVal) * invA + 127u) / 255u);

        // Compute luminance and threshold
        uint8_t luminance = static_cast<uint8_t>(
            (static_cast<int>(outR) * 299 + static_cast<int>(outG) * 587 + static_cast<int>(outB) * 114) / 1000);
        SetPixel1bpp(x, y, luminance > 128 ? 1u : 0u);
        break;
    }

    case Depth::Bpp32: {
        uint8_t* row = RowPtr(y);
        size_t idx = static_cast<size_t>(x) * 4u;

        uint8_t dstB = row[idx + 0];
        uint8_t dstG = row[idx + 1];
        uint8_t dstR = row[idx + 2];
        uint8_t dstA = row[idx + 3];

        if (a == 0) {
            return; // nothing to do
        } else if (a == 255) {
            // overwrite
            row[idx + 0] = b;
            row[idx + 1] = g;
            row[idx + 2] = r;
            row[idx + 3] = a;
            return;
        }

        // integer blend: out = (src * srcA + dst * (255-srcA)) / 255, with rounding
        const uint32_t srcA = static_cast<uint32_t>(a);
        const uint32_t invA = 255u - srcA;

        uint8_t outR =
            static_cast<uint8_t>((static_cast<uint32_t>(r) * srcA + static_cast<uint32_t>(dstR) * invA + 127u) / 255u);
        uint8_t outG =
            static_cast<uint8_t>((static_cast<uint32_t>(g) * srcA + static_cast<uint32_t>(dstG) * invA + 127u) / 255u);
        uint8_t outB =
            static_cast<uint8_t>((static_cast<uint32_t>(b) * srcA + static_cast<uint32_t>(dstB) * invA + 127u) / 255u);

        // Compose resulting alpha (straight alpha)
        uint8_t outA = static_cast<uint8_t>(srcA + (static_cast<uint32_t>(dstA) * invA + 127u) / 255u);

        row[idx + 0] = outB;
        row[idx + 1] = outG;
        row[idx + 2] = outR;
        row[idx + 3] = outA;
        break;
    }
    }
}

GFX_INLINE bool Bitmap::InBounds(int x, int y) const noexcept {
    return x >= 0 && x < m_size.width && y >= 0 && y < m_size.height;
}

// Возвращает указатель на начало строки y
GFX_INLINE uint8_t* Bitmap::RowPtr(int y) noexcept {
    return m_pixbuf.get() + static_cast<size_t>(y) * m_rowStride;
}

GFX_INLINE const uint8_t* Bitmap::RowPtr(int y) const noexcept {
    return m_pixbuf.get() + static_cast<size_t>(y) * m_rowStride;
}

// Установить/прочитать бит в 1bpp формате (MSB first: 0x80 = x=0)
GFX_INLINE void Bitmap::SetPixel1bpp(int x, int y, uint8_t bit) noexcept {
    size_t rowIndex = static_cast<size_t>(y) * m_rowStride;
    size_t byteIndex = rowIndex + static_cast<size_t>(x / 8);
    uint8_t mask = static_cast<uint8_t>(0x80u >> (x % 8));
    if (bit)
        m_pixbuf[byteIndex] |= mask;
    else
        m_pixbuf[byteIndex] &= static_cast<uint8_t>(~mask);
}

GFX_INLINE uint8_t Bitmap::GetPixel1bpp(int x, int y) const noexcept {
    size_t rowIndex = static_cast<size_t>(y) * m_rowStride;
    size_t byteIndex = rowIndex + static_cast<size_t>(x / 8);
    uint8_t mask = static_cast<uint8_t>(0x80u >> (x % 8));
    return (m_pixbuf[byteIndex] & mask) ? 1u : 0u;
}

} // namespace gfx

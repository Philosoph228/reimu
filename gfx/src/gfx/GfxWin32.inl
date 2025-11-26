#pragma once

#include <gfx/Bitmap.hpp>

namespace gfx {

GFX_INLINE void DrawBitmapOnDC(HDC hdc, const Bitmap& bitmap) {
    const int width = bitmap.Width();
    const int height = bitmap.Height();
    if (width <= 0 || height <= 0)
        return;

    int bitsPerPixel = 32;
    switch (bitmap.GetDepth()) {
    case Bitmap::Depth::Bpp1:
        bitsPerPixel = 1;
        break;
    case Bitmap::Depth::Bpp32:
        bitsPerPixel = 32;
        break;
    }

    // DIB строка выравнивается на 4 байта: вычисляем фактический размер строки в
    // байтах
    const size_t dibRowSize =
        static_cast<size_t>((static_cast<size_t>(bitsPerPixel) * static_cast<size_t>(width) + 31u) / 32u) * 4u;
    const size_t dibSize = dibRowSize * static_cast<size_t>(height);

    // Формируем BITMAPINFO с нужным числом цветовых записей (палитра)
    int paletteEntries = 0;
    if (bitsPerPixel == 1)
        paletteEntries = 2;
    if (bitsPerPixel == 8)
        paletteEntries = 256;

    const size_t bmiSize = sizeof(BITMAPINFOHEADER) + static_cast<size_t>(paletteEntries) * sizeof(RGBQUAD);
    std::vector<uint8_t> bmiBuf(bmiSize);
    std::memset(bmiBuf.data(), 0, bmiSize);
    BITMAPINFO* pBmi = reinterpret_cast<BITMAPINFO*>(bmiBuf.data());

    pBmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    pBmi->bmiHeader.biWidth = width;
    pBmi->bmiHeader.biHeight = -static_cast<LONG>(height); // top-down
    pBmi->bmiHeader.biPlanes = 1;
    pBmi->bmiHeader.biBitCount = static_cast<WORD>(bitsPerPixel);
    pBmi->bmiHeader.biCompression = BI_RGB;
    pBmi->bmiHeader.biSizeImage = static_cast<DWORD>(dibSize);
    if (paletteEntries > 0) {
        pBmi->bmiHeader.biClrUsed = paletteEntries;
        pBmi->bmiHeader.biClrImportant = paletteEntries;
    }

    // Заполним палитру (если нужна)
    if (bitsPerPixel == 1) {
        // 0 = черный, 1 = белый (RGBQUAD: B,G,R,Reserved)
        pBmi->bmiColors[0].rgbBlue = 0;
        pBmi->bmiColors[0].rgbGreen = 0;
        pBmi->bmiColors[0].rgbRed = 0;
        pBmi->bmiColors[0].rgbReserved = 0;

        pBmi->bmiColors[1].rgbBlue = 255;
        pBmi->bmiColors[1].rgbGreen = 255;
        pBmi->bmiColors[1].rgbRed = 255;
        pBmi->bmiColors[1].rgbReserved = 0;
    } else if (bitsPerPixel == 8) {
        // grayscale palette
        for (int i = 0; i < 256; ++i) {
            pBmi->bmiColors[i].rgbBlue = static_cast<BYTE>(i);
            pBmi->bmiColors[i].rgbGreen = static_cast<BYTE>(i);
            pBmi->bmiColors[i].rgbRed = static_cast<BYTE>(i);
            pBmi->bmiColors[i].rgbReserved = 0;
        }
    }

    // Подготовим буфер DIB (с нужным padding-ом). Если bitmap.RowStride()
    // совпадает с dibRowSize — можно использовать напрямую
    const uint8_t* srcData = bitmap.Data();
    size_t srcRowStride = bitmap.RowStride();

    std::vector<uint8_t> dibBuffer;
    const uint8_t* bitsPtr = nullptr;

    if (srcRowStride == dibRowSize) {
        // Можно напрямую использовать внутренний буфер (no copy)
        bitsPtr = srcData;
    } else {
        // Нужно скопировать строки и добавить padding до dibRowSize.
        dibBuffer.resize(dibSize);
        std::memset(dibBuffer.data(), 0, dibSize);

        // bitmap.Data() предполагается top-down (строка 0 — верхняя). Если у тебя
        // bottom-up, нужно инвертировать порядок копирования.
        const size_t copyRowBytes = std::min(srcRowStride, dibRowSize);
        for (int y = 0; y < height; ++y) {
            const uint8_t* srcRow = srcData + static_cast<size_t>(y) * srcRowStride;
            uint8_t* dstRow = dibBuffer.data() + static_cast<size_t>(y) * dibRowSize;
            std::memcpy(dstRow, srcRow, copyRowBytes);
            // остальное уже заполнено нулями
        }
        bitsPtr = dibBuffer.data();
    }

    // Вызов SetDIBitsToDevice: передаём количество линий = height
    // Убедимся, что pBmi валиден (мы выделили нужный размер)
    ::SetDIBitsToDevice(hdc, 0, 0,  // xDest, yDest
        static_cast<DWORD>(width),  // dwWidth
        static_cast<DWORD>(height), // dwHeight
        0, 0,                       // XSrc, YSrc
        0,                          // uStartScan
        static_cast<UINT>(height),  // cScanLines
        bitsPtr,                    // lpvBits
        pBmi,                       // lpbmi
        DIB_RGB_COLORS);
}

} // namespace gfx

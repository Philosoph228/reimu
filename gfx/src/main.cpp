#include "precomp.hpp"

#include "MyGfxApp/MyGfxApp.hpp"
#include "win32/Window.h"
#include "win32glue.hpp"

void ConvertBMPToRaw(const fs::path& path, const fs::path& outPath = "output.raw") {
    HBITMAP hbm =
        static_cast<HBITMAP>(::LoadImageW(nullptr, path.wstring().c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE));
    if (!hbm) {
        return;
    }

    BITMAP bm{};
    if (!::GetObject(hbm, sizeof(BITMAP), &bm)) {
        ::DeleteObject(hbm);
        return;
    }

    if (bm.bmBitsPixel != 1) {
        ::DeleteObject(hbm);
        return;
    }

    const int width = bm.bmWidth;
    const int height = bm.bmHeight;

    // Подготовим BITMAPINFO с местом для 2 RGBQUAD (2 цвета палитры)
    const size_t bmiSize = sizeof(BITMAPINFOHEADER) + 2 * sizeof(RGBQUAD);
    std::vector<uint8_t> bmiBuf(bmiSize);
    BITMAPINFO* pBmi = reinterpret_cast<BITMAPINFO*>(bmiBuf.data());

    ZeroMemory(pBmi, bmiSize);
    pBmi->bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    pBmi->bmiHeader.biWidth = width;
    pBmi->bmiHeader.biHeight = -height; // top-down
    pBmi->bmiHeader.biPlanes = 1;
    pBmi->bmiHeader.biBitCount = 1;
    pBmi->bmiHeader.biCompression = BI_RGB;
    pBmi->bmiHeader.biClrUsed = 2;
    pBmi->bmiHeader.biClrImportant = 2;

    // Заполним палитру (обычно BMP содержит собственную палитру, но гарантируем здесь)
    // Формат RGBQUAD: {B, G, R, Reserved}
    pBmi->bmiColors[0].rgbBlue = 0;
    pBmi->bmiColors[0].rgbGreen = 0;
    pBmi->bmiColors[0].rgbRed = 0;
    pBmi->bmiColors[0].rgbReserved = 0;

    pBmi->bmiColors[1].rgbBlue = 255;
    pBmi->bmiColors[1].rgbGreen = 255;
    pBmi->bmiColors[1].rgbRed = 255;
    pBmi->bmiColors[1].rgbReserved = 0;

    // Расчёт размера буфера, который вернёт GetDIBits: DIB rows выровнены до 4 байт (DWORD)
    const size_t dibRowSize = ((static_cast<size_t>(width) + 31u) / 32u) * 4u;
    const size_t dibSize = dibRowSize * static_cast<size_t>(height);
    std::vector<uint8_t> dibBuffer(dibSize);

    HDC hdc = ::GetDC(nullptr);
    if (!hdc) {
        ::DeleteObject(hbm);
        return;
    }

    // Получаем DIB в top-down порядке (biHeight отрицательная)
    int lines = ::GetDIBits(hdc, hbm, 0, static_cast<UINT>(height), dibBuffer.data(), pBmi, DIB_RGB_COLORS);
    ::ReleaseDC(nullptr, hdc);

    if (lines == 0) {
        ::DeleteObject(hbm);
        return;
    }

    // Количество "полезных" байт на строку без DWORD-паддинга: упаковано 8 пикселей в байт
    const size_t packedRowBytes = (static_cast<size_t>(width) + 7u) / 8u;

    std::ofstream file(outPath, std::ios::binary);
    if (!file.is_open()) {
        ::DeleteObject(hbm);
        return;
    }

    // dibBuffer сейчас в top->down порядке (из-за bmiHeader.biHeight < 0).
    // В каждой строке первые packedRowBytes байт это упакованные пиксели (остальное — padding).
    for (int y = 0; y < height; ++y) {
        uint8_t* srcRow = dibBuffer.data() + static_cast<size_t>(y) * dibRowSize;
        file.write(reinterpret_cast<char*>(srcRow), static_cast<std::streamsize>(packedRowBytes));
    }

    file.close();
    ::DeleteObject(hbm);
}

void ConvertBMPToRaw32(const fs::path& path, const fs::path& outPath = "output.raw",
    bool outputRGBA = true,       // if false, write BGRA (as Windows provides)
    bool unpremultiply = false) { // attempt to convert premultiplied alpha -> straight alpha
    HBITMAP hbm = static_cast<HBITMAP>(
        ::LoadImageW(nullptr, path.wstring().c_str(), IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE | LR_CREATEDIBSECTION));
    if (!hbm) {
        int dwError = GetLastError();
        (void*)0;
        return;
    }

    BITMAP bm{};
    if (!::GetObject(hbm, sizeof(BITMAP), &bm)) {
        ::DeleteObject(hbm);
        return;
    }

    if (bm.bmBitsPixel != 32) {
        // Not a 32bpp image
        ::DeleteObject(hbm);
        return;
    }

    const int width = bm.bmWidth;
    const int height = bm.bmHeight;

    // Prepare BITMAPINFO (no palette needed for 32bpp)
    BITMAPINFOHEADER bih{};
    bih.biSize = sizeof(BITMAPINFOHEADER);
    bih.biWidth = width;
    bih.biHeight = -height; // top-down
    bih.biPlanes = 1;
    bih.biBitCount = 32;
    bih.biCompression = BI_RGB; // uncompressed BGRA
    bih.biClrUsed = 0;
    bih.biClrImportant = 0;

    // Calculate DIB row size returned by GetDIBits (rows are DWORD-aligned).
    const size_t dibRowSize = static_cast<size_t>(((width * bih.biBitCount + 31) / 32) * 4);
    const size_t dibSize = dibRowSize * static_cast<size_t>(height);
    std::vector<uint8_t> dibBuffer(dibSize);

    BITMAPINFO bmi{};
    bmi.bmiHeader = bih;

    HDC hdc = ::GetDC(nullptr);
    if (!hdc) {
        ::DeleteObject(hbm);
        return;
    }

    int lines = ::GetDIBits(hdc, hbm, 0, static_cast<UINT>(height), dibBuffer.data(), &bmi, DIB_RGB_COLORS);
    ::ReleaseDC(nullptr, hdc);

    if (lines == 0) {
        ::DeleteObject(hbm);
        return;
    }

    std::ofstream file(outPath, std::ios::binary);
    if (!file.is_open()) {
        ::DeleteObject(hbm);
        return;
    }

    // Each pixel in the DIB is 4 bytes: B G R A (Windows order). We'll convert per-pixel to desired order.
    const size_t srcRowBytes = dibRowSize;
    const size_t dstRowBytes = static_cast<size_t>(width) * 4u;
    std::vector<uint8_t> outRow(dstRowBytes);

    for (int y = 0; y < height; ++y) {
        uint8_t* srcRow = dibBuffer.data() + static_cast<size_t>(y) * srcRowBytes;
        // convert pixels in this row
        for (int x = 0; x < width; ++x) {
            const uint8_t b = srcRow[static_cast<size_t>(x) * 4 + 0];
            const uint8_t g = srcRow[static_cast<size_t>(x) * 4 + 1];
            const uint8_t r = srcRow[static_cast<size_t>(x) * 4 + 2];
            const uint8_t a = srcRow[static_cast<size_t>(x) * 4 + 3];

            uint8_t outR = r;
            uint8_t outG = g;
            uint8_t outB = b;
            uint8_t outA = a;

            if (unpremultiply && outA != 0 && outA != 255) {
                // unpremultiply: comp = round( comp_premult * 255 / alpha )
                // use 32-bit math to avoid overflow
                uint32_t ia = static_cast<uint32_t>(outA);
                outR = static_cast<uint8_t>(std::min<uint32_t>(255, (static_cast<uint32_t>(outR) * 255 + ia / 2) / ia));
                outG = static_cast<uint8_t>(std::min<uint32_t>(255, (static_cast<uint32_t>(outG) * 255 + ia / 2) / ia));
                outB = static_cast<uint8_t>(std::min<uint32_t>(255, (static_cast<uint32_t>(outB) * 255 + ia / 2) / ia));
            }

            if (outputRGBA) {
                outRow[static_cast<size_t>(x) * 4 + 0] = outR;
                outRow[static_cast<size_t>(x) * 4 + 1] = outG;
                outRow[static_cast<size_t>(x) * 4 + 2] = outB;
                outRow[static_cast<size_t>(x) * 4 + 3] = outA;
            } else {
                // write BGRA (Windows native)
                outRow[static_cast<size_t>(x) * 4 + 0] = outB;
                outRow[static_cast<size_t>(x) * 4 + 1] = outG;
                outRow[static_cast<size_t>(x) * 4 + 2] = outR;
                outRow[static_cast<size_t>(x) * 4 + 3] = outA;
            }
        }

        file.write(reinterpret_cast<char*>(outRow.data()), static_cast<std::streamsize>(dstRowBytes));
    }

    file.close();
    ::DeleteObject(hbm);
}

int APIENTRY wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    // ConvertBMPToRaw("C:\\Users\\User\\source\\repos\\gfx\\gfx\\btns.bmp",
    // "C:\\Users\\User\\source\\repos\\gfx\\gfx\\btns.raw");
    // ConvertBMPToRaw32("C:\\Users\\User\\source\\repos\\gfx\\gfx\\bar.bmp",
    // "C:\\Users\\User\\source\\repos\\gfx\\gfx\\bar.raw");

    GfxHostWnd gfxHostWnd{};
    gfxHostWnd.Create(nullptr);
    gfxHostWnd.Show(SW_SHOW);

    MSG msg{};
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return static_cast<int>(msg.wParam);
}

#ifndef WINUTILS_H
#define WINUTILS_H

#include <string>
#include <windows.h>

#define DIB_STRIDE(width, bitsPerPixel) ((((width) * (bitsPerPixel) + 31) & ~31) / 8)

#define RECTWIDTH(rc)                   ((rc).right - (rc).left)
#define RECTHEIGHT(rc)                  ((rc).bottom - (rc).top)

static constexpr COLORREF COLORREF_BLACK = RGB(0x00, 0x00, 0x00);
static constexpr COLORREF COLORREF_WHITE = RGB(0xFF, 0xFF, 0xFF);
static constexpr COLORREF COLORREF_GRAY = RGB(0x80, 0x80, 0x80);
static constexpr COLORREF COLORREF_DARKGRAY = RGB(0x40, 0x40, 0x40);
static constexpr COLORREF COLORREF_LIGHTGRAY = RGB(0xC0, 0xC0, 0xC0);

static constexpr COLORREF COLORREF_RED = RGB(0xFF, 0x00, 0x00);
static constexpr COLORREF COLORREF_DARKRED = RGB(0x80, 0x00, 0x00);

static constexpr COLORREF COLORREF_GREEN = RGB(0x00, 0xFF, 0x00);
static constexpr COLORREF COLORREF_DARKGREEN = RGB(0x00, 0x80, 0x00);

static constexpr COLORREF COLORREF_BLUE = RGB(0x00, 0x00, 0xFF);
static constexpr COLORREF COLORREF_DARKBLUE = RGB(0x00, 0x00, 0x80);

static constexpr COLORREF COLORREF_CYAN = RGB(0x00, 0xFF, 0xFF);
static constexpr COLORREF COLORREF_DARKCYAN = RGB(0x00, 0x80, 0x80);

static constexpr COLORREF COLORREF_MAGENTA = RGB(0xFF, 0x00, 0xFF);
static constexpr COLORREF COLORREF_DARKMAGENTA = RGB(0x80, 0x00, 0x80);

static constexpr COLORREF COLORREF_YELLOW = RGB(0xFF, 0xFF, 0x00);
static constexpr COLORREF COLORREF_DARKYELLOW = RGB(0x80, 0x80, 0x00);

static constexpr COLORREF COLORREF_ORANGE = RGB(0xFF, 0xA5, 0x00);
static constexpr COLORREF COLORREF_BROWN = RGB(0xA5, 0x2A, 0x2A);
static constexpr COLORREF COLORREF_BEIGE = RGB(0xF5, 0xF5, 0xDC);
static constexpr COLORREF COLORREF_IVORY = RGB(0xFF, 0xFF, 0xF0);

static constexpr COLORREF COLORREF_APRICOT = RGB(0xFB, 0xCE, 0xB1);      // #FBCEB1
static constexpr COLORREF COLORREF_LIGHTAPRICOT = RGB(0xFD, 0xE6, 0xD8); // #FDE6D8

inline std::string GetLastErrorAsString() {
    DWORD errorMessageID = GetLastError();
    if (errorMessageID == 0)
        return "No error";

    LPSTR messageBuffer = nullptr;
    size_t size =
        FormatMessageA(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr, errorMessageID, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT), (LPSTR)&messageBuffer, 0, nullptr);

    std::string message(messageBuffer, size);
    LocalFree(messageBuffer);
    return message;
}

inline void NormalizeRect(LPRECT prc) {
    int nTemp;
    if (prc->left > prc->right) {
        nTemp = prc->left;
        prc->left = prc->right;
        prc->right = nTemp;
    }

    if (prc->top > prc->bottom) {
        nTemp = prc->top;
        prc->top = prc->bottom;
        prc->bottom = nTemp;
    }
}

#endif // WINUTILS_H

#pragma once

namespace gfx {

class Bitmap;

void DrawBitmapOnDC(HDC hdc, const Bitmap& bitmap);

} // namespace gfx

#include <gfx/GfxWin32.inl>

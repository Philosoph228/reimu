#pragma once

#include <gfx/math/Math.hpp> // Using SizeI

namespace gfx {

class Bitmap;
class GraphicsContext;

class Tilemap {
public:
    Tilemap(Bitmap* pBitmap, math::SizeI tileSize);

    void SetTileSize(int tileWidth, int tileHeight);
    void SetTileSize(math::SizeI newSize);
    math::SizeI GetTileSize() const;
    void DrawTile(const GraphicsContext& gc, int idx, int x, int y, bool stencil) const;

private:
    Bitmap* m_pBitmap{nullptr};
    math::SizeI m_tileSize{0, 0};
};

extern unsigned char g_btnsData[36];
extern unsigned char g_iconsData[4096];

} // namespace gfx

#include <gfx/Tilemap.inl>

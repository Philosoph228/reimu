#pragma once

#include <gfx/Tilemap.hpp> // Using Tilemap

namespace gfx {

class GraphicsContext;

class BitmapFont : public Tilemap {
    friend GraphicsContext;
public:
    using Tilemap::Tilemap;

    void DrawString(const gfx::GraphicsContext& gc, const std::string& str, int x, int y) const;

private:
    math::SizeI GetStringMetrics(const std::string& str) const;
};

extern unsigned char g_fontData[1080];

} // namespace gfx

#include <gfx/BitmapFont.inl>

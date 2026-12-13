#ifndef RENDER_HPP
#define RENDER_HPP

#include <types.hpp>
#include <registry/coreComponents.hpp>

class Render {
    friend class Geometry;
    static DB db[2];
    static uint8_t dbx;
    static uint16_t tilex;
    static uint8_t tpagex;
    static uint16_t timx;

    static Camera* camera;
    static Texture textures[MAX_COUNT_TEXTURES];
    static uint16_t texture_count;

    static void flip();

public:
    static int Initialize();
    static void Present();

    static void SetCamera(Camera* cam) { camera = cam; }
    static void DrawSystemRect(int16_t x, int16_t y, uint16_t w, uint16_t h, uint8_t r, uint8_t g, uint8_t b, bool trans = false, uint8_t abr = 0);

    static uint16_t LoadTexture(const void* data, int32_t x = -1, int32_t y = -1);
    static void ClearTextures() { texture_count = 0; }
};

#endif

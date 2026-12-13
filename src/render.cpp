#include <registry/registry.hpp>
#include <render.hpp>

DB       Render::db[2];
uint8_t  Render::dbx;
uint16_t Render::tilex;
uint8_t  Render::tpagex;
uint16_t Render::timx;
Camera*  Render::camera = nullptr;
Texture  Render::textures[MAX_COUNT_TEXTURES];
uint16_t Render::texture_count = 0;

int Render::Initialize() {
    dbx = 0;

    ResetGraph(0);

    SetDefDispEnv(&db[0].disp, 0, 0, WIDTH, HEIGHT);
    SetDefDrawEnv(&db[0].draw, 0, HEIGHT, WIDTH, HEIGHT);
    SetDefDispEnv(&db[1].disp, 0, HEIGHT, WIDTH, HEIGHT);
    SetDefDrawEnv(&db[1].draw, 0, 0, WIDTH, HEIGHT);

    SetVideoMode(MODE_NTSC);

    for (int i = 0; i < 2; i++) {
        db[i].draw.isbg = 1;
        setRGB0(&db[i].draw, BACKGROUND_R, BACKGROUND_G, BACKGROUND_B);
        ClearOTagR(db[i].ot, LENGTH_OT);
    }

    SetDispMask(1);

    return 0;
}

void Render::Present() {
    flip();

    DrawSync(0);
    VSync(0);

    PutDispEnv(&db[dbx].disp);
    PutDrawEnv(&db[dbx].draw);

    DrawOTag(db[dbx].ot + LENGTH_OT - 1);

    dbx ^= 1;

    ClearOTagR(db[dbx].ot, LENGTH_OT);

    tilex = 0;
    tpagex = 0;
    timx = 0;
}


void Render::DrawSystemRect(int16_t x, int16_t y, uint16_t w, uint16_t h, uint8_t r, uint8_t g, uint8_t b, bool trans, uint8_t abr) {
    if (tilex >= MAX_COUNT_TILES) return;
    POLY_F4* poly = &db[dbx].tiles[tilex++];

    setPolyF4(poly);
    setXY4(poly, x, y, x + w, y, x, y + h, x + w, y + h);
    setRGB0(poly, r, g, b);

    if (trans) {
        setSemiTrans(poly, 1);
        if (tpagex < MAX_COUNT_TPAGES) {
            DR_TPAGE* tpage = &db[dbx].dr_tpages[tpagex++];
            setDrawTPage(tpage, 0, 0, getTPage(0, abr, 0, 0));
            addPrim(&db[dbx].ot[1], poly);
            addPrim(&db[dbx].ot[1], tpage);
            return;
        }
    }

    addPrim(&db[dbx].ot[1], poly);
}

void Render::flip() {
    int32_t cam_x = camera ? camera->Pos2D.x : 0;
    int32_t cam_y = camera ? camera->Pos2D.y : 0;

    uint16_t max_id = Registry::GetHighestID();

    for (uint16_t i = 0; i <= max_id; i++) {
        uint8_t basic = Registry::FlagsTypeBasic[i];
        if ((basic & (ACTIVE | VISIBLE)) != (ACTIVE | VISIBLE)) continue;

        uint8_t geom = Registry::FlagsTypeGeometry[i];
        if (geom == GEOM_NONE || (geom & MESH)) continue;

        Position pos  = Registry::positions[i];
        Size     size = Registry::sizes[i];

        int16_t px = pos.x - cam_x;
        int16_t py = pos.y - cam_y;
        int32_t pz = pos.z;

        if (pz < 0) pz = 0;
        if (pz >= LENGTH_OT) pz = LENGTH_OT - 1;

        Color c = Registry::HasComponent(i, COMP_COLOR) ? Registry::colors[i] : Color{128, 128, 128};
        uint8_t abr = (basic & TRANSPARENT) ? ((basic & ABR_MASK) >> 6) : 0;

        if (geom & PRIMITIVE) {
            if (tilex >= MAX_COUNT_TILES) continue;
            POLY_F4* poly = &db[dbx].tiles[tilex++];

            setPolyF4(poly);
            setXY4(poly,
                px,          py,
                px + size.w, py,
                px,          py + size.h,
                px + size.w, py + size.h
            );
            setRGB0(poly, c.r, c.g, c.b);

            if (basic & TRANSPARENT) {
                setSemiTrans(poly, 1);
                if (tpagex < MAX_COUNT_TPAGES) {
                    DR_TPAGE* tpage = &db[dbx].dr_tpages[tpagex++];
                    uint16_t tval = getTPage(0, abr, 0, 0);
                    setDrawTPage(tpage, 0, 0, tval);

                    addPrim(&db[dbx].ot[pz], poly);
                    addPrim(&db[dbx].ot[pz], tpage);
                    continue;
                }
            }

            addPrim(&db[dbx].ot[pz], poly);

        } else if (geom & SPRITE) {
            if (timx >= MAX_COUNT_SPRITES) continue;
            if (!Registry::HasComponent(i, COMP_TEXTURE)) continue;

            TextureID tid = Registry::textures[i];
            if (tid.id >= MAX_COUNT_TEXTURES) continue;
            Texture* tex = &textures[tid.id];

            POLY_FT4* poly = &db[dbx].tims[timx++];
            setPolyFT4(poly);

            if (basic & TRANSPARENT) setSemiTrans(poly, 1);
            else abr = tex->tpage_mode;

            setRGB0(poly, c.r, c.g, c.b);
            setXY4(poly,
                px,          py,
                px + size.w, py,
                px,          py + size.h,
                px + size.w, py + size.h
            );

            uint16_t u0 = (tid.flip_H >= 0) ? tid.u_offset : (tid.u_offset + tid.size.w);
            uint16_t u1 = (tid.flip_H >= 0) ? (tid.u_offset + tid.size.w) : tid.u_offset;
            uint16_t v0 = (tid.flip_V >= 0) ? tid.v_offset : (tid.v_offset + tid.size.h);
            uint16_t v1 = (tid.flip_V >= 0) ? (tid.v_offset + tid.size.h) : tid.v_offset;

            setUV4(poly, u0, v0, u1, v0, u0, v1, u1, v1);
            setClut(poly, tex->crect.x, tex->crect.y);
            poly->tpage = getTPage(tex->tim_mode & 0x3, abr, tex->prect.x, tex->prect.y);

            addPrim(&db[dbx].ot[pz], poly);
        }
    }
}

uint16_t Render::LoadTexture(const void* data, int32_t x, int32_t y) {
    if (texture_count >= MAX_COUNT_TEXTURES) return 0xFFFF;

    TIM_IMAGE tim;
    GetTimInfo((uint32_t*)data, &tim);

    if (x != -1) tim.prect->x = x;
    if (y != -1) tim.prect->y = y;

    LoadImage(tim.prect, tim.paddr);
    if (tim.mode & 0x8) {
        LoadImage(tim.crect, tim.caddr);
    }
    DrawSync(0); // Ждём завершения DMA-передачи в VRAM

    uint16_t id = texture_count++;
    textures[id].prect = *tim.prect;
    if (tim.mode & 0x8) {
        textures[id].crect = *tim.crect;
    }
    textures[id].tim_mode = tim.mode;
    textures[id].tpage_mode = getTPage(tim.mode & 0x3, 0, tim.prect->x, tim.prect->y);

    return id;
}
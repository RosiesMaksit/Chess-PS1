#include <game.hpp>
#include <render.hpp>
#include <geometry.hpp>
#include <registry/registry.hpp>

uint16_t Geometry::polyx;
uint16_t Geometry::tpolyx;
uint16_t Geometry::polygon_count = 0;
MATRIX   Geometry::cameraMtx;
Camera*  Geometry::camera = nullptr;
Polygon  Geometry::polygons[MAX_POLYGONS];

int Geometry::Initialize() {
    InitGeom();

    gte_SetGeomOffset(WIDTH / 2, HEIGHT / 2);
    gte_SetGeomScreen(LENGTH_OT);

    return 0;
}

void Geometry::SetCamera(Camera* cam) {
    camera = cam;
}

MeshData Geometry::LoadMesh(const Polygon* tris, uint16_t count) {
    if (!tris || count == 0 || (polygon_count + count) > MAX_POLYGONS) {
        return MeshData{0, 0};
    }

    uint16_t start_idx = polygon_count;
    memcpy(&polygons[start_idx], tris, count * sizeof(Polygon));
    polygon_count += count;

    return MeshData{start_idx, count};
}

void Geometry::upd_cam() {
    if (!camera) return;

    VECTOR invPos = {
        -camera->Pos3D.x,
        -camera->Pos3D.y,
        -camera->Pos3D.z
    };

    RotMatrix(&camera->Rot3D.vector, &cameraMtx);

    ApplyMatrixLV(&cameraMtx, &invPos, &invPos);
    TransMatrix(&cameraMtx, &invPos);
}

void Geometry::set_matrix(VECTOR* pos, SVECTOR* rot) {
    MATRIX oMtx, mtx;

    RotMatrix(rot, &oMtx);
    TransMatrix(&oMtx, pos);

    CompMatrixLV(&cameraMtx, &oMtx, &mtx);

    gte_SetRotMatrix(&mtx);
    gte_SetTransMatrix(&mtx);
}

void Geometry::Update() {
    upd_cam();
    polyx = 0;
    tpolyx = 0;

    uint16_t max_id = Registry::GetHighestID();

    for (uint16_t i = 0; i <= max_id; i++) {
        uint8_t basic = Registry::FlagsTypeBasic[i];
        if ((basic & (ACTIVE | VISIBLE)) != (ACTIVE | VISIBLE)) continue;
        if (!Registry::IsGeometryType(i, MESH)) continue;
        if (!Registry::HasComponent(i, COMP_MESH)) continue;

        Position pos = Registry::positions[i];
        Rotation rot = Registry::HasComponent(i, COMP_ROTATION) ? Registry::rotations[i] : Rotation{};
        Color    c   = Registry::HasComponent(i, COMP_COLOR)    ? Registry::colors[i]    : Color{128, 128, 128};

        // Проверяем, есть ли у меша текстура
        bool has_tex = false;
        TextureID tid{};
        Texture* tex = nullptr;
        uint16_t tpage = 0;
        uint16_t clut = 0;

        if (Registry::HasComponent(i, COMP_TEXTURE)) {
            tid = Registry::textures[i];
            if (tid.id < MAX_COUNT_TEXTURES) {
                has_tex = true;
                tex = &Render::textures[tid.id];
                uint8_t abr = (basic & TRANSPARENT) ? ((basic & ABR_MASK) >> 6) : tex->tpage_mode;
                tpage = getTPage(tex->tim_mode & 0x3, abr, tex->prect.x, tex->prect.y);
                clut = getClut(tex->crect.x, tex->crect.y);
            }
        }

        set_matrix(&pos.vector, &rot.vector);

        MeshData mesh = Registry::meshes[i];
        if (mesh.count == 0) continue;

        Polygon* face = &polygons[mesh.start];

        gte_ldv3(&face->points[0], &face->points[1], &face->points[2]);
        gte_rtpt();

        for (uint16_t f = 0; f < mesh.count; f++) {
            Polygon* nface = (f + 1 < mesh.count) ? &polygons[mesh.start + f + 1] : nullptr;

            gte_nclip();
            int p;
            gte_stopz(&p);

            if (p > 0) {
                gte_avsz3();
                int otz;
                gte_stotz(&otz);

                if (otz > 1 && otz < LENGTH_OT) {
                    if (has_tex) {
                        if (tpolyx < MAX_COUNT_POLYGONS) {
                            POLY_FT3* poly = &Render::db[Render::dbx].tex_polys[tpolyx++];
                            setPolyFT3(poly);
                            setRGB0(poly, c.r, c.g, c.b);

                            if (basic & TRANSPARENT) setSemiTrans(poly, 1);

                            poly->tpage = tpage;
                            poly->clut = clut;

                            setUV3(poly,
                                face->u[0] + tid.u_offset, face->v[0] + tid.v_offset,
                                face->u[1] + tid.u_offset, face->v[1] + tid.v_offset,
                                face->u[2] + tid.u_offset, face->v[2] + tid.v_offset
                            );

                            gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
                            addPrim(&Render::db[Render::dbx].ot[otz], poly);
                        }
                    } else {
                        if (polyx < MAX_COUNT_POLYGONS) {
                            POLY_F3* poly = &Render::db[Render::dbx].polys[polyx++];
                            setPolyF3(poly);
                            setRGB0(poly, c.r, c.g, c.b);

                            gte_stsxy3(&poly->x0, &poly->x1, &poly->x2);
                            addPrim(&Render::db[Render::dbx].ot[otz], poly);
                        }
                    }
                }
            }

            if (nface) {
                gte_ldv3(&nface->points[0], &nface->points[1], &nface->points[2]);
                gte_rtpt();
                face = nface;
            }
        }
    }
}

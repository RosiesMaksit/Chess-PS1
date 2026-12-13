#ifndef GEOMETRY_HPP
#define GEOMETRY_HPP

#include <types.hpp>
#include <registry/coreComponents.hpp>

class Geometry {
    static uint16_t polyx;
    static uint16_t tpolyx;
    static uint16_t polygon_count;

    static MATRIX  cameraMtx;
    static Camera* camera;

    static void upd_cam();
    static void set_matrix(VECTOR* pos, SVECTOR* rot);

public:
    static Polygon polygons[MAX_POLYGONS];
    static MeshData LoadMesh(const Polygon* tris, uint16_t count);
    static void ClearMeshes() { polygon_count = 0; };

    static int Initialize();
    static void SetCamera(Camera* cam);
    static void Update();
};

#endif

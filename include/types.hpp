#ifndef TYPES_HPP
#define TYPES_HPP

#include <psxapi.h>
#include <psxgpu.h>
#include <psxgte.h>
#include <psxpad.h>
#include <psxcd.h>
#include <psxspu.h>
#include <psxetc.h>
#include <inline_c.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include "config.hpp"

#define WIDTH 320
#define HEIGHT 240
#define LENGTH_OT 4096

#define SIGN(X) (((X) > 0) - ((X) < 0))
#define ABS(X)  ((X) < 0 ? -(X) : (X))
#define MAX(A, B) ((A) > (B) ? (A) : (B))
#define MIN(A, B) ((A) < (B) ? (A) : (B))

#define SWAP_ENDIAN(x) ( \
	(((uint32_t) (x) & 0x000000ff) << 24) | \
	(((uint32_t) (x) & 0x0000ff00) <<  8) | \
	(((uint32_t) (x) & 0x00ff0000) >>  8) | \
	(((uint32_t) (x) & 0xff000000) >> 24) \
)

typedef struct {
    DISPENV disp;
    DRAWENV draw;
    uint32_t ot[LENGTH_OT];
    POLY_F4  tiles[MAX_COUNT_TILES];
    DR_TPAGE dr_tpages[MAX_COUNT_TPAGES];
    POLY_FT4 tims [MAX_COUNT_SPRITES];
    POLY_F3  polys[MAX_COUNT_POLYGONS];
    POLY_FT3 tex_polys[MAX_COUNT_POLYGONS];
} DB;

typedef struct {
    union {
        VECTOR vector = {0};
        struct { int32_t x; int32_t y; int32_t z; };
    }   Pos2D;
 // SVECTOR Rot2D;

    union {
        VECTOR vector = {0};
        struct { int32_t x; int32_t y; int32_t z; };
    }   Pos3D;
    union {
        SVECTOR vector = {0};
        struct { int16_t x; int16_t y; int16_t z; };
    }   Rot3D;

} Camera;

#define ABR_MASK (3 << 6)
#define SET_ABR(flags, abr_value) (flags = ((flags) & ~ABR_MASK) | (abr_value))
// спс нейронка за эти два макроса

#define FLAG(n) (1ULL << (n))

#endif
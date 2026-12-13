#ifndef CORE_COMPONENTS_HPP
#define CORE_COMPONENTS_HPP

#include <types.hpp>

typedef union {
    VECTOR vector;
    struct { int32_t x; int32_t y; int32_t z; };
} Position;

typedef struct {
    uint16_t w;
    uint16_t h;
} Size;

typedef union {
    SVECTOR vector;
    struct { int16_t x; int16_t y; int16_t z; };
} Rotation;

typedef union {
    CVECTOR vector;
    struct { uint8_t r; uint8_t g; uint8_t b; };
} Color;

typedef struct {
    uint16_t id;       // Номер текстуры / страницы
    uint16_t u_offset; // Сдвиг в атласе
    uint16_t v_offset;
    Size size;         // Размер куска в атласе
    int8_t flip_H;     // 1 нормальный, -1 развёрнутый
    int8_t flip_V;     // 1 нормальный, -1 развёрнутый
} TextureID;

typedef struct {
    uint16_t start; // Начало в общем буфере полигонов
    uint16_t count; // Количество полигонов
} MeshData;

typedef struct {
    SVECTOR points[3];
    uint16_t u[3];
    uint16_t v[3];
} Polygon;

typedef struct {
    Polygon* triangles;
    uint16_t count_triangles;
} Mesh;

typedef struct {
    RECT prect;
    RECT crect;
    uint8_t tpage_mode;
    uint8_t tim_mode;
} Texture;

// --- БАЗОВЫЕ ФЛАГИ СОСТОЯНИЯ ---
enum FLAG_BASIC : uint8_t {
    ACTIVE      = 1 << 0,
    VISIBLE     = 1 << 1,
    TRANSPARENT = 1 << 2,
    LIT         = 1 << 3, // Воспринимает освещение
    
    ABR_0       = 0 << 6, // (00) - 50% + 50%
    ABR_1       = 1 << 6, // (01) - 100% + 100% (Аддитивный)
    ABR_2       = 2 << 6, // (10) - 100% - 100% (Вычитание)
    ABR_3       = 3 << 6  // (11) - 100% + 25%
};

// --- МАСКА НАЛИЧИЯ КОМПОНЕНТОВ ---
enum FLAG_COMPONENTS : uint16_t {
    COMP_NONE     = 0,
    COMP_POSITION = 1 << 0,
    COMP_SIZE     = 1 << 1,
    COMP_ROTATION = 1 << 2,
    COMP_COLOR    = 1 << 3,
    COMP_TEXTURE  = 1 << 4,
    COMP_MESH     = 1 << 5,
    COMP_PARENT   = 1 << 6,
    COMP_THINK    = 1 << 7,
    COMP_ALL      = 0xFFFF
};

// --- ТИП ГЕОМЕТРИИ ДЛЯ РЕНДЕРА ---
enum FLAG_TYPE_GEOMETRY : uint8_t {
    GEOM_NONE = 0,
    PRIMITIVE = 1 << 0, // Квадрат / прямоугольник
    POLYGON   = 1 << 1, // Треугольник
    SPRITE    = 1 << 2, // Текстурированный спрайт
    MESH      = 1 << 3  // 3D-меш
};

#endif

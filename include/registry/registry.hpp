#ifndef REGISTRY_HPP
#define REGISTRY_HPP

#include "coreComponents.hpp"

#define INVALID_ENTITY 0xFFFF

typedef void (*ThinkFunc)(uint16_t id);

class Registry {
    static uint16_t free_ids[MAX_OBJECTS];
    static uint16_t free_count;
    static uint16_t highest_id;

    struct CustomPool {
        uint8_t* base_ptr;
        size_t stride;
    };
    static uint8_t custom_arena[MAX_BUFFER_CUSTOM_COMPONENTS];
    static size_t arena_offset;
    static CustomPool custom_pools[MAX_CUSTOM_COMPONENTS];
    static uint8_t custom_pool_count;

public:
    static Position positions[MAX_OBJECTS];
    static Size sizes[MAX_OBJECTS];
    static Rotation rotations[MAX_OBJECTS];
    static Color colors[MAX_OBJECTS];
    static TextureID textures[MAX_OBJECTS];
    static MeshData meshes[MAX_OBJECTS];

    static uint16_t parents[MAX_OBJECTS];
    static ThinkFunc thinks[MAX_OBJECTS];
    static int32_t regs[MAX_OBJECTS][4];

    static uint8_t FlagsTypeBasic[MAX_OBJECTS];
    static uint8_t FlagsTypeGeometry[MAX_OBJECTS];
    static uint16_t FlagsTypeComponent[MAX_OBJECTS];

    // жизненный цикл
    static void Init();
    static void Clear();
    static uint16_t CreateEntity();
    static void DestroyEntity(uint16_t id);

    static bool IsAlive(uint16_t id) {
        return id < MAX_OBJECTS && (FlagsTypeBasic[id] & ACTIVE) != 0;
    }

    static uint16_t GetHighestID() {
        return highest_id;
    }

    static void UpdateThinks();

    // кастомные пулы
    static int8_t RegisterPool(size_t element_size);
    static void* GetPoolData(int8_t pool_id, uint16_t entity_id);

    // флаги
    static void SetBasicFlag(uint16_t id, uint8_t flag) { FlagsTypeBasic[id] |= flag; }
    static void ClearBasicFlag(uint16_t id, uint8_t flag) { FlagsTypeBasic[id] &= ~flag; }
    static bool HasBasicFlag(uint16_t id, uint8_t flag) { return (FlagsTypeBasic[id] & flag) != 0; }

    static void SetABR(uint16_t id, uint8_t abr_flag) {
        FlagsTypeBasic[id] = (FlagsTypeBasic[id] & ~ABR_MASK) | (abr_flag & ABR_MASK);
    }

    static void SetGeometryType(uint16_t id, uint8_t geom) { FlagsTypeGeometry[id] = geom; }
    static bool IsGeometryType(uint16_t id, uint8_t geom) { return (FlagsTypeGeometry[id] & geom) != 0; }

    static bool HasComponent(uint16_t id, uint16_t comp) { return (FlagsTypeComponent[id] & comp) == comp; }

    // компоненты
    static void SetPosition(uint16_t id, Position pos);
    static void SetPosition(uint16_t id, int32_t x, int32_t y, int32_t z = 0);
    static Position GetPosition(uint16_t id);
    static void RemovePosition(uint16_t id);

    static void SetSize(uint16_t id, Size size);
    static void SetSize(uint16_t id, uint16_t w, uint16_t h);
    static Size GetSize(uint16_t id);
    static void RemoveSize(uint16_t id);

    static void SetRotation(uint16_t id, Rotation rot);
    static void SetRotation(uint16_t id, int16_t x, int16_t y, int16_t z = 0);
    static Rotation GetRotation(uint16_t id);
    static void RemoveRotation(uint16_t id);

    static void SetColor(uint16_t id, Color color);
    static void SetColor(uint16_t id, uint8_t r, uint8_t g, uint8_t b);
    static Color GetColor(uint16_t id);
    static void RemoveColor(uint16_t id);

    static void SetTextureID(uint16_t id, TextureID txrid);
    static void SetTextureID(uint16_t id, uint16_t txid, uint16_t u_offset, uint16_t v_offset, uint16_t w, uint16_t h, int8_t flip_h = 1, int8_t flip_v = 1);
    static TextureID GetTextureID(uint16_t id);
    static void RemoveTextureID(uint16_t id);

    static void SetMeshData(uint16_t id, MeshData mesh);
    static void SetMeshData(uint16_t id, uint16_t start, uint16_t count);
    static MeshData GetMeshData(uint16_t id);
    static void RemoveMeshData(uint16_t id);

    // иерархия, логика и регистры
    static void SetParent(uint16_t id, uint16_t parent_id);
    static uint16_t GetParent(uint16_t id);
    static void RemoveParent(uint16_t id);

    static void SetThink(uint16_t id, ThinkFunc func);
    static void RemoveThink(uint16_t id);

    static void SetReg(uint16_t id, uint8_t index, int32_t value) { regs[id][index & 3] = value; }
    static int32_t GetReg(uint16_t id, uint8_t index) { return regs[id][index & 3]; }
};

#endif

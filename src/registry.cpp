#include <registry/registry.hpp>

uint16_t Registry::free_ids[MAX_OBJECTS];
uint16_t Registry::free_count = 0;
uint16_t Registry::highest_id = 0;

uint8_t Registry::custom_arena[MAX_BUFFER_CUSTOM_COMPONENTS];
size_t Registry::arena_offset = 0;
Registry::CustomPool Registry::custom_pools[MAX_CUSTOM_COMPONENTS];
uint8_t Registry::custom_pool_count = 0;

Position Registry::positions[MAX_OBJECTS];
Size Registry::sizes[MAX_OBJECTS];
Rotation Registry::rotations[MAX_OBJECTS];
Color Registry::colors[MAX_OBJECTS];
TextureID Registry::textures[MAX_OBJECTS];
MeshData Registry::meshes[MAX_OBJECTS];

uint16_t Registry::parents[MAX_OBJECTS];
ThinkFunc Registry::thinks[MAX_OBJECTS];
int32_t Registry::regs[MAX_OBJECTS][4];

uint8_t Registry::FlagsTypeBasic[MAX_OBJECTS];
uint8_t Registry::FlagsTypeGeometry[MAX_OBJECTS];
uint16_t Registry::FlagsTypeComponent[MAX_OBJECTS];

void Registry::Init() {
    arena_offset = 0;
    custom_pool_count = 0;
    memset(custom_arena, 0, sizeof(custom_arena));
    Clear();
}

void Registry::Clear() {
    free_count = 0;
    highest_id = 0;

    memset(FlagsTypeBasic, 0, sizeof(FlagsTypeBasic));
    memset(FlagsTypeGeometry, 0, sizeof(FlagsTypeGeometry));
    memset(FlagsTypeComponent, 0, sizeof(FlagsTypeComponent));
    memset(thinks, 0, sizeof(thinks));
    memset(regs, 0, sizeof(regs));

    for (uint16_t i = 0; i < MAX_OBJECTS; i++) {
        parents[i] = INVALID_ENTITY;
    }
}

uint16_t Registry::CreateEntity() {
    uint16_t id = INVALID_ENTITY;

    if (free_count > 0) {
        id = free_ids[--free_count];
    } else if (highest_id < MAX_OBJECTS) {
        id = highest_id++;
    } else {
        return INVALID_ENTITY;
    }

    FlagsTypeBasic[id] = ACTIVE | VISIBLE;
    FlagsTypeGeometry[id] = GEOM_NONE;
    FlagsTypeComponent[id] = COMP_NONE;
    parents[id] = INVALID_ENTITY;
    thinks[id] = nullptr;
    memset(regs[id], 0, sizeof(regs[id]));

    return id;
}

void Registry::DestroyEntity(uint16_t id) {
    if (!IsAlive(id)) return;

    for (uint16_t i = 0; i < highest_id; i++) {
        if (IsAlive(i) && parents[i] == id) {
            parents[i] = INVALID_ENTITY;
            FlagsTypeComponent[i] &= ~COMP_PARENT;
        }
    }

    FlagsTypeBasic[id] = 0;
    FlagsTypeGeometry[id] = GEOM_NONE;
    FlagsTypeComponent[id] = COMP_NONE;
    parents[id] = INVALID_ENTITY;
    thinks[id] = nullptr;

    free_ids[free_count++] = id;
}

void Registry::UpdateThinks() {
    for (uint16_t i = 0; i < highest_id; i++) {
        if (IsAlive(i) && (FlagsTypeComponent[i] & COMP_THINK) && thinks[i]) {
            thinks[i](i);
        }
    }
}

int8_t Registry::RegisterPool(size_t element_size) {
    if (custom_pool_count >= MAX_CUSTOM_COMPONENTS) return -1;

    size_t aligned_stride = (element_size + 3) & ~3;
    size_t total_bytes = aligned_stride * MAX_OBJECTS;

    if (arena_offset + total_bytes > MAX_BUFFER_CUSTOM_COMPONENTS) return -1;

    int8_t pool_id = custom_pool_count++;
    custom_pools[pool_id].base_ptr = &custom_arena[arena_offset];
    custom_pools[pool_id].stride = aligned_stride;

    arena_offset += total_bytes;
    return pool_id;
}

void* Registry::GetPoolData(int8_t pool_id, uint16_t entity_id) {
    if (pool_id < 0 || pool_id >= custom_pool_count || entity_id >= MAX_OBJECTS) return nullptr;
    return custom_pools[pool_id].base_ptr + (custom_pools[pool_id].stride * entity_id);
}

void Registry::SetPosition(uint16_t id, Position pos) {
    positions[id] = pos;
    FlagsTypeComponent[id] |= COMP_POSITION;
}

void Registry::SetPosition(uint16_t id, int32_t x, int32_t y, int32_t z) {
    positions[id].x = x;
    positions[id].y = y;
    positions[id].z = z;
    FlagsTypeComponent[id] |= COMP_POSITION;
}

Position Registry::GetPosition(uint16_t id) { return positions[id]; }
void Registry::RemovePosition(uint16_t id) { FlagsTypeComponent[id] &= ~COMP_POSITION; }

void Registry::SetSize(uint16_t id, Size size) {
    sizes[id] = size;
    FlagsTypeComponent[id] |= COMP_SIZE;
}

void Registry::SetSize(uint16_t id, uint16_t w, uint16_t h) {
    sizes[id] = {w, h};
    FlagsTypeComponent[id] |= COMP_SIZE;
}

Size Registry::GetSize(uint16_t id) { return sizes[id]; }
void Registry::RemoveSize(uint16_t id) { FlagsTypeComponent[id] &= ~COMP_SIZE; }

void Registry::SetRotation(uint16_t id, Rotation rot) {
    rotations[id] = rot;
    FlagsTypeComponent[id] |= COMP_ROTATION;
}

void Registry::SetRotation(uint16_t id, int16_t x, int16_t y, int16_t z) {
    rotations[id].x = x;
    rotations[id].y = y;
    rotations[id].z = z;
    FlagsTypeComponent[id] |= COMP_ROTATION;
}

Rotation Registry::GetRotation(uint16_t id) { return rotations[id]; }
void Registry::RemoveRotation(uint16_t id) { FlagsTypeComponent[id] &= ~COMP_ROTATION; }

void Registry::SetColor(uint16_t id, Color color) {
    colors[id] = color;
    FlagsTypeComponent[id] |= COMP_COLOR;
}

void Registry::SetColor(uint16_t id, uint8_t r, uint8_t g, uint8_t b) {
    colors[id].r = r;
    colors[id].g = g;
    colors[id].b = b;
    FlagsTypeComponent[id] |= COMP_COLOR;
}

Color Registry::GetColor(uint16_t id) { return colors[id]; }
void Registry::RemoveColor(uint16_t id) { FlagsTypeComponent[id] &= ~COMP_COLOR; }

void Registry::SetTextureID(uint16_t id, TextureID txrid) {
    textures[id] = txrid;
    FlagsTypeComponent[id] |= COMP_TEXTURE;
}

void Registry::SetTextureID(uint16_t id, uint16_t txid, uint16_t u_offset, uint16_t v_offset, uint16_t w, uint16_t h, int8_t flip_h, int8_t flip_v) {
    textures[id] = {txid, u_offset, v_offset, {w, h}, flip_h, flip_v};
    FlagsTypeComponent[id] |= COMP_TEXTURE;
}

TextureID Registry::GetTextureID(uint16_t id) { return textures[id]; }
void Registry::RemoveTextureID(uint16_t id) { FlagsTypeComponent[id] &= ~COMP_TEXTURE; }

void Registry::SetMeshData(uint16_t id, MeshData mesh) {
    meshes[id] = mesh;
    FlagsTypeComponent[id] |= COMP_MESH;
}

void Registry::SetMeshData(uint16_t id, uint16_t start, uint16_t count) {
    meshes[id] = {start, count};
    FlagsTypeComponent[id] |= COMP_MESH;
}

MeshData Registry::GetMeshData(uint16_t id) { return meshes[id]; }
void Registry::RemoveMeshData(uint16_t id) { FlagsTypeComponent[id] &= ~COMP_MESH; }

void Registry::SetParent(uint16_t id, uint16_t parent_id) {
    parents[id] = parent_id;
    FlagsTypeComponent[id] |= COMP_PARENT;
}

uint16_t Registry::GetParent(uint16_t id) { return parents[id]; }

void Registry::RemoveParent(uint16_t id) {
    parents[id] = INVALID_ENTITY;
    FlagsTypeComponent[id] &= ~COMP_PARENT;
}

void Registry::SetThink(uint16_t id, ThinkFunc func) {
    thinks[id] = func;
    FlagsTypeComponent[id] |= COMP_THINK;
}

void Registry::RemoveThink(uint16_t id) {
    thinks[id] = nullptr;
    FlagsTypeComponent[id] &= ~COMP_THINK;
}

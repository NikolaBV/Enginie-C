#pragma once
#include <stdbool.h>
#include "enginie/ecs/components.h"

typedef struct
{
    float left, right, top, bottom;
} Bounds;

typedef struct
{
    int a;
    int b;
    bool trigger;
} CollisionPair;

typedef enum
{
    FLOOR_TILE,
    WALL_TILE

} CollisionTileType;

#define COLLISION_TOLERANCE_DISTANCE_IN_PX 0.001

extern int current_collision_count;
extern CollisionPair collisions[MAX_COLLISIONS];

Bounds collider_bounds(int entity_id);

bool bounds_overlap(Bounds a, Bounds b);
bool was_overlapping(int a, int b);

void update_collision_system(int tile_size, int collider_tile, int map_height, int map_width, uint8_t map[map_height][map_width], Axis axis);
void update_entity_to_tile_collision_system(int tile_size, int collider_tile, int map_height, int map_width, uint8_t map[map_height][map_width], int(get_collision_type_by_texture_tile_type)(uint8_t texture_tile_type), Axis axis);
void collision_begin_frame(void);

void resolve_entity_tile_overlap(int entity_id, Bounds tile_bounds, Axis axis);
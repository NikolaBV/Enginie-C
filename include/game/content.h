#pragma once

#include <SDL3/SDL_render.h>
#include <stdbool.h>

#include "enginie/ecs/components.h"

typedef enum
{
    CLIP_IDLE,
    CLIP_WALK
} Clip_Type;

typedef enum
{
    PLANTS,
    GRASS_FLOOR,
    STONE_TILE,
    WOOD_TILE
} Assets_Paths;

#define MAP_WIDTH 30
#define MAP_HEIGHT 40

#define TILE_SIZE 32

extern uint8_t tiles[MAP_HEIGHT][MAP_WIDTH];

extern const char *assets_paths[];

extern uint32_t asset_path_to_texture_id[];
extern uint32_t texture_tile_to_collision_tile[];

extern const int player_clip_count;
extern AnimationClip player_clips[];

extern Movement_Direction_Keys wasd_layout;
extern Movement_Direction_Keys arrows_layout;

bool load_player_clips(SDL_Renderer *renderer);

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
    BLACK_LINE
} Assets_Paths;

#define MAP_WIDTH 40
#define MAP_HEIGHT 30

#define TILE_SIZE 64

typedef enum
{
    TILE_FLOOR,
    TILE_WALL
} TileType;

extern uint8_t tiles[MAP_WIDTH][MAP_HEIGHT];

extern const char *assets_paths[];

extern const int player_clip_count;
extern AnimationClip player_clips[];

extern Movement_Direction_Keys wasd_layout;
extern Movement_Direction_Keys arrows_layout;

bool load_player_clips(SDL_Renderer *renderer);

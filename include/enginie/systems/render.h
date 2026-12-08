#pragma once

#include <SDL3/SDL_render.h>

void update_render_system(int entity_id, SDL_Renderer *renderer, SDL_FRect *camera);
void render_collider_debug(int entity_id, SDL_Renderer *renderer, SDL_FRect *camera);
void render_health_bar(int entity_id, SDL_Renderer *renderer, SDL_FRect *camera);
void update_map_drawing_system(SDL_FRect *camera, SDL_Renderer *renderer, int map_height, int map_width, int tile_size, uint8_t tiles[map_width][map_height]);
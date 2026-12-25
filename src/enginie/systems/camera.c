#include <enginie/ecs/components.h>
#include <enginie/ecs/entity.h>
#include <enginie/systems/camera.h>

void update_camera_system(SDL_FRect *camera, int map_width, int map_height, int tile_size, int entity_to_follow_id)
{
    PositionComponent *playerPosition = &components->position_components[entity_to_follow_id];

    camera->x = playerPosition->x - (WINDOW_WIDTH / 2);
    camera->y = playerPosition->y - (WINDOW_HEIGHT / 2);

    if (camera->x < 0)
    {
        camera->x = 0;
    }
    if (camera->y < 0)
    {
        camera->y = 0;
    }
    if (camera->x + WINDOW_WIDTH > map_width * tile_size)
    {
        camera->x = (map_width * tile_size) - WINDOW_WIDTH;
    }
    if (camera->y + WINDOW_HEIGHT > map_height * tile_size)
    {
        camera->y = (map_height * tile_size) - WINDOW_HEIGHT;
    }
}
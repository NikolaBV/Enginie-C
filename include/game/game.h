#pragma once

extern SDL_FRect camera;

/*
todo
For now it works but in the future when dying is implemented the entity will free the id it had and a projectile for example
taking over the same id will become the entity the camera follows so keep that in mind
*/
extern int entity_id_for_camera;

int setup(void);
void update(float delta_time);
void render(void);

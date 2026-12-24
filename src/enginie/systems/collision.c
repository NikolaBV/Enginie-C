#include "enginie/systems/collision.h"
#include <enginie/ecs/components.h>
#include <enginie/ecs/entity.h>

#include <SDL3/SDL.h>
#include <stdio.h>
#include <math.h>

CollisionPair collisions[MAX_COLLISIONS];
int current_collision_count = 0;

static CollisionPair prev_collisions[MAX_COLLISIONS];
static int prev_collisions_count = 0;

bool was_overlapping(int a, int b)
{
    for (int i = 0; i < prev_collisions_count; ++i)
        if (prev_collisions[i].a == a && prev_collisions[i].b == b)
            return true;

    return false;
}
Bounds collider_bounds(int entity_id)
{
    CollisionComponent *collider = &components->collision_components[entity_id];
    PositionComponent *position = &components->position_components[entity_id];

    Bounds bounds;
    bounds.left = position->x + collider->offset_x;
    bounds.right = bounds.left + collider->width;
    bounds.top = position->y + collider->offset_y;
    bounds.bottom = bounds.top + collider->height;

    return bounds;
}

bool bounds_overlap(Bounds a, Bounds b)
{
    if (b.right - a.left < COLLISION_TOLERANCE_DISTANCE_IN_PX || a.right - b.left < COLLISION_TOLERANCE_DISTANCE_IN_PX)
    {
        return false;
    }
    else if (b.bottom - a.top < COLLISION_TOLERANCE_DISTANCE_IN_PX || a.bottom - b.top < COLLISION_TOLERANCE_DISTANCE_IN_PX)
    {
        return false;
    }
    return a.left < b.right && a.right > b.left &&
           a.top < b.bottom && a.bottom > b.top;
}
static bool layers_should_test(int entity_a_id, int entity_b_id)
{
    CollisionComponent *a = &components->collision_components[entity_a_id];
    CollisionComponent *b = &components->collision_components[entity_b_id];

    return (a->layer & b->mask) || (b->layer & a->mask);
}
void resolve_entity_tile_overlap(int entity_id, Bounds tile_bounds, Axis axis)
{
    Bounds entity_bounds = collider_bounds(entity_id);
    float overlap, center_entity, center_tile;
    if (axis == AXIS_X)
    {
        overlap = fminf(entity_bounds.right, tile_bounds.right) - fmaxf(entity_bounds.left, tile_bounds.left);
        center_entity = (entity_bounds.left + entity_bounds.right) * 0.5f;
        center_tile = (tile_bounds.left + tile_bounds.right) * 0.5f;
    }
    else
    {
        overlap = fminf(entity_bounds.bottom, tile_bounds.bottom) - fmaxf(entity_bounds.top, tile_bounds.top);
        center_entity = (entity_bounds.top + entity_bounds.bottom) * 0.5f;
        center_tile = (tile_bounds.top + tile_bounds.bottom) * 0.5f;
    }

    float push = (center_entity < center_tile) ? -overlap : overlap;

    if (axis == AXIS_X)
    {
        components->position_components[entity_id].x += push;
    }
    else
    {
        components->position_components[entity_id].y += push;
    }
}

static void resolve_overlap(int a, int b, int tile_size, int collider_tile, int map_height, int map_width, uint8_t map[map_height][map_width], Axis axis)
{

    const CollisionComponent *collider_entity_a = &components->collision_components[a];
    const CollisionComponent *collider_entity_b = &components->collision_components[b];

    if (collider_entity_a->is_static && collider_entity_b->is_static) // two trees: nothing to separate, ever
        return;

    Bounds bounds_entity_a = collider_bounds(a);
    Bounds bounds_entity_b = collider_bounds(b);

    printf("a left: %f, b right: %f, a right: %f, b left %f,a top: %f, b bottom: %f, a bottom: %f, b top: %f \n",
           bounds_entity_a.left, bounds_entity_b.right, bounds_entity_a.right, bounds_entity_b.left, bounds_entity_a.top, bounds_entity_b.bottom, bounds_entity_a.bottom, bounds_entity_b.top);

    // only this axis has moved since the last resolve, so only this axis is undone
    float overlap, center_entity_a, center_entity_b;
    if (axis == AXIS_X)
    {
        overlap = fminf(bounds_entity_a.right, bounds_entity_b.right) - fmaxf(bounds_entity_a.left, bounds_entity_b.left);
        center_entity_a = (bounds_entity_a.left + bounds_entity_a.right) * 0.5f;
        center_entity_b = (bounds_entity_b.left + bounds_entity_b.right) * 0.5f;
    }
    else
    {
        overlap = fminf(bounds_entity_a.bottom, bounds_entity_b.bottom) - fmaxf(bounds_entity_a.top, bounds_entity_b.top);
        center_entity_a = (bounds_entity_a.top + bounds_entity_a.bottom) * 0.5f;
        center_entity_b = (bounds_entity_b.top + bounds_entity_b.bottom) * 0.5f;
    }

    float push = (center_entity_a < center_entity_b) ? -overlap : overlap;

    // a static body absorbs none of the correction; two dynamic bodies split it
    float share_a = collider_entity_a->is_static ? 0.0f : (collider_entity_b->is_static ? 1.0f : 0.5f);
    float share_b = 1.0f - share_a;

    PositionComponent position_a_before_push = components->position_components[a];
    PositionComponent position_b_before_push = components->position_components[b];

    if (axis == AXIS_X)
    {
        components->position_components[a].x += push * share_a;
        components->position_components[b].x -= push * share_b;
    }
    else
    {
        components->position_components[a].y += push * share_a;
        components->position_components[b].y -= push * share_b;
    }

    /*
    Everything under this comment does the following:
    Checks if either entity will overlap a "blocking" time AFTER its pushed. If one of the 2 overlaps we treat it as a static
    entity and it stays in the position where it was before the push and the other takes the whole share of the push.
    An open bug is the case where the 2 entities overlap a wall, right now this is unhandled and will probably cause them to get stuck in place
    */
    Bounds bounds_a_after_push = collider_bounds(a);
    Bounds bounds_b_after_push = collider_bounds(b);

    bool a_overlaps_wall = false;
    bool b_overlaps_wall = false;

    // todo extract this looping logic that checks if a box overlaps a wall tile as a helper as its used mulitple times now
    for (int row = bounds_a_after_push.top / tile_size; row <= bounds_a_after_push.bottom / tile_size; ++row)
    {
        for (int col = bounds_a_after_push.left / tile_size; col <= bounds_a_after_push.right / tile_size; ++col)
            if (map[row][col] == collider_tile)
            {

                int wall_x = col * tile_size;
                int wall_y = row * tile_size;

                Bounds wall_bounds;
                wall_bounds.left = wall_x;
                wall_bounds.right = wall_bounds.left + tile_size;
                wall_bounds.top = wall_y;
                wall_bounds.bottom = wall_bounds.top + tile_size;

                if (!bounds_overlap(bounds_a_after_push, wall_bounds))
                    continue;

                a_overlaps_wall = true;
            }
    }

    for (int row = bounds_b_after_push.top / tile_size; row <= bounds_b_after_push.bottom / tile_size; ++row)
    {
        for (int col = bounds_b_after_push.left / tile_size; col <= bounds_b_after_push.right / tile_size; ++col)
            if (map[row][col] == collider_tile)
            {

                int wall_x = col * tile_size;
                int wall_y = row * tile_size;

                Bounds wall_bounds;
                wall_bounds.left = wall_x;
                wall_bounds.right = wall_bounds.left + tile_size;
                wall_bounds.top = wall_y;
                wall_bounds.bottom = wall_bounds.top + tile_size;

                if (!bounds_overlap(bounds_b_after_push, wall_bounds))
                    continue;

                b_overlaps_wall = true;
            }
    }

    if (a_overlaps_wall)
    {
        if (axis == AXIS_X)
        {
            components->position_components[a].x = position_a_before_push.x;
            components->position_components[b].x -= push * share_a;
        }
        else
        {
            components->position_components[a].y = position_a_before_push.y;
            components->position_components[b].y -= push * share_a;
        }
    }
    else if (b_overlaps_wall)
    {
        if (axis == AXIS_X)
        {
            components->position_components[b].x = position_b_before_push.x;
            components->position_components[a].x += push * share_b;
        }
        else
        {
            components->position_components[b].y = position_b_before_push.y;
            components->position_components[a].y += push * share_b;
        }
    }

    else if (b_overlaps_wall && a_overlaps_wall)
    {
        components->position_components[a].x = position_a_before_push.x;
        components->position_components[a].y = position_a_before_push.y;

        components->position_components[b].x = position_b_before_push.x;
        components->position_components[b].y = position_b_before_push.y;
    }
}
static void record_pair(int a, int b, bool trigger)
{
    for (int i = 0; i < current_collision_count; ++i)
        if (collisions[i].a == a && collisions[i].b == b)
            return;

    if (current_collision_count >= MAX_COLLISIONS)
        return;

    collisions[current_collision_count].a = a;
    collisions[current_collision_count].b = b;
    collisions[current_collision_count].trigger = trigger;
    current_collision_count++;
}

void update_entity_to_tile_collision_system(int tile_size, int collider_tile, int map_height, int map_width, uint8_t map[map_height][map_width], Axis axis)
{
    for (int entity_id = 0; entity_id < number_of_entities; ++entity_id)
    {
        if (!does_entity_have_component(entity_id, Collision_Component_Signature))
            continue;

        if (!does_entity_have_component(entity_id, Position_Component_Signature))
            continue;

        CollisionComponent entity_collider = components->collision_components[entity_id];
        bool is_trigger_or_static = entity_collider.is_trigger || entity_collider.is_static;

        if (is_trigger_or_static)
            continue;

        Bounds entity_bounds = collider_bounds(entity_id);
        for (int row = entity_bounds.top / tile_size; row <= entity_bounds.bottom / tile_size; ++row)
        {
            for (int col = entity_bounds.left / tile_size; col <= entity_bounds.right / tile_size; ++col)
                if (map[row][col] == collider_tile)
                {

                    int wall_x = col * tile_size;
                    int wall_y = row * tile_size;

                    Bounds wall_bounds;
                    wall_bounds.left = wall_x;
                    wall_bounds.right = wall_bounds.left + tile_size;
                    wall_bounds.top = wall_y;
                    wall_bounds.bottom = wall_bounds.top + tile_size;

                    if (!bounds_overlap(entity_bounds, wall_bounds))
                        continue;

                    resolve_entity_tile_overlap(entity_id, wall_bounds, axis);
                }
        }
    }
}

void update_collision_system(int tile_size, int collider_tile, int map_height, int map_width, uint8_t map[map_height][map_width], Axis axis)
{
    for (int a = 0; a < number_of_entities - 1; a++)
    {
        if (!does_entity_have_component(a, Collision_Component_Signature))
            continue;
        if (!does_entity_have_component(a, Position_Component_Signature))
            continue;

        for (int b = a + 1; b < number_of_entities; b++)
        {
            if (!does_entity_have_component(b, Collision_Component_Signature))
                continue;
            if (!does_entity_have_component(b, Position_Component_Signature))
                continue;
            if (!layers_should_test(a, b))
                continue;
            if (!bounds_overlap(collider_bounds(a), collider_bounds(b)))
                continue;

            CollisionComponent *collision_a = &components->collision_components[a];
            CollisionComponent *collision_b = &components->collision_components[b];

            bool trigger = collision_a->is_trigger || collision_b->is_trigger;

            record_pair(a, b, trigger);
            if (!trigger)
                resolve_overlap(a, b, tile_size, collider_tile, map_height, map_width, map, axis);
        }
    }
}

void collision_begin_frame(void)
{
    for (int i = 0; i < current_collision_count; ++i)
        prev_collisions[i] = collisions[i];

    prev_collisions_count = current_collision_count;
    current_collision_count = 0;
}
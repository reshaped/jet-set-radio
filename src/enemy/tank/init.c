#include "enemy/enemy_banks.h"
#include "enemy/enemy_resources.h"
#include "enemy/tank/tank.h"
#include "motion/allocate.h"
#include "archives/relocate.h"

void rebase_tank(unsigned old_base, unsigned base)
{
    int i;

    relocate_model_ref(&tank_models[0], old_base, base);
    relocate_model_ref(&tank_lod_model, old_base, base);
    relocate_model_ref(&tank_part_models[0], old_base, base);
    relocate_model_ref(&tank_part_lod_model, old_base, base);
    relocate_model_ref(&tank_shadow, old_base, base);
    for (i = 0; tank_motions[i]; ++i) {
        relocate_motion_ref(tank_models[0], &tank_motions[i], old_base, base);
    }
    for (i = 0; tank_part_motions[i]; ++i) {
        relocate_motion_ref(tank_part_models[0], &tank_part_motions[i],
                            old_base, base);
    }
    relocate_collision_ref(&tank_nodes[0], old_base, base);
    relocate_collision_ref(&tank_second_node, old_base, base);
    relocate_model_ref(&tank_first_model, old_base, base);
    relocate_motion_ref(tank_first_model, &tank_first_motion, old_base, base);
    relocate_model_ref(&tank_second_model, old_base, base);
    relocate_motion_ref(tank_second_model, &tank_second_motion, old_base, base);
}

void init_tank(Tank *tank)
{
    unsigned i;
    tank->textures = tank_texture;
    tank->model = tank_models[0];
    tank->lod_model = tank_lod_model;
    tank->previous_animation = TANK_ANIM_IDLE;
    tank->animation = TANK_ANIM_IDLE;
    tank->started = 0;
    tank->frame = 0;
    tank->layer_frame = 0;
    tank->state = TANK_START;
    tank->point.flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    tank->point.bounds = &tank_bounds;
    tank->shadow = tank_shadow;
    tank->first_model = tank_first_model;
    tank->second_model = tank_second_model;
    tank->first_textures = tank_detail_textures[0];
    tank->second_textures = tank_second_texture;
    tank->first = 0;
    tank->second = 0;
    tank->pose = allocate_motion(tank->model, tank_motions[TANK_CLIP_FIRE], 1);
    for (i = 0; i < 4; ++i) {
        tank->segments[i] = create_segment(tank->task.id);
        tank->segments[i]->tag = 65;
    }
    tank->body = create_body(4, 5, 0, tank_nodes[0]);
    tank->collision = create_collision_group(tank_second_node);
    tank->shot_sound = 0;
    tank->sound = 0;
}

#pragma opt_common_subs off
void destroy_tank(Tank *tank)
{
    syFree(tank->pose);
    free_segment(tank->segments[0]);
    free_segment(tank->segments[1]);
    free_segment(tank->segments[2]);
    free_segment(tank->segments[3]);
    free_body(tank->body);
    free_collision_group(tank->collision);
    free_effect_id(tank->task.id);
}

#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_resources.h"
#include "motion/aim.h"
#include "enemy/sedan/sedan.h"
#include "sound/effect_ids.h"
#include "motion/allocate.h"
#include "task/pool.h"
#include "archives/relocate.h"

void steer_driver_sedan(VehicleDriver *driver)
{
    EnemyTask *enemy = driver->enemy;
    Vec3 direction;
    float speed;

    if (enemy->flags & ENEMY_OBSTACLE) {
        angles_to_vector(&enemy->rotation, &direction);
        direction.x = -direction.x;
        direction.z = -direction.z;
        aim_toward_vector(&driver->enemy->rotation, &direction,
                          ANGLE_HALF_TURN);
        driver->enemy->speed *= 0.5F;
    } else {
        angles_to_vector(&enemy->rotation, &direction);
    }
    if (driver->enemy->flags & ENEMY_AIRBORNE) {
        speed = enemy->speed;
    } else {
        speed = enemy->speed * sedan_drive.speed_scale;
    }
    driver->next_position.x = direction.x * speed + enemy->position.x;
    driver->next_position.y = enemy->position.y + enemy->vertical_speed;
    driver->next_position.z = direction.z * speed + enemy->position.z;
}

void setup_sedan(Task *task, EnemySpawn *spawn)
{
    VehicleDriver *driver;
    Sedan *vehicle;

    driver = (VehicleDriver *)create_task(
        task, update_vehicle_driver, 0, init_vehicle_driver,
        destroy_vehicle_driver, sizeof(VehicleDriver), allocate_effect_id(), 0);
    driver->enemy = (EnemyTask *)task;
    driver->drive = &sedan_drive;
    driver->count = spawn->count;
    driver->points = spawn->data;
    driver->before = before_driver_sedan;
    driver->after = after_driver_sedan;
    vehicle = (Sedan *)create_task(
        task, (TaskCallback)update_sedan, (TaskCallback)draw_sedan,
        (TaskCallback)init_sedan, (TaskCallback)destroy_sedan, sizeof(Sedan),
        allocate_effect_id(), 0);
    vehicle->driver = driver;
    driver->vehicle = &vehicle->task;
}

void rebase_sedan(unsigned old_base, unsigned base)
{
    int i;

    relocate_model_ref(&sedan_models[0], old_base, base);
    relocate_model_ref(&sedan_model_alt, old_base, base);
    relocate_model_ref(&sedan_model_detail, old_base, base);
    relocate_model_ref(&sedan_model_secondary, old_base, base);
    relocate_model_ref(&sedan_shadow, old_base, base);
    for (i = 0; sedan_motions[i]; ++i) {
        relocate_motion_ref(sedan_models[0], &sedan_motions[i], old_base, base);
    }

    relocate_collision_ref(&sedan_nodes[0], old_base, base);
    relocate_collision_ref(&sedan_vehicle_node, old_base, base);
    for (i = 0; sedan_part_models[i]; ++i) {
        relocate_model_ref(&sedan_part_models[i], old_base, base);
    }
    for (i = 0; sedan_part_motions[i]; ++i) {
        relocate_motion_ref(sedan_part_models[i], &sedan_part_motions[i],
                            old_base, base);
    }

    relocate_model_ref(&sedan_detail_model, old_base, base);
    relocate_motion_ref(sedan_detail_model, &sedan_detail_motion, old_base,
                        base);
}

void init_sedan(Sedan *v)
{
    v->textures = sedan_model_textures[0];
    v->model = sedan_models[0];
    v->secondary = sedan_model_alt;
    v->shadow = sedan_shadow;
    v->state = CAR_START;
    v->rotation.x = v->rotation.y = v->rotation.z = 0;
    v->baked = allocate_motion(v->model, sedan_motions[CAR_CLIP_IMPACT], 1);
    v->part_textures = sedan_part_texture;
    v->part = 0;
    v->part_motion = 0;
    v->detail_model = sedan_detail_model;
    v->detail = 0;
    v->reserved_detail[0] = v->reserved_detail[1] = v->reserved_detail[2] =
        v->reserved_detail[3] = 0;
    v->sound = v->turn_sound = 0;
    v->contacts[0].segment = create_segment(v->task.id);
    v->contacts[1].segment = create_segment(v->task.id);
    v->contacts[2].segment = create_segment(v->task.id);
    v->body = create_body(64, 0x1c0, 0, sedan_nodes[0]);
    v->group = create_collision_group(sedan_vehicle_node);
}

void destroy_sedan(Sedan *v)
{
    syFree(v->baked);
    free_segment(v->contacts[0].segment);
    free_segment(v->contacts[1].segment);
    free_segment(v->contacts[2].segment);
    free_body(v->body);
    free_collision_group(v->group);
    free_effect_id(v->task.id);
}

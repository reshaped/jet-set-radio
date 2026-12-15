#include "enemy/enemy_groups.h"
#include "motion/angles.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_resources.h"
#include "motion/aim.h"
#include "enemy/patrol_car/patrol_car.h"
#include "sound/effect_ids.h"
#include "motion/allocate.h"
#include "task/pool.h"
#include "archives/relocate.h"

void steer_driver_patrol_car(VehicleDriver *driver)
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
        speed = enemy->speed * patrol_car_drive.speed_scale;
    }
    driver->next_position.x = direction.x * speed + enemy->position.x;
    driver->next_position.y = enemy->position.y + enemy->vertical_speed;
    driver->next_position.z = direction.z * speed + enemy->position.z;
}

void setup_patrol_car(Task *task, EnemySpawn *spawn)
{
    VehicleDriver *driver;
    PatrolCar *vehicle;

    driver = (VehicleDriver *)create_task(
        task, update_vehicle_driver, 0, init_vehicle_driver,
        destroy_vehicle_driver, sizeof(VehicleDriver), allocate_effect_id(), 0);
    driver->enemy = (EnemyTask *)task;
    driver->drive = &patrol_car_drive;
    driver->count = spawn->count;
    driver->points = spawn->data;
    driver->before = before_driver_patrol_car;
    driver->after = after_driver_patrol_car;
    vehicle = (PatrolCar *)create_task(
        task, (TaskCallback)update_patrol_car, (TaskCallback)draw_patrol_car,
        (TaskCallback)init_patrol_car, (TaskCallback)destroy_patrol_car,
        sizeof(PatrolCar), allocate_effect_id(), 0);
    vehicle->driver = driver;
    driver->vehicle = &vehicle->task;
}

void rebase_patrol_car(unsigned old_base, unsigned base)
{
    int i;

    relocate_model_ref(&patrol_car_models[0], old_base, base);
    relocate_model_ref(&patrol_car_model_alt, old_base, base);
    relocate_model_ref(&patrol_car_model_detail, old_base, base);
    relocate_model_ref(&patrol_car_model_secondary, old_base, base);
    relocate_model_ref(&patrol_car_shadow, old_base, base);
    for (i = 0; patrol_car_motions[i]; ++i) {
        relocate_motion_ref(patrol_car_models[0], &patrol_car_motions[i],
                            old_base, base);
    }

    relocate_collision_ref(&patrol_car_nodes[0], old_base, base);
    relocate_collision_ref(&patrol_car_vehicle_node, old_base, base);
    relocate_collision_ref(&patrol_car_trail_node, old_base, base);
    for (i = 0; patrol_car_part_models[i]; ++i) {
        relocate_model_ref(&patrol_car_part_models[i], old_base, base);
    }
    for (i = 0; patrol_car_part_motions[i]; ++i) {
        relocate_motion_ref(patrol_car_part_models[i],
                            &patrol_car_part_motions[i], old_base, base);
    }

    relocate_model_ref(&patrol_car_detail_model, old_base, base);
    relocate_motion_ref(patrol_car_detail_model, &patrol_car_detail_motion,
                        old_base, base);
    relocate_model_ref(&patrol_car_extra_models[0], old_base, base);
    relocate_model_ref(&patrol_car_extra_alt, old_base, base);
    relocate_model_ref(&patrol_car_extra_shadow, old_base, base);
    relocate_motion_ref(patrol_car_extra_models[0], &patrol_car_extra_motion,
                        old_base, base);
    relocate_collision_ref(&patrol_car_extra_node, old_base, base);
}

void init_patrol_car(PatrolCar *v)
{
    v->textures = patrol_car_model_textures[0];
    v->model = patrol_car_models[0];
    v->secondary = patrol_car_model_alt;
    v->shadow = patrol_car_shadow;
    v->state = CAR_START;
    v->rotation.x = v->rotation.y = v->rotation.z = 0;
    v->ignored_task = -1;
    v->baked =
        allocate_motion(v->model, patrol_car_motions[CAR_CLIP_IMPACT], 1);
    v->part_textures = patrol_car_part_texture;
    v->part = 0;
    v->part_motion = 0;
    v->detail_model = patrol_car_detail_model;
    v->detail = 0;
    v->reserved_detail[0] = v->reserved_detail[1] = v->reserved_detail[2] =
        v->reserved_detail[3] = 0;
    v->sound = v->turn_sound = 0;
    v->contacts[0].segment = create_segment(v->task.id);
    v->contacts[1].segment = create_segment(v->task.id);
    v->contacts[2].segment = create_segment(v->task.id);
    v->body = create_body(64, 0x1c0, 0, patrol_car_nodes[0]);
    v->group = create_collision_group(patrol_car_vehicle_node);
    patrol_car_trail.textures = patrol_car_model_textures[0];
    v->trail = create_motion_trail(10, &patrol_car_trail);
}

void destroy_patrol_car(PatrolCar *v)
{
    syFree(v->baked);
    free_segment(v->contacts[0].segment);
    free_segment(v->contacts[1].segment);
    free_segment(v->contacts[2].segment);
    free_body(v->body);
    free_collision_group(v->group);
    retire_motion_trail(v->trail);
    free_effect_id(v->task.id);
}

#include "enemy/enemy_banks.h"
#include "motion/angles.h"
#include "enemy/enemy_resources.h"
#include "motion/aim.h"
#include "enemy/police_bike/police_bike.h"
#include "sound/effect_ids.h"
#include "motion/allocate.h"
#include "task/pool.h"
#include "archives/relocate.h"

void steer_driver_police_bike(VehicleDriver *driver)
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
        speed = enemy->speed * police_bike_drive.speed_scale;
    }
    driver->next_position.x = direction.x * speed + enemy->position.x;
    driver->next_position.y = enemy->position.y + enemy->vertical_speed;
    driver->next_position.z = direction.z * speed + enemy->position.z;
}

void setup_police_bike(Task *task, EnemySpawn *spawn)
{
    VehicleDriver *driver;
    PoliceBike *vehicle;

    driver = (VehicleDriver *)create_task(
        task, update_vehicle_driver, 0, init_vehicle_driver,
        destroy_vehicle_driver, sizeof(VehicleDriver), allocate_effect_id(), 0);
    driver->enemy = (EnemyTask *)task;
    driver->drive = &police_bike_drive;
    driver->count = spawn->count;
    driver->points = spawn->data;
    driver->before = before_driver_police_bike;
    driver->after = after_driver_police_bike;
    vehicle = (PoliceBike *)create_task(
        task, (TaskCallback)update_police_bike, (TaskCallback)draw_police_bike,
        (TaskCallback)init_police_bike, (TaskCallback)destroy_police_bike,
        sizeof(PoliceBike), allocate_effect_id(), 0);
    vehicle->driver = driver;
    driver->vehicle = &vehicle->task;
}

void rebase_police_bike(unsigned old_base, unsigned base)
{
    int i = 0;

    relocate_model_ref(&police_bike_models[0], old_base, base);
    relocate_model_ref(&police_bike_model_alt, old_base, base);
    relocate_model_ref(&police_bike_model_detail, old_base, base);
    relocate_model_ref(&police_bike_model_secondary, old_base, base);
    relocate_model_ref(&police_bike_shadow, old_base, base);
    for (; police_bike_motions[i]; ++i) {
        relocate_motion_ref(police_bike_models[0], &police_bike_motions[i],
                            old_base, base);
    }

    relocate_collision_ref(&police_bike_nodes[0], old_base, base);
    relocate_collision_ref(&police_bike_vehicle_node, old_base, base);
    for (i = 0; police_bike_part_models[i]; ++i) {
        relocate_model_ref(&police_bike_part_models[i], old_base, base);
    }
    for (i = 0; police_bike_part_motions[i]; ++i) {
        relocate_motion_ref(police_bike_part_models[i],
                            &police_bike_part_motions[i], old_base, base);
    }
}

void init_police_bike(PoliceBike *v)
{
    v->textures = police_bike_model_textures[0];
    v->model = police_bike_models[0];
    v->secondary = police_bike_model_alt;
    v->shadow = police_bike_shadow;
    v->state = BIKE_START;
    v->previous_heading = 0;
    v->rotation.x = v->rotation.y = v->rotation.z = 0;
    v->reserved_heading = 0;
    v->ignored_task = -1;
    v->baked =
        allocate_motion(v->model, police_bike_motions[BIKE_CLIP_IMPACT_A], 1);
    v->part_textures = police_bike_part_texture;
    v->part = 0;
    v->part_motion = 0;
    v->sound = v->turn_sound = 0;
    v->contacts[0].segment = create_segment(v->task.id);
    v->contacts[1].segment = create_segment(v->task.id);
    v->body = create_body(128, 0x1c0, 0, police_bike_nodes[0]);
    v->group = create_collision_group(police_bike_vehicle_node);
    police_bike_trail.textures = police_bike_model_textures[0];
    v->trail = create_motion_trail(10, &police_bike_trail);
}

void destroy_police_bike(PoliceBike *v)
{
    syFree(v->baked);
    free_segment(v->contacts[0].segment);
    free_segment(v->contacts[1].segment);
    free_body(v->body);
    free_collision_group(v->group);
    retire_motion_trail(v->trail);
    free_effect_id(v->task.id);
}

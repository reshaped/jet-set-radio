#ifndef JGR_PATROL_CAR_H
#define JGR_PATROL_CAR_H

#include "enemy/enemy_resources.h"
#include "enemy/patrol_car/states.h"
#include "enemy/vehicle/driver.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_sound_slots.h"
#include "sound/playback.h"
#include "collision/model.h"
#include "task/trail.h"

/* a patrol car's body task. its driver, a task of its own, follows the route
 * and moves driver->enemy. the body poses, probes and draws the car */
struct PatrolCar {
    Task task;
    VehicleDriver *driver;
    Vec3 rear[2]; /* the rear points, which contacts[1] and contacts[2] probe */
    float height[2], previous_height[2];
    /* selected_state is the state CAR_ENTER_SELECTED enters, which a hit
     * chose */
    unsigned state, last_state, selected_state;
    int started; /* update_vehicle_patrol_car clears it as state changes */
    /* the car as drawn. x and z lean it over the ground. during a turn y can
     * differ from the driver's heading */
    Angles rotation;
    float turn_mix;
    int turn_angle; /* the yaw the turn adds */
    float rear_speed[2];
    /* turn is the driver action that began the turn. ignored_task is the ID
     * of the task whose hit the car last answered, or -1 */
    int turn, ignored_task;
    TextureList *textures;
    Model *model, *secondary;
    TextureList *part_textures;
    Model *part, *detail_model, *shadow;
    Motion *motion, *blend, *layer, *baked, *part_motion, *detail;
    float frame, blend_frame, layer_frame, last_frame, idle_frame, part_frame,
        detail_frame;
    float mix;
    /* contacts[0] probes from the car's position to driver->next_position.
     * contacts[1] and contacts[2] probe below rear[0] and rear[1] */
    struct {
        Segment *segment;
        Hit *hits;
    } contacts[3];
    CollisionBody *body;
    Hit *hits;
    CollisionGroup *group;
    Hit *group_hits;
    SoundEffect *sound, *turn_sound;
    Vec3 detail_position;
    float reserved_detail[4];
    Trail *trail;
    Vec3 points[2];
};

extern EnemyDrive patrol_car_drive;

/* each tick the driver task calls before_driver_patrol_car ahead of its step,
 * and after_driver_patrol_car after it. after registers contacts[0], a probe
 * from the car's position to the next_position the step proposed. on the next
 * tick, before grounds the car where that probe hit, or else moves it to
 * next_position. before then answers the body's hits, or turns the car toward
 * the way it moved. while the car is grounded and still, before does nothing
 * and after clears contacts[0].hits */
void before_driver_patrol_car(Task *task);
void after_driver_patrol_car(Task *task);
void init_patrol_car(PatrolCar *vehicle);
void destroy_patrol_car(PatrolCar *vehicle);
void update_patrol_car(PatrolCar *vehicle);
/* call the handler patrol_car_actions holds for driver->action. it calls none
 * once VEHICLE_ACTION_COMPLETE is set and the car's speed is 0. while
 * ENEMY_OBSTACLE is set, it first sets the action to CAR_ENTER_IMPACT */
void apply_action_patrol_car(PatrolCar *vehicle);
void update_vehicle_patrol_car(PatrolCar *vehicle);
/* answer the first of vehicle->hits whose other part is BODY_VEHICLE,
 * BODY_VEHICLE_ALT or BODY_OBSTACLE. it skips ignored_task's hits.
 * the hit answered sets the car's speed and heading, and its task becomes
 * ignored_task. a BODY_VEHICLE hit makes the driver's action
 * CAR_ENTER_SELECTED. its side, and whether the car is beginning a turn,
 * choose selected_state. a BODY_OBSTACLE hit makes the action
 * CAR_ENTER_IMPACT and sets ENEMY_OBSTACLE */
void respond_to_hit_patrol_car(PatrolCar *vehicle);
void update_vehicle_ground_patrol_car(PatrolCar *vehicle);
void register_vehicle_patrol_car(PatrolCar *vehicle);
/* the steering a paused driver calls in place of its route. it sets
 * next_position one tick along the car's heading. while ENEMY_OBSTACLE is set,
 * each call first reverses the heading and halves the speed */
void steer_driver_patrol_car(VehicleDriver *driver);
void draw_patrol_car(PatrolCar *vehicle);

/* the two rear probe points, in the car's own space */
extern Vec3 patrol_car_rear_offsets[];
void register_rear_contacts_patrol_car(PatrolCar *v);
/* return the yaw the driver's action turns the car by, in 1/65536 turns. an A
 * action's yaw is positive and a B action's is negative. for any other action
 * it is 0. *last_frame, unless last_frame is null, gets the frame where that
 * turn's begin clip stops, or 0 */
int vehicle_turn_angle_patrol_car(PatrolCar *v, float *last_frame);

#endif

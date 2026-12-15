#ifndef JGR_POLICE_BIKE_H
#define JGR_POLICE_BIKE_H

#include "enemy/enemy_resources.h"
#include "enemy/police_bike/states.h"
#include "enemy/vehicle/driver.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_sound_slots.h"
#include "sound/playback.h"
#include "collision/model.h"
#include "task/trail.h"

/* a police bike's body task. its driver, a task of its own, follows the route
 * and moves driver->enemy. the body poses, probes and draws the bike */
struct PoliceBike {
    Task task;
    VehicleDriver *driver;
    /* the rear point, which contacts[1] probes below.
     * register_vehicle_police_bike puts it at the bike's position, or at
     * police_bike_rear_offset during an impact. the next update moves it to the
     * point the probe hit */
    Vec3 rear;
    float height, previous_height;
    /* selected_state is the state BIKE_ENTER_SELECTED enters, which a hit
     * chose */
    unsigned state, selected_state, last_state;
    int started; /* update_vehicle_police_bike clears it as state changes */
    /* the bike as drawn. x pitches it and z leans it, and during a turn y can
     * differ from the driver's heading */
    Angles rotation;
    float turn_mix;
    int turn_angle; /* the yaw the turn adds */
    float rear_speed;
    /* turn is the driver action that began the turn. previous_heading is
     * driver->enemy->rotation.y as of the bike's last update. ignored_task is
     * the ID of the task whose hit the bike last answered, or -1 */
    int turn, previous_heading, reserved_heading, ignored_task;
    TextureList *textures;
    Model *model, *secondary;
    Model *shadow;
    TextureList *part_textures;
    Model *part;
    Motion *motion, *blend, *layer, *baked, *part_motion;
    float frame, blend_frame, layer_frame, last_frame, idle_frame, part_frame;
    float mix;
    /* contacts[0] probes from the bike's position to driver->next_position,
     * and contacts[1] below rear */
    struct {
        Segment *segment;
        Hit *hits;
    } contacts[2];
    CollisionBody *body;
    Hit *hits;
    CollisionGroup *group;
    Hit *group_hits;
    SoundEffect *sound, *turn_sound;
    Trail *trail;
    Vec3 points[2];
};

extern EnemyDrive police_bike_drive;

/* each tick the driver task calls before_driver_police_bike ahead of its
 * step, and after_driver_police_bike after it. after registers contacts[0], a
 * probe from the bike's position to the next_position the step proposed. on
 * the next tick, before grounds the bike where that probe hit, or else moves
 * it to next_position. before then answers the body's hits, or turns the bike
 * toward the way it moved. while the bike is grounded and still, before does
 * nothing and after clears contacts[0].hits */
void before_driver_police_bike(Task *task);
void after_driver_police_bike(Task *task);
void init_police_bike(PoliceBike *vehicle);
void destroy_police_bike(PoliceBike *vehicle);
void update_police_bike(PoliceBike *vehicle);
/* call the handler police_bike_actions holds for driver->action. while
 * ENEMY_OBSTACLE is set, it first sets the action to BIKE_ENTER_IMPACT_B.
 * afterward an idle bike that stays in the air enters BIKE_POSE_HOLD */
void apply_action_police_bike(PoliceBike *vehicle);
void update_vehicle_police_bike(PoliceBike *vehicle);
/* answer the first of vehicle->hits whose other part is BODY_VEHICLE,
 * BODY_VEHICLE_ALT or BODY_OBSTACLE. it skips ignored_task's hits.
 * the hit answered sets the driver's action, and its task becomes ignored_task.
 * each but a BODY_VEHICLE hit from ahead also sets the bike's speed and
 * heading */
void respond_to_hit_police_bike(PoliceBike *vehicle);
void update_vehicle_ground_police_bike(PoliceBike *vehicle);
void register_vehicle_police_bike(PoliceBike *vehicle);
/* the steering a paused driver calls in place of its route. it sets
 * next_position one tick along the bike's heading. while ENEMY_OBSTACLE is set,
 * each call first reverses the heading and halves the speed */
void steer_driver_police_bike(VehicleDriver *driver);
void draw_police_bike(PoliceBike *vehicle);

static inline void slow_vehicle_police_bike(PoliceBike *v)
{
    if (v->driver->enemy->speed != 0) {
        v->driver->enemy->speed -= police_bike_drive.deceleration;
        if (v->driver->enemy->speed < 0) {
            v->driver->enemy->speed = 0;
        }
    }
    if (!(v->driver->enemy->flags & ENEMY_AIRBORNE) &&
        v->driver->enemy->speed == 0 && v->driver->enemy->vertical_speed == 0) {
        v->driver->steer = 0;
    }
}

/* the rear point during an impact, in the bike's own space */
extern Vec3 police_bike_rear_offset;
/* return the yaw the driver's action turns the bike by, in 1/65536 turns. an A
 * action's yaw is positive and a B action's is negative. for any other action
 * it is 0. *last_frame, unless last_frame is null, gets the frame where that
 * turn's begin clip stops, or 0 */
int vehicle_turn_angle_police_bike(PoliceBike *v, float *last_frame);

#endif

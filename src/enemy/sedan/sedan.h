#ifndef JGR_SEDAN_H
#define JGR_SEDAN_H

#include "enemy/enemy_resources.h"
#include "enemy/sedan/states.h"
#include "enemy/vehicle/driver.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_sound_slots.h"
#include "sound/playback.h"
#include "collision/model.h"

/* a sedan's body task. its driver, a task of its own, follows the route and
 * moves driver->enemy. the body poses, probes and draws the sedan */
struct Sedan {
    Task task;
    VehicleDriver *driver;
    Vec3 rear[2]; /* the rear points, which contacts[1] and contacts[2] probe */
    float height[2], previous_height[2];
    /* selected_state is the state CAR_ENTER_SELECTED enters, which a hit
     * chose */
    unsigned state, last_state, selected_state;
    int started; /* update_vehicle_sedan clears it as state changes */
    /* the sedan as drawn. x and z lean it over the ground. during a turn y can
     * differ from the driver's heading */
    Angles rotation;
    float turn_mix;
    int turn_angle; /* the yaw the turn adds */
    float rear_speed[2];
    int turn; /* the driver action that began the turn */
    TextureList *textures;
    Model *model, *secondary;
    TextureList *part_textures;
    Model *part, *detail_model, *shadow;
    Motion *motion, *blend, *layer, *baked, *part_motion, *detail;
    float frame, blend_frame, layer_frame, last_frame, idle_frame, part_frame,
        detail_frame;
    float mix;
    /* contacts[0] probes from the sedan's position to driver->next_position.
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
};

extern EnemyDrive sedan_drive;

/* each tick the driver task calls before_driver_sedan ahead of its step, and
 * after_driver_sedan after it. after registers contacts[0], a probe from the
 * sedan's position to the next_position the step proposed. on the next tick,
 * before grounds the sedan where that probe hit, or else moves it to
 * next_position. before then answers the body's hits, or turns the sedan
 * toward the way it moved. while the sedan is grounded and still, before
 * does nothing and after clears contacts[0].hits */
void before_driver_sedan(Task *task);
void after_driver_sedan(Task *task);
void init_sedan(Sedan *vehicle);
void destroy_sedan(Sedan *vehicle);
void update_sedan(Sedan *vehicle);
/* call the handler sedan_actions holds for driver->action. it calls none once
 * VEHICLE_ACTION_COMPLETE is set and the sedan's speed is 0. while
 * ENEMY_OBSTACLE is set, it first sets the action to CAR_ENTER_IMPACT */
void apply_action_sedan(Sedan *vehicle);
void update_vehicle_sedan(Sedan *vehicle);
/* answer the first of vehicle->hits whose other part is BODY_VEHICLE,
 * BODY_VEHICLE_ALT or BODY_OBSTACLE. the hit answered sets the
 * sedan's speed and heading. a BODY_VEHICLE hit makes the driver's action
 * CAR_ENTER_SELECTED. its side, and whether the sedan is beginning a turn,
 * choose selected_state. a BODY_OBSTACLE hit makes the action
 * CAR_ENTER_IMPACT and sets ENEMY_OBSTACLE */
void respond_to_hit_sedan(Sedan *vehicle);
void update_vehicle_ground_sedan(Sedan *vehicle);
void register_vehicle_sedan(Sedan *vehicle);
/* the steering a paused driver calls in place of its route. it sets
 * next_position one tick along the sedan's heading. while ENEMY_OBSTACLE is
 * set, each call first reverses the heading and halves the speed */
void steer_driver_sedan(VehicleDriver *driver);
void draw_sedan(Sedan *vehicle);

/* the two rear probe points, in the sedan's own space */
extern Vec3 sedan_rear_offsets[];
void register_rear_contacts_sedan(Sedan *v);
/* return the yaw the driver's action turns the sedan by, in 1/65536 turns. an A
 * action's yaw is positive and a B action's is negative. for any other action
 * it is 0. *last_frame, unless last_frame is null, gets the frame where that
 * turn's begin clip stops, or 0 */
int vehicle_turn_angle_sedan(Sedan *v, float *last_frame);

#endif

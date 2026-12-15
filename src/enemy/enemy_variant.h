#ifndef JGR_ENEMY_VARIANT_H
#define JGR_ENEMY_VARIANT_H

#include "enemy/enemy_resources.h"
#include "motion/angles.h"
#include "enemy/squad/squad_action.h"
#include "enemy/enemy_sound.h"
#include "enemy/enemy_vehicle.h"

/* the task that runs a vehicle group's states. ENEMY_TANK_CONVOY runs one
 * too, for Tank members */
typedef struct {
    Task task;
    EnemyTask *enemy;
    int state, reserved[2];
    VehicleRanges *ranges;
    /* the group's heading. VEHICLE_GROUP_START points it the way the EnemyTask
     * faces. each aim sets it to the level vector to the skater */
    Vec3 direction;
    int remaining_parts; /* the parts not yet departed */
    struct SoundEffect *sound;
} VehicleGroup;

/* a member of a vehicle group */
typedef struct Vehicle Vehicle;
struct Vehicle {
    Task task;
    ChainPoint point;
    int action;
    Angles initial_rotation;
    int delay; /* the ticks to the member's next shot */
    /* for the riot police, the target mode of the next shot's
     * create_member_effect, 0 to 2. for any other member, 1 until the
     * volley's first shot */
    unsigned index;
    int repeats; /* the shots left in the volley */
    int reserved[2];
    /* the level vector from the group's position to the member's */
    Vec3 direction;
    /* 1 while direction lies within a quarter turn of the group's direction,
     * else 0. only the police's members write it, when an attack request
     * comes */
    int facing;
    JointPoints **targets;
    int yaw_before_aim, aim_blocked;
    TextureList *textures;
    Model *model, *secondary;
    TextureList *shared_textures;
    Model *shared_model, *shadow;
    Motion **motions;
    Motion *motion, *turn, *base, *blend, *overlay;
    float frame, turn_frame, overlay_frame;
    int started, state, last_state;
    CollisionBody *body;
    Hit *hits;
    VehicleGroup *group;
    SquadActionTask *controller;
    TaskCallback callback;
    TaskCallback draw_callback;
    TaskCallback *actions, *states;
    struct SoundEffect *sound;
};

static inline void start_vehicle_motion(Vehicle *v, int motion)
{
    v->motion = v->motions[motion];
    v->frame = 0;
    ++v->started;
}

static inline void start_vehicle_overlay(Vehicle *v, int motion,
                                         Motion **overlay)
{
    v->motion = v->motions[motion];
    v->overlay = *overlay;
    v->frame = 0;
    ++v->started;
    v->overlay_frame = 0;
}

/* advance the fire clip and its overlay. the fire clip holds its last frame
 * while the member has ENEMY_ATTACK_REQUEST. once the request is clear, the
 * clip's end moves the member to VEHICLE_ANIM_FINISH */
static inline void advance_vehicle_fire(Vehicle *v)
{
    if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP) &&
        !(v->point.flags & ENEMY_ATTACK_REQUEST)) {
        v->state = VEHICLE_ANIM_FINISH;
    }
    if (v->overlay &&
        advance_motion(v->overlay, &v->overlay_frame, 1, MOTION_CLAMP)) {
        v->overlay = 0;
    }
}

static inline void signal_vehicle_ready(Vehicle *v)
{
    if (!v->started) {
        start_vehicle_motion(v, VEHICLE_CLIP_READY);
    } else if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
        v->point.flags |= VEHICLE_READY_TO_FIRE;
    }
}

static inline void finish_vehicle_motion(Vehicle *v, int motion)
{
    if (!v->started) {
        start_vehicle_motion(v, motion);
    } else if (advance_motion(v->motion, &v->frame, 1, MOTION_CLAMP)) {
        v->state = VEHICLE_ANIM_IDLE;
    }
}

static inline void steer_vehicle(Vehicle *v, int left, int right)
{
    int angle;

    advance_vehicle_fire(v);
    angle = signed_angle_difference(v->point.rotation.y, v->yaw_before_aim);
    if (!angle) {
        v->turn = 0;
        v->turn_frame = 0;
    } else if (angle > 0) {
        v->turn = v->motions[left];
        advance_motion(v->turn, &v->turn_frame, 1, MOTION_LOOP);
    } else {
        v->turn = v->motions[right];
        advance_motion(v->turn, &v->turn_frame, 1, MOTION_LOOP);
    }
}

/* save the member's yaw in yaw_before_aim. the fire states compare it with the
 * new yaw to pick a turn clip. while the member or its EnemyTask has
 * ENEMY_ATTACK_REQUEST, turn the member toward the skater. each call turns it
 * by at most the group's angle_limit */
void update_vehicle_aim(Vehicle *v);

#define VEHICLE(task) ((Vehicle *)(task))

#endif

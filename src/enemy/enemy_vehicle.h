/* the vehicle groups, types ENEMY_POLICE_CAR_SQUAD to
 * ENEMY_KILLER_SEDAN_SQUAD. a group's members are Vehicle tasks, which aim
 * and fire. its parts are VehiclePart tasks, the cars and models placed
 * beside them */
#ifndef JGR_ENEMY_VEHICLE_H
#define JGR_ENEMY_VEHICLE_H

#include "enemy/action_timing.h"
#include "collision/body_model.h"

enum { VEHICLE_AIM_STEP = 0x1555 }; /* 30 degrees, in 1/65536 turns */

/* VehicleGroup.state. update_vehicle_group runs the state's callback once a
 * tick */
enum {
    VEHICLE_GROUP_START,
    VEHICLE_GROUP_WAIT_FOR_MEMBERS,
    VEHICLE_GROUP_WAIT_FOR_TARGET,
    VEHICLE_GROUP_AIM,
    VEHICLE_GROUP_RESET,
    VEHICLE_GROUP_STOP,
    /* @bug no tick runs this state. while the group's EnemyTask has
     * ENEMY_STOP_REQUEST, update_vehicle_group sets VEHICLE_GROUP_STOP again
     * each tick. a stopped group departs only by vehicle_group_stop's
     * ENEMY_HIDDEN test, never once its parts have all departed */
    VEHICLE_GROUP_WAIT_FOR_PARTS,
    VEHICLE_GROUP_STATE_COUNT
};

enum {
    VEHICLE_ACTION_START,
    VEHICLE_ACTION_WAIT,
    VEHICLE_ACTION_TRACK_YAW,
    VEHICLE_ACTION_LOAD_TIMING,
    VEHICLE_ACTION_TRACK_TARGET,
    VEHICLE_ACTION_CLEAR_AIM,
    VEHICLE_ACTION_COUNT
};

enum {
    VEHICLE_ANIM_IDLE,
    VEHICLE_ANIM_READY,
    VEHICLE_ANIM_FIRE,
    VEHICLE_ANIM_FINISH,
    VEHICLE_ANIM_COUNT
};

/* indexes into a member's motions. the FRONT clips are the police's. a
 * police member plays them in place of the plain ones while facing is set */
enum {
    VEHICLE_CLIP_TILT = 2,
    VEHICLE_CLIP_IDLE = 9,
    VEHICLE_CLIP_IDLE_TURN = 10,
    VEHICLE_CLIP_READY = 26,
    VEHICLE_CLIP_FIRE,
    VEHICLE_CLIP_FINISH,
    VEHICLE_CLIP_FRONT_READY,
    VEHICLE_CLIP_FRONT_FIRE,
    VEHICLE_CLIP_FRONT_FINISH,
    VEHICLE_CLIP_TURN_RIGHT = 33,
    VEHICLE_CLIP_TURN_LEFT,
    VEHICLE_CLIP_FRONT_TURN_RIGHT,
    VEHICLE_CLIP_FRONT_TURN_LEFT
};

enum {
    RIOT_POLICE_VEHICLE_CLIP_FIRE = 28,
    RIOT_POLICE_VEHICLE_CLIP_FINISH = 30,
    RIOT_POLICE_VEHICLE_CLIP_TURN_RIGHT = 34,
    RIOT_POLICE_VEHICLE_CLIP_TURN_LEFT = 35,
    KILLER_VEHICLE_CLIP_FIRE = 27,
    KILLER_VEHICLE_CLIP_FINISH = 28,
    KILLER_VEHICLE_CLIP_TURN_RIGHT = 31,
    KILLER_VEHICLE_CLIP_TURN_LEFT = 32,
    PARACHUTIST_VEHICLE_CLIP_IDLE = 25,
    PARACHUTIST_VEHICLE_CLIP_FIRE = 30
};

/* bits that vehicle groups add to EnemyFlags. VEHICLE_GROUP_AIMING marks
 * the group's EnemyTask while the group aims. VEHICLE_PART_CULLED marks a
 * member or part that its last draw culled. nothing reads either. a
 * member's VEHICLE_ANIM_READY callback sets VEHICLE_READY_TO_FIRE, and the
 * member fires only while it is set */
enum {
    VEHICLE_GROUP_AIMING = 0x20000,
    VEHICLE_PART_CULLED = 0x10000,
    VEHICLE_READY_TO_FIRE = 0x40000
};

enum {
    VEHICLE_SFX_WAKE_A = 0,
    VEHICLE_SFX_WAKE_B = 1,
    VEHICLE_SFX_AIM = 6,
    VEHICLE_SFX_FIRE = 11,
    RIOT_POLICE_VEHICLE_SFX_FIRE = 0x1000c,
    KILLER_VEHICLE_SFX_WAKE_A = 0x30000,
    KILLER_VEHICLE_SFX_WAKE_B = 0x30001,
    KILLER_VEHICLE_SFX_AIM = 0x30002,
    KILLER_VEHICLE_SFX_FIRE = 0x30008,
    PARACHUTIST_VEHICLE_SFX_WAKE_A = 0x70000,
    PARACHUTIST_VEHICLE_SFX_WAKE_B = 0x70001,
    PARACHUTIST_VEHICLE_SFX_AIM = 0x70003,
    PARACHUTIST_VEHICLE_SFX_FIRE = 0x7000d,
    PARACHUTIST_VEHICLE_SFX_AIRBORNE = 0x7000e
};

/* near_range, middle_range and far_range are the camera depths that
 * set_enemy_detail_fade takes as near, start and end. angle_limit is the most a
 * member turns in a tick, in 1/65536 turns */
typedef struct {
    float near_range, middle_range, far_range;
    int angle_limit;
} VehicleRanges;

/* indexed by VehicleGroup.state. no state reaches the null entry past
 * VEHICLE_GROUP_WAIT_FOR_PARTS */
extern TaskCallback vehicle_group_states[VEHICLE_GROUP_STATE_COUNT + 1];

extern VehicleRanges vehicle_ranges, riot_police_vehicle_ranges;
extern VehicleRanges killer_vehicle_ranges, parachutist_vehicle_ranges;
extern EnemyActionTiming vehicle_timing, riot_police_vehicle_timing;
extern EnemyActionTiming killer_vehicle_timing, parachutist_vehicle_timing;

/* a squad's two points on its members' joint 9. draw_vehicle draws the
 * overlay at the first point, facing away from the second */
extern JointPoints *vehicle_joint_targets, *riot_police_vehicle_targets;
extern JointPoints *killer_vehicle_targets, *parachutist_vehicle_targets;

extern BoundingSphere vehicle_bounds, riot_police_vehicle_bounds,
    parachutist_vehicle_bounds;
/* trail points for the police group's parts, a pair for each trail. a part
 * with VehicleSpawn.part 1, the patrol car, draws one trail from
 * vehicle_trail_offsets. any other part draws two, from the front and rear
 * pairs */
extern Vec3 vehicle_trail_offsets[], vehicle_front_trail_offsets[],
    vehicle_rear_trail_offsets[];

/* the riot police's copies of the three pairs above, with the same
 * values */
extern Vec3 riot_police_vehicle_trail_offsets[];
extern Vec3 riot_police_vehicle_front_trail_offsets[];
extern Vec3 riot_police_vehicle_rear_trail_offsets[];

/* indexed by a member's action and by its state. each tick until the
 * member departs, update_vehicle runs its action. animate_vehicle then runs
 * its state's callback unless the member is hidden */
extern TaskCallback vehicle_actions[VEHICLE_ACTION_COUNT];
extern TaskCallback vehicle_state_callbacks[VEHICLE_ANIM_COUNT];
extern TaskCallback riot_police_vehicle_actions[VEHICLE_ACTION_COUNT];
extern TaskCallback riot_police_vehicle_state_callbacks[VEHICLE_ANIM_COUNT];
extern TaskCallback killer_vehicle_actions[VEHICLE_ACTION_COUNT];
extern TaskCallback killer_vehicle_state_callbacks[VEHICLE_ANIM_COUNT];
extern TaskCallback parachutist_vehicle_actions[VEHICLE_ACTION_COUNT];
extern TaskCallback parachutist_vehicle_state_callbacks[VEHICLE_ANIM_COUNT];

void vehicle_action_start(Task *);
void vehicle_action_wait(Task *);
void vehicle_action_track_yaw(Task *);
void vehicle_action_load_timing(Task *);
void vehicle_action_track_target(Task *);
void vehicle_clear_aim(Task *);
void vehicle_motion_idle(Task *);

/* all but parachutist_vehicle_motion_fire play
 * PARACHUTIST_VEHICLE_CLIP_IDLE */
void parachutist_vehicle_motion_idle(Task *);
void parachutist_vehicle_motion_ready(Task *);
void parachutist_vehicle_motion_fire(Task *);
void parachutist_vehicle_motion_finish(Task *);

void riot_police_vehicle_motion_ready(Task *);
void riot_police_vehicle_motion_fire(Task *);
void riot_police_vehicle_motion_finish(Task *);

void killer_vehicle_motion_ready(Task *);
void killer_vehicle_motion_fire(Task *);
void killer_vehicle_motion_finish(Task *);

/* the riot police's VEHICLE_ACTION_LOAD_TIMING and
 * VEHICLE_ACTION_TRACK_TARGET. a volley's first shot takes a random
 * create_member_effect target mode, 0 to 2. each later shot takes the next,
 * from 2 back to 0 */
void riot_police_vehicle_aim(Task *);
void riot_police_vehicle_fire(Task *);

void vehicle_group_start(Task *);
void vehicle_group_wait_for_members(Task *);
void vehicle_group_wait_for_target(Task *);
void vehicle_group_aim(Task *);
void vehicle_group_reset(Task *);
void vehicle_group_stop(Task *);
void vehicle_group_wait_for_parts(Task *);

/* the police group's state callbacks */
void vehicle_motion_ready(Task *);
void vehicle_motion_fire(Task *);
void vehicle_motion_finish(Task *);

#endif

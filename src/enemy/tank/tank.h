#ifndef JGR_TANK_H
#define JGR_TANK_H

#include "enemy/enemy_resources.h"
#include "enemy/enemy_group.h"
#include "enemy/tank/part.h"

enum TankState {
    TANK_START,
    TANK_WAIT_FOR_MOTION,
    TANK_MOVE,
    TANK_TRACK_TARGET,
    TANK_WAIT_FOR_SHOT_ANIMATION,
    TANK_BRAKE,
    TANK_TURN,
    TANK_RETURN_TO_HEADING
};

/* tank->animation is one of the first eight, and tank->overlay one of the
 * last four. animate_tank runs the tank_motion_steps entry of each, but
 * none for TANK_ANIM_NO_OVERLAY, whose entry is null. nothing sets
 * TANK_ANIM_TURN_START: tank_brake starts a turn at TANK_ANIM_TURN_LOOP */
enum TankAnimation {
    TANK_ANIM_IDLE,
    TANK_ANIM_START,
    TANK_ANIM_MOVING,
    TANK_ANIM_BRAKE,
    TANK_ANIM_TURN_START,
    TANK_ANIM_TURN_LOOP,
    TANK_ANIM_TURN_END,
    TANK_ANIM_FIRE,
    TANK_ANIM_NO_OVERLAY,
    TANK_ANIM_OVERLAY_ENTER,
    TANK_ANIM_OVERLAY_LOOP,
    TANK_ANIM_OVERLAY_EXIT
};

/* the number of TankAnimation values, one tank_motion_steps entry each */
#define TANK_ANIM_COUNT 12

/* how many corners a tank stands on, each with a probe below it */
#define TANK_CORNERS 4

/* bits of tank->point.flags. a group that turns in place sets
 * TANK_TURN_REQUEST on each of its tanks. the group then waits until every
 * tank has cleared it. a tank clears it after it has braked and turned
 * toward the group's heading */
enum TankFlags {
    TANK_CULLED = 0x10000,
    TANK_TURN_REQUEST = 0x20000,
    TANK_TRACK_JOINT = 0x40000
};

/* 135 degrees. tank_track_target turns the barrel toward a target up to this
 * far off the hull's heading. it turns the hull toward one farther off */
#define TANK_AIM_LIMIT 0x6000
#define TANK_SFX_FIRE 0xa0000

enum TankClip {
    TANK_CLIP_FIRE = 0,
    TANK_CLIP_BARREL_POSITIVE = 2,
    TANK_CLIP_BARREL_NEGATIVE = 3,
    TANK_CLIP_MOVE = 5,
    TANK_CLIP_START = 7,
    TANK_CLIP_OVERLAY_ENTER = 8,
    TANK_CLIP_OVERLAY_LOOP = 9,
    TANK_CLIP_OVERLAY_EXIT = 10,
    TANK_CLIP_BRAKE = 11,
    TANK_CLIP_TURN_A_ENTER = 12,
    TANK_CLIP_TURN_A_LOOP = 13,
    TANK_CLIP_TURN_A_EXIT = 14,
    TANK_CLIP_TURN_B_ENTER = 15,
    TANK_CLIP_TURN_B_LOOP = 16,
    TANK_CLIP_TURN_B_EXIT = 17,
    TANK_CLIP_IDLE = 18,
    TANK_CLIP_LAYER = 19
};

typedef struct TankGroup TankGroup;

/* setup_tank_group makes column tanks, which follow their TankGroup's route
 * in formation. setup_tank_vehicles makes stationary tanks, which stay at
 * their placements and turn only to aim */
typedef struct {
    Task task;
    ChainPoint point;
    /* a stationary tank's group is a VehicleGroup, whose enemy lies where a
     * TankGroup's owner does. a stationary tank reads only group->owner */
    TankGroup *group;
    Vec3 center;
    unsigned short state, started, overlay_started;
    unsigned short animation, overlay, previous_animation;
    float corner_speed[TANK_CORNERS];
    /* tank_start writes 0 here, and nothing reads it */
    float unused_value;
    int reserved;
    /* the barrel's yaw off the hull. pose_tank_barrel poses the barrel at it */
    int barrel_yaw;
    int turn_speed;
    Vec3 corners[TANK_CORNERS];
    int turn_negative;
    Vec3 barrel_points[2];
    Angles barrel_rotation;
    float fade;
    Vec3 target;
    int steering_step;
    /* the skater's position at the last two updates that stored it, newest
     * first. a stationary tank stores it every update, and a column tank
     * only while it isn't hidden */
    Vec3 player_position, previous_player_position;
    TextureList *textures;
    Model *model, *lod_model, *shadow;
    TextureList *first_textures;
    Model *first_model;
    TextureList *second_textures;
    Model *second_model;
    Motion *motion, *layer, *unused_motion, *pose;
    Motion *first, *second, *overlay_motion;
    float frame, layer_frame, unused_frame;
    unsigned parity;
    float first_frame, second_frame, overlay_frame;
    Segment *segments[TANK_CORNERS];
    Hit *segment_hits[TANK_CORNERS];
    CollisionBody *body;
    Hit *hits;
    CollisionGroup *collision;
    TankPart *part;
    SoundEffect *sound, *shot_sound;
} Tank;

typedef void (*TankAction)(Tank *tank);

/* the point on joint 1 where sync_tank_part places the tank's part. all
 * tanks sample it into one buffer, which holds the point the last tank
 * sampled */
extern JointPoints *tank_part_mount;
extern BoundingSphere tank_bounds;
extern TankAction tank_motion_steps[TANK_ANIM_COUNT];

/* init_tank allocates the pose, four probe segments, a body and a collision
 * group. destroy_tank frees them and the task's effect ID */
void init_tank(Tank *tank);
void destroy_tank(Tank *tank);
void update_tank(Tank *tank);
void draw_tank(Tank *tank);
void animate_tank(Tank *tank);
void pose_tank_barrel(Tank *tank);

/* steer a column tank toward point.goal. update_tank_group moves the goal to
 * the tank's place in the formation each update */
void move_tank(Tank *tank);
void advance_tank(Tank *tank, int angle);
void target_tank(Tank *tank);
/* check_tank_contacts registers a probe under each corner for the next
 * update to read. read_tank_contacts sets each corner of a moving tank on
 * its probe's hit. a corner without a hit moves by its corner_speed,
 * capped at 0. that speed then loses gravity, down to -terminal_speed. the
 * tank's position and rotation then come from the four corners */
void read_tank_contacts(Tank *tank);
void check_tank_contacts(Tank *tank);
void register_tank_stationary_collision(Tank *tank);
void spawn_tank_part(Tank *tank);
void sync_tank_part(Tank *tank);
void adjust_tank_speed(Tank *tank);

void tank_motion_idle(Tank *tank);
void tank_motion_start(Tank *tank);
void tank_motion_moving(Tank *tank);
void tank_motion_brake(Tank *tank);
void tank_motion_turn_start(Tank *tank);
void tank_motion_turn_loop(Tank *tank);
void tank_motion_turn_end(Tank *tank);
void tank_motion_fire(Tank *tank);
void tank_motion_overlay_enter(Tank *tank);
void tank_motion_overlay_loop(Tank *tank);
void tank_motion_overlay_exit(Tank *tank);

/* tank_actions holds a column tank's step for each state.
 * tank_stationary_actions holds a stationary tank's, up to
 * TANK_WAIT_FOR_SHOT_ANIMATION, with tank_reset at TANK_START and
 * tank_resume at TANK_MOVE. a stationary tank never enters
 * TANK_WAIT_FOR_MOTION, whose step is null, or a state past the table's end */
extern TankAction tank_actions[], tank_stationary_actions[];

/* a column tank waits in TANK_WAIT_FOR_MOTION until its group clears
 * ENEMY_WAIT_PATH on it */
void tank_start(Tank *tank);
void tank_wait_for_motion(Tank *tank);
void tank_move(Tank *tank);
void tank_track_target(Tank *tank);
void tank_wait_for_shot_animation(Tank *tank);
void tank_brake(Tank *tank);
void tank_turn(Tank *tank);
void tank_return_to_heading(Tank *tank);

void tank_reset(Tank *tank);
void tank_resume(Tank *tank);

/* the corners in the tank's own space. advance_tank transforms them about
 * tank->center into tank->corners. read_tank_contacts heads the tank toward
 * corners 0 and 1 */
extern Vec3 tank_corners[TANK_CORNERS];
extern NinjaMaterial tank_material, tank_stationary_material,
    tank_detail_material;

/* two points on joint 2, which target_tank samples into the tank's
 * barrel_points after pointing dst there. barrel_rotation points from the
 * second to the first, where shots and the detail models start */
extern JointPoints *tank_barrel_targets;

#endif

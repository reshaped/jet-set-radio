#ifndef JGR_ENEMY_MEMBER_H
#define JGR_ENEMY_MEMBER_H

#include "enemy/squad/enemy_squad.h"

/* a member's state indexes its actions. a squad's table may replace any of
 * these handlers. a squad's own states follow MEMBER_HIT_REVERSE */
enum MemberAction {
    MEMBER_START,
    MEMBER_WAIT,
    MEMBER_WAKE,
    MEMBER_MOVE,
    MEMBER_JUMP,
    MEMBER_AIRBORNE,
    MEMBER_FALL,
    MEMBER_RELEASE_GRAB,
    MEMBER_APPROACH,
    MEMBER_DECELERATE,
    MEMBER_SLIDE_FORWARD_A,
    MEMBER_SLIDE_FORWARD_B,
    MEMBER_RECOVER_FORWARD,
    MEMBER_SLIDE_REVERSE_A,
    MEMBER_SLIDE_REVERSE_B,
    MEMBER_RECOVER_REVERSE,
    MEMBER_CHECK_GRAB,
    MEMBER_HIT_FORWARD,
    MEMBER_HIT_REVERSE
};

enum MemberAnimation {
    MEMBER_ANIM_IDLE,
    MEMBER_ANIM_STRIDE,
    MEMBER_ANIM_SLOW,
    MEMBER_ANIM_STOP,
    MEMBER_ANIM_JUMP,
    MEMBER_ANIM_START_GRAB,
    MEMBER_ANIM_HOLD_GRAB,
    MEMBER_ANIM_RELEASE_GRAB,
    MEMBER_ANIM_WAIT,
    MEMBER_ANIM_WAKE,
    MEMBER_ANIM_SLIDE_FORWARD_A,
    MEMBER_ANIM_SLIDE_FORWARD_B,
    MEMBER_ANIM_RECOVER_FORWARD,
    MEMBER_ANIM_SLIDE_REVERSE_A,
    MEMBER_ANIM_SLIDE_REVERSE_B,
    MEMBER_ANIM_RECOVER_REVERSE,
    MEMBER_ANIM_ENTER_ACTION,
    MEMBER_ANIM_LOOP_SELECTED_ACTION,
    MEMBER_ANIM_HIT_FORWARD,
    MEMBER_ANIM_HIT_REVERSE
};

/* slots of a member's motions. a bank holds (Motion *)-1 in the slot of a
 * clip it lacks */
#define MEMBER_CLIP_WAKE 0
#define MEMBER_CLIP_TILT 2
#define MEMBER_CLIP_RECOVER_REVERSE 4
#define MEMBER_CLIP_RECOVER_FORWARD 5
#define MEMBER_CLIP_FAST_STRIDE 7
#define MEMBER_CLIP_SLOW 8
#define MEMBER_CLIP_WAIT 9
#define MEMBER_CLIP_WAIT_OVERLAY 10
#define MEMBER_CLIP_IDLE 11
#define MEMBER_CLIP_JUMP 12
#define MEMBER_CLIP_START_GRAB 13
#define MEMBER_CLIP_HOLD_GRAB 14
#define MEMBER_CLIP_RELEASE_GRAB 15
#define MEMBER_CLIP_SLIDE_REVERSE_A 16
#define MEMBER_CLIP_SLIDE_REVERSE_B 17
#define MEMBER_CLIP_SLIDE_FORWARD_A 18
#define MEMBER_CLIP_SLIDE_FORWARD_B 19
#define MEMBER_CLIP_STOP 20
#define MEMBER_CLIP_ACTION 21
#define MEMBER_CLIP_FIRST_SLOT_ACTION 22
#define MEMBER_CLIP_STRIDE 23
#define MEMBER_CLIP_CLOSE_OVERLAY 24

enum MemberFlags {
    /* pause_squad and pause_guard_on_timeout set this bit on each
     * member, under the name SQUAD_TIMED_BRAKE */
    MEMBER_BRAKE_REQUEST = 0x10000,
    MEMBER_CULLED = 0x40000,
    MEMBER_RECOVERING = 0x1000000,
    MEMBER_ATTACHED = 0x2000000,
    MEMBER_GRABBING = 0x4000000,
    MEMBER_CLOSE_TO_PLAYER = 0x8000000,
    MEMBER_ON_ACTOR = 0x10000000
};

#define MEMBER_PROBES 3

typedef struct {
    Task task;
    ChainPoint point;
    int state, reserved_state;
    Vec3 next_position, previous;
    int saved_yaw;
    float vertical_speed, jump_speed;
    int action_timer;
    float probe_speed[MEMBER_PROBES];
    Vec3 normal;
    /* each squad's own actions give these their meaning */
    int action_data[5];
    Vec3 probe_position[MEMBER_PROBES];
    int reserved_probes[3];
    JointPoints **targets;
    Vec3 direction;
    Vec3 *turn_offsets;
    float grab_distance;
    /* the slot this member holds in the skater's attackers and probes, or -1 */
    int grab_slot;
    int air_entries_left;
    Vec3 *action_offsets;
    float *action_ranges;
    int turn_angle;
    int previous_yaw, previous_player_state;
    float arrival_distance;
    int turn, aim_blocked, detour_ticks;
    Vec3 detour_position;
    int turn_side, idle_ticks;
    TextureList *textures;
    Model *model;
    Model *alternate_model;
    TextureList *effect_texture;
    Model *effect_model, *shadow;
    Motion **motions;
    Motion *base, *blend, *overlay;
    Motion *motion, *secondary;
    Motion *effect_motion;
    float frame, blend_frame, overlay_frame;
    float effect_frame, action_frame, weight, fade_weight;
    int started, animation, previous_animation;
    float stride_frame;
    float stride_weight;
    Segment *segment;
    Hit *hits;
    Segment *probe[MEMBER_PROBES];
    Hit *probe_hits[MEMBER_PROBES];
    CollisionBody *body, *alternate, *extra;
    Hit *body_hits;
    CollisionGroup *collision;
    Hit *collision_hits;
    SquadTask *group;
    TaskCallback register_collision, before_draw;
    TaskCallback *actions, *animations;
    SoundEffect *sound, *sound_b;
} EnemyMember;

#define MEMBER(t) ((EnemyMember *)(t))

/* move the member to next_position, on the floor its segment hit last tick.
 * without a floor it falls. an attached member stands on its probes instead. a
 * grabbing or hidden member stays put */
void resolve_member_ground(Task *task);
void register_member_collision(Task *task);
float move_member_towards_target(Task *task);
float move_airborne_member(Task *task);
void turn_enemy_member(Task *task);
int member_touches_player(Task *task);
void adjust_member_speed(Task *task, float speed);
void start_member_jump(Task *task);
void check_member_contact(Task *task);
void separate_enemy_members(Task *task);
void resolve_member_probes(Task *task);
/* move next_position to the action offset of the grab slot. the member's matrix
 * must be current. a segment from the old next_position probes the way */
void register_member_action_segment(Task *task);
/* consume the hits of register_member_action_segment. it returns 1, to end the
 * grab, if the first hit has tag 28 or 29. it returns 0 otherwise */
int resolve_member_grab_obstacle(Task *task);
int try_member_grab(Task *task, PairHit *pair);
void advance_member_stride(Task *task);
void handle_member_player_hits(Task *task);

void init_police(Task *);
void destroy_enemy_member(Task *);
void update_enemy_member(Task *);
void draw_enemy_member(Task *);
/* run the step of the member's animation, from its start if the animation
 * changed. the pose goes to frame 0 of the member's motion */
void animate_enemy_member(Task *);
/* add the bank's tilt clip at the frame for the member's pitch. a slot that is
 * null or (Motion *)-1 means no tilt clip */
void tilt_enemy_member(Task *);

#endif

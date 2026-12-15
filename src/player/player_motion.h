#ifndef JGR_PLAYER_MOTION_H
#define JGR_PLAYER_MOTION_H

/* an action, as Player.motion holds it: an index into player_actions. while
 * Player.alternate_tricks is set, player_action reads the pair's alternate */
enum PlayerActionId {
    ACTION_IDLE = 0,
    ACTION_SKATE_RESET = 1,
    ACTION_IDLE_WAIT = 2,
    ACTION_IDLE_LONG = 3,
    ACTION_COAST = 4,
    ACTION_FOLLOW_TURN = 5,
    ACTION_SKATE = 6,
    ACTION_SPRINT = 7,
    ACTION_SURFACE_RUN = 8,
    ACTION_SLOPE_REVERSE = 9,
    ACTION_SLOPE_FORWARD = 10,
    ACTION_BRAKE_RELEASE = 11,
    ACTION_BRAKE_TURN = 12,
    ACTION_BRAKE_SLOW = 13,
    ACTION_BRAKE_FAST = 14,
    ACTION_QUICK_TURN = 15,
    ACTION_BRAKE_REVERSE = 16,
    ACTION_SPIN_JUMP = 17,
    ACTION_SPIN_DESCENT = 18,
    ACTION_TIME_UP = 19,
    ACTION_DEFEAT = 20,
    ACTION_STAGE_CLEAR = 21,

    /* six grind groups of four actions: the grind, then its jump, spin and
     * descent */
    ACTION_GRIND_A = 22,
    ACTION_GRIND_A_JUMP = 23,
    ACTION_GRIND_A_SPIN = 24,
    ACTION_GRIND_A_DESCENT = 25,
    ACTION_GRIND_B = 26,
    ACTION_GRIND_B_JUMP = 27,
    ACTION_GRIND_B_SPIN = 28,
    ACTION_GRIND_B_DESCENT = 29,
    ACTION_GRIND_C = 30,
    ACTION_GRIND_C_JUMP = 31,
    ACTION_GRIND_C_SPIN = 32,
    ACTION_GRIND_C_DESCENT = 33,
    ACTION_GRIND_D = 34,
    ACTION_GRIND_D_JUMP = 35,
    ACTION_GRIND_D_SPIN = 36,
    ACTION_GRIND_D_DESCENT = 37,
    ACTION_GRIND_E = 38,
    ACTION_GRIND_E_JUMP = 39,
    ACTION_GRIND_E_SPIN = 40,
    ACTION_GRIND_E_DESCENT = 41,
    ACTION_GRIND_F = 42,
    ACTION_GRIND_F_JUMP = 43,
    ACTION_GRIND_F_SPIN = 44,
    ACTION_GRIND_F_DESCENT = 45,

    /* a wall ride takes the A set while Player.wall_side is set, and the B
     * set otherwise */
    ACTION_WALL_A = 46,
    ACTION_WALL_A_DROP = 47,
    ACTION_WALL_A_JUMP = 48,
    ACTION_WALL_A_SPIN = 49,
    ACTION_WALL_A_DESCENT = 50,
    ACTION_WALL_B = 51,
    ACTION_WALL_B_DROP = 52,
    ACTION_WALL_B_JUMP = 53,
    ACTION_WALL_B_SPIN = 54,
    ACTION_WALL_B_DESCENT = 55,

    ACTION_AIR_TRICK_A = 56,
    ACTION_AIR_TRICK_B = 57,
    ACTION_SURFACE_TRICK_A = 58,
    ACTION_SURFACE_TRICK_B = 59,
    ACTION_DOUBLE_AIR_A = 60,
    ACTION_DOUBLE_AIR_B = 61,

    ACTION_JUMP_FAST = 62,
    ACTION_DESCEND_FAST = 63,
    ACTION_LAND_HARD = 64,
    ACTION_JUMP_MEDIUM = 65,
    ACTION_DESCEND_MEDIUM = 66,
    ACTION_LAND_MEDIUM = 67,
    ACTION_JUMP_SLOW = 68,
    ACTION_DESCEND_SLOW = 69,
    ACTION_LAND_SOFT = 70,
    ACTION_JUMP_STILL = 71,
    ACTION_DESCEND_STILL = 72,
    ACTION_FALL = 74,
    ACTION_LAND_DROP = 75,
    ACTION_LONG_FALL = 76,
    ACTION_FALL_DAMAGE = 77,
    ACTION_LAND_BRAKE = 78,

    ACTION_HIT_BACK = 79,
    ACTION_BRAKE_STAGGER_BACK = 80,
    ACTION_BRAKE_STAGGER_FORWARD = 81,
    ACTION_STAGGER_FORWARD = 82,
    ACTION_STAGGER_REVERSE = 83,
    ACTION_LAUNCH_BACK = 84,
    ACTION_FALL_BACK = 85,
    ACTION_LAND_BACK = 86,
    ACTION_LAUNCH_FORWARD = 87,
    ACTION_FALL_FORWARD = 88,
    ACTION_LAND_FORWARD = 89,
    ACTION_RESPAWN_FALL = 90,
    ACTION_RESPAWN_LAND = 91,
    ACTION_AIR_HIT = 92,
    ACTION_AIR_BUMP_LEFT = 93,
    ACTION_AIR_BUMP_RIGHT = 94,
    ACTION_GROUND_HIT = 95,
    ACTION_GROUND_BUMP_LEFT = 96,
    ACTION_GROUND_BUMP_RIGHT = 97,
    ACTION_KNOCKDOWN = 98,
    ACTION_RECOVER_IDLE = 99,
    ACTION_RECOVER_MOVE = 100,
    ACTION_RECOVER_FINISH = 101,

    ACTION_SPRAY_MISS_A = 132,
    ACTION_SPRAY_MISS_B = 133,
    ACTION_COUNT = 134
};

enum PlayerPoseMode {
    POSE_PLAY = 0,
    POSE_SLOPE = 1,
    POSE_STANCE = 2,
    POSE_SKATE = 3,
    POSE_SPRINT = 4,
    POSE_COAST_STEEP = 5,
    POSE_TRANSITION = 6,
    POSE_CLAMPED = 7,
    POSE_SURFACE_TURN = 8,
    POSE_SURFACE_STRIDE = 9
};

enum PoseTransitionPhase { POSE_FIRST = 0, POSE_BLENDING = 1, POSE_NEXT = 2 };

enum PoseBlendCurve { BLEND_LINEAR = 0, BLEND_EASE_OUT = 1, BLEND_EASE_IN = 2 };

/* a clip: an index into player_motion_choices, whose entry names the motion
 * player_motion returns */
enum PlayerClip {
    CLIP_SKATE_SLOW = 0,
    CLIP_SKATE_MEDIUM = 1,
    CLIP_SKATE_FAST = 2,
    CLIP_SKATE_TOP = 3,
    CLIP_LEAN_NEGATIVE = 4,
    CLIP_LEAN_NEGATIVE_FAST = 5,
    CLIP_LEAN_POSITIVE = 6,
    CLIP_LEAN_POSITIVE_FAST = 7,
    CLIP_BOOST = 8,
    CLIP_COAST_FLAT = 13,
    CLIP_COAST_STEEP = 14,
    CLIP_STANCE = 17,
    CLIP_SKATE_ALT = 58,
    CLIP_COAST_ALT = 61,
    CLIP_STANCE_ALT = 62,
    CLIP_SURFACE_TURN = 91,
    CLIP_SURFACE_STRIDE = 92,
    CLIP_INITIAL_POSE = 112,
    CLIP_HIT_SEQUENCE = 157,
    CLIP_HIT_TRAIL = 158,
    CLIP_HELD = 159,
    CLIP_SPRAY_FORWARD = 160,
    CLIP_SPRAY_LOW = 161,
    CLIP_SPRAY_HIGH = 162,
    CLIP_SPRAY_BACK_LEFT = 163,
    CLIP_SPRAY_BACK_RIGHT = 164,
    CLIP_SPRAY_LEFT = 165,
    CLIP_SPRAY_RIGHT = 166,
    CLIP_COUNT = 170
};

enum PlayerMotionFlags {
    PLAYER_MOTION_GRIND = 0x01,
    PLAYER_MOTION_SHORT_TRAIL = 0x02,
    PLAYER_MOTION_STREAK = 0x08,
    PLAYER_MOTION_TRAIL_A = 0x10,
    PLAYER_MOTION_TRAIL_B = 0x20,
    PLAYER_MOTION_RIBBON = 0x40,
    PLAYER_MOTION_SPRAY = 0x80,
    PLAYER_MOTION_STROKE_PROGRESS = 0x100
};

/* a clip's entry. normal and alternate index Player.motion_table. below
 * stats->health_step health, player_motion returns alternate unless it is
 * negative. a nonzero clamp holds the clip at its last frame, where 0 loops
 * it. flags are PlayerMotionFlags */
typedef struct {
    int normal, alternate;
    int clamp;
    unsigned flags;
} PlayerMotion;

enum PlayerActionFlags {
    ACTION_KEEP_FRAME = 0x1,
    ACTION_RESET_POSE_ON_EXIT = 0x2,
    ACTION_ALT_TRICKS_ON_ENTER = 0x4,
    ACTION_ALT_TRICKS_ON_EXIT = 0x8,
    ACTION_NORMAL_TRICKS_ON_ENTER = 0x10,
    ACTION_NORMAL_TRICKS_ON_EXIT = 0x20,
    ACTION_REVERSE_SPEED = 0x40,
    ACTION_STAGGER_BACK = 0x100
};

/* motion and next_motion are clips. in POSE_TRANSITION, a next_motion of -1
 * sets Player.motion_done once motion ends. the action's pose gains
 * blend_step of weight over the last action's each tick, up to 1. the linear
 * weight of next_motion's clip gains transition_step each tick. the
 * PoseBlendCurve in transition shapes it */
typedef struct {
    int mode; /* a PlayerPoseMode */
    float speed; /* clip frames a tick */
    int motion, next_motion;
    float blend_step;
    int transition;
    float transition_step;
    unsigned flags; /* PlayerActionFlags */
} PlayerAction;

typedef struct {
    PlayerAction normal, alternate;
} PlayerActionPair;

enum AuxiliaryMotion { AUX_HURT, AUX_STAGE_CLEAR, AUX_SKATING, AUX_COUNT };

typedef struct {
    int index, clamp;
} MotionChoice;

/* a byte for each of a stride's STRIDE_FRAMES frames, for the left foot and
 * the right. update_player_motion plays a footfall where either foot's byte
 * turns from 0 to 1. player_frame_tracks serves the skating and sprint
 * strides, player_frame_tracks_alt POSE_SURFACE_TURN, and the one track of
 * player_frame_track POSE_SURFACE_STRIDE */
enum { STRIDE_FRAMES = 28 };
extern unsigned char player_frame_tracks[2][STRIDE_FRAMES];
extern unsigned char player_frame_tracks_alt[2][STRIDE_FRAMES];
extern unsigned char player_frame_track[STRIDE_FRAMES];

/* each AuxiliaryMotion's index into Player.aux_motions, and its clamp */
extern MotionChoice player_aux_motion_choices[AUX_COUNT];

extern PlayerMotion player_motion_choices[];
extern PlayerActionPair player_actions[];

enum { GRIND_GROUP_COUNT = 6 };

/* the first action of each grind group, which enter_grind picks at random */
extern int player_action_bases[GRIND_GROUP_COUNT];

/* the pairs random_air_action, random_surface_trick and random_double_air pick
 * from, by the index each scores */
extern int air_action_ids[2], surface_air_action_ids[2],
    double_air_action_ids[2];

#endif

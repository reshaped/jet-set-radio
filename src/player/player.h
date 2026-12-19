/* the skater task, and what its movement, pose and graffiti code share */
#ifndef JGR_PLAYER_H
#define JGR_PLAYER_H

#include "task/task.h"
#include "motion/vec3.h"
#include "motion/motion.h"
#include "player/player_motion.h"
#include "player/skater.h"
#include "textures/texture.h"
#include "player/player_view.h"
#include "collision/bodies.h"
#include "collision/follow.h"
#include "collision/geometry.h"
#include "collision/respawn.h"

typedef struct Player Player;

enum {
    GRAFFITI_CAMERA_COUNT = 24,
    GRAFFITI_CAMERA_MASK = (1 << GRAFFITI_CAMERA_COUNT) - 1
};

/* indexes of Player.points, the attachment points update_player_points takes
 * from the pose each tick, in world space */
enum PlayerPoint {
    PLAYER_POINT_TRAIL_LEFT_A = 4,
    PLAYER_POINT_TRAIL_LEFT_B = 5,
    PLAYER_POINT_TRAIL_RIGHT_A = 6,
    PLAYER_POINT_TRAIL_RIGHT_B = 7,
    PLAYER_POINT_SPRAY_START = 16,
    PLAYER_POINT_SPRAY_END = 17,
    PLAYER_POINT_EFFECT = 18,
    PLAYER_POINT_GRIND_A = 19,
    PLAYER_POINT_GRIND_B = 20,
    PLAYER_POINT_SKATE_A = 21,
    PLAYER_POINT_SKATE_B = 22,
    PLAYER_POINT_PROBE_A = 23,
    PLAYER_POINT_PROBE_B = 24,
    PLAYER_POINT_PROBE_C = 25,
    PLAYER_POINT_HIT_START = 26,
    PLAYER_POINT_HIT_END = 27,
    PLAYER_POINT_VOICE = 28,
    PLAYER_POINT_COUNT = 30
};

/* Player.state, which the movement code sets and other tasks read */
enum PlayerState {
    PLAYER_STATE_IDLE = 0,
    PLAYER_STATE_SKATE,
    PLAYER_STATE_AIR,
    PLAYER_STATE_GRIND,
    PLAYER_STATE_WALL_RIDE,
    PLAYER_STATE_GRAFFITI,
    PLAYER_STATE_STAGGER,
    PLAYER_STATE_HIT,
    PLAYER_STATE_KNOCKDOWN,
    PLAYER_STATE_RECOVERY,
    PLAYER_STATE_STAGE_CLEAR,
    PLAYER_STATE_FINISH
};

/* player_resume's resume: which of player_resume_initializers sets the
 * skater up to skate again */
enum PlayerResume {
    RESUME_RESET_IDLE = 0,
    RESUME_FINISH_IDLE = 1,
    RESUME_LAND_HARD = 2,
    RESUME_LAND_MEDIUM = 3,
    RESUME_LAND_SOFT = 4,
    RESUME_BUMP_LEFT = 5,
    RESUME_BUMP_RIGHT = 6,
    RESUME_RESET_SKATE = 7,
    RESUME_LAND_DROP = 8,
    RESUME_LAND_BRAKE = 9,
    RESUME_COUNT = 10
};

/* Player.training_move. a later move in the same tick replaces an earlier
 * one, as TRAINING_AIR_SPIN replaces its takeoff's TRAINING_JUMP */
enum TrainingMove {
    TRAINING_NONE = 0,
    TRAINING_SKATE = 1,
    TRAINING_SKATE_STRAIGHT = 2,
    TRAINING_BOOST = 3,
    TRAINING_BRAKE = 4,
    TRAINING_JUMP = 5,
    TRAINING_FAST_JUMP = 6,
    TRAINING_LAND_HIGHER = 7,
    TRAINING_GRIND = 8,
    TRAINING_FAST_GRIND = 9,
    TRAINING_GRIND_JUMP = 10,
    TRAINING_GRIND_TRICK = 11,
    TRAINING_WALL_RIDE = 12,
    TRAINING_SURFACE_JUMP = 13,
    TRAINING_QUICK_TURN = 14,
    TRAINING_AIR_SPIN = 15
};

enum PlayerFlags {
    PLAYER_HAS_TARGET = 1 << 0,
    PLAYER_FINISH_ON_TAG = 1 << 1,
    PLAYER_WAIT_FOR_INTRO = 1 << 2,
    PLAYER_WAIT_FOR_INPUT = 1 << 3,
    PLAYER_SECONDARY = 1 << 4,
    PLAYER_CREATE_VIEW = 1 << 5,
    PLAYER_ACTIVE_VIEW = 1 << 6,
    PLAYER_COLLECT_SPRAY = 1 << 8,
    PLAYER_LOAD_OVERLAY = 1 << 9,
    PLAYER_COLLECT_HEALTH = 1 << 10,
    PLAYER_COLLECT_GRAFFITI = 1 << 11,
    PLAYER_VIBRATION = 1 << 12,
    PLAYER_HIDE_SCORE = 1 << 13,
    PLAYER_START_FULL = 1 << 14,
    PLAYER_ALT_GROUP_STROKE = 1 << 15,
    PLAYER_DISABLE_SPRAY = 1 << 16,
    PLAYER_FORCE_FAR_MODEL = 1 << 17
};

/* bits of InputRecord.buttons, from a pad or a recorded sequence */
enum {
    PLAYER_BUTTON_A = 1,
    PLAYER_BUTTON_B = 2,
    PLAYER_BUTTON_L = 4,
    PLAYER_BUTTON_R = 8
};

/* parent is the skater's input task. player_button_held returns 0 for a null
 * parent, and so does the port's player_button_pressed */
/* @bug the original's player_button_pressed reads through parent before its
 * null test, so it requires a parent */
int player_button_held(Task *parent, int mask);
int player_button_pressed(Task *parent, int mask);

/* player_stick_angle is the stick's direction as a game angle: 0 is up and
 * ANGLE_QUARTER_TURN right. player_stick_length is its length, from 0 to 1.
 * both are 0 for a null parent */
int player_stick_angle(Task *parent);
float player_stick_length(Task *parent);

/* Player.view_action, the view the skater asks of its camera */
enum {
    PLAYER_VIEW_CHASE = 0,
    PLAYER_VIEW_RESPAWN = 1,
    PLAYER_VIEW_GRAFFITI = 2,
    PLAYER_VIEW_WALL = 3,
    PLAYER_VIEW_GRIND = 4,
    PLAYER_VIEW_LOW = 5,
    PLAYER_VIEW_HIGH = 6,
    PLAYER_VIEW_FINISH = 8,
    PLAYER_VIEW_DEFEAT = 9
};

typedef struct {
    Vec3 first, second;
    Vec3 upper, lower;
    Vec3 extent;
    unsigned mask, type;
} PlayerBounds;

/* the movement tuning every skater shares. nothing reads reserved_grind */
typedef struct {
    int hit_ticks;
    int attacker_damage_interval, hazard_hit_interval;
    float release_brake_speed, release_brake_ticks, fast_turn_brake_ticks;
    float speed_steps[3][2];
    float reverse_turn_brake_ticks, stop_ticks, surface_exit_brake_ticks;
    unsigned idle_delay, long_idle_delay;
    int jump_turn_step, jump_turn_limit;
    float jump_turn_scale;
    int grind_turn_step, grind_turn_limit;
    float grind_turn_scale;
    int wall_turn_step, wall_turn_limit;
    float wall_turn_scale;
    float positive_slope_limit, negative_slope_limit;
    float grind_speed_limit;
    int grind_flat_angle;
    float grind_drag, grind_slow_speed, grind_slow_drag;
    int grind_down_angle;
    float grind_acceleration;
    int grind_up_angle;
    float grind_brake;
    int reserved_grind, wall_ticks;
    float grind_score_distance;
    float wall_score_distance;
    float contact_speed;
    int contact_angle, slide_angle;
    float bump_speed_scale, rebound_speed, slow_contact_speed,
        wall_deflect_speed;
    int wall_align_angle, wall_deflect_angle;
    float air_speed_scale, rebound_scale;
    float wall_impact_speed;
    float brake_ticks;
    float stagger_brake_ticks;
    int wall_entry_angle, wall_follow_angle, follow_angle_limit, boost_ticks;
    float boost_acceleration_scale;
    Vec3 follow_offset;
} HitSettings;

/* indexes of HitStats.damage, the health each kind of hit costs */
enum PlayerDamage {
    DAMAGE_CONTACT = 0,
    DAMAGE_HELD = 1,
    DAMAGE_HEAVY = 2,
    DAMAGE_SEQUENCE = 3,
    DAMAGE_TRAIL = 4,
    DAMAGE_KNOCKDOWN = 5,
    DAMAGE_BLAST = 6,
    DAMAGE_LANDING = 7,
    DAMAGE_STAGGER = 8,
    DAMAGE_RESPAWN = 9,
    DAMAGE_COUNT = 10
};

enum PlayerBoundsIndex {
    BOUNDS_GROUND = 0,
    BOUNDS_GROUND_ALT = 1,
    BOUNDS_AIR = 2,
    BOUNDS_GRIND = 3,
    BOUNDS_WALL = 4,
    BOUNDS_COUNT = 5
};

/* one skater's tuning. nothing reads reserved_speed or reserved_jump */
typedef struct {
    int max_health, frames, graffiti_type, spray_capacity;
    float recovery, decay, fast_decay;
    int health_step;
    int damage[DAMAGE_COUNT];
    float skate_speed, sprint_speed, timed_skate_speed, timed_sprint_speed;
    float restrained_speed, restrained_sprint_speed, reserved_speed,
        acceleration_step;
    float speed_limit;
    float sprint_coast_scale;
    struct {
        int angle;
        float speed;
    } grades[4];
    float surface_turn_speed;
    int slow_surface_turn_step, fast_surface_turn_step;
    int turn_angle;
    /* the next four pairs are turn rates, each a base and a scale. a rate
     * is base + scale * (1 - |speed| / speed_limit). sprint_turn[0] is the
     * sprint's base and sprint_turn[1] its scale. the surface_* pairs apply
     * on a hit_tag_10 surface */
    float sprint_turn[2];
    float turn_base, turn_scale;
    float surface_sprint_turn_base, surface_sprint_turn_scale,
        surface_turn_base, surface_turn_scale;
    float jump_height;
    unsigned jump_ticks;
    float air_speed_scale;
    float slope_drag, air_speed_limit, slope_limit;
    float gravity_scale, rise_fraction;
    int min_rise_ticks;
    float fall_speed_limit, air_min_speed, air_brake;
    int held_rise_ticks;
    float stagger_height;
    int stagger_ticks;
    float min_surface_jump_speed, reserved_jump;
    float trail_speed_8;
    int surface_jump_angle;
    float trail_speed;
    int air_turn_start, air_turn_step, air_turn_limit;
    float contact_radius;
    float wall_radius, wall_reach;
    PlayerBounds bounds[BOUNDS_COUNT];
} HitStats;

/* the ticks stick_angles and stick_lengths keep: 0.3 s at 30 ticks a
 * second, 0.28 s at 25 */
#ifdef JGR_PAL50
#define STICK_HISTORY 7
#else
#define STICK_HISTORY 9
#endif

struct Player {
    Task task;
    void (*update)(Player *player);
    int state, flags;
    int motion; /* a PlayerActionId */
    int character, view_action, recenter_view;
    HitSettings *settings;
    HitStats *stats;
    int just_spawned, finish_motion_done;
    unsigned spawn_ticks;
    int reset_view, stage_view;
    int hit_stun_active, defeated;
    unsigned voice_bank, effect_bank;
    int model_variant;

    Vec3 position;
    Vec3 previous_position, velocity;
#if defined(__MWERKS__) || defined(__GNUC__)
    union {
        float speed;
        unsigned speed_bits;
    };
#else
    float speed;
#endif
    float contact_speed_limit, vertical_speed, rise_gravity, gravity;
    int air_timer;
    int jump_held;
    int ground_ticks;
    float wall_height;
    float air_peak_y;
    float floor_height;
    int right_trigger_held;
    int boost_timer;
    int boost_cooldown;
    float speed_pose_weight;

    int impulse_angle;
    float impulse_speed, impulse_decay;
    int resume_action_override;
    int wall_side;
    int has_edge;
    Plane wall_plane;
    Vec3 edge, edge_direction;
    int air_trick_active;
    int air_spin_active;
    int angle;
    int angle_x, angle_z;
    int heading_grade, primary_tag;
    float turn_motion_rate;
    int slope_angle, surface_slope, surface_heading;
    int secondary_tag;

    /* [0] is this tick's stick and [i] the stick i ticks before. an angle is
     * the view's angle less the stick's, a direction in world space */
    int stick_angles[STICK_HISTORY];
    float stick_lengths[STICK_HISTORY];
    float lean;
    int alternate_tricks, grind_stance;
    int grind_group, grind_stop_timer, grind_ended;
    int voice_timer;
    int grind_yaw_offset, slope_drag_active;
    int grind_trick_window;
    /* the airborne action whose descent update_player_air_motion plays at the
     * apex, unless a trick is on */
    int air_motion;
    int air_motion_phase, air_tilt;
    float acceleration;
    int braking, turn_lockout, finish_brake_motion, contact_brake_latched;
    int hit_angle;
    float slope_pose_weight;
    int hit_lock, reserved_hit;
    float fade;
    int surface_jump;
    Plane ground_plane;
    int reserved_surface, wall_heading, surface_jump_turn[2];

    int marker_visible, marker_animated;
    struct TargetState *stage_target;
    TextureList *stage_target_textures;
    float target_frame;
    struct TargetState *target;
    int graffiti_type;
    int graffiti_group;
    unsigned stroke_index, stroke_count;
    int spray_state;
    int can_spray, target_group;
    int spraying, group_spray;
    float spray_frame;
    Vec3 target_center, target_normal;
    int spray_motion;
    int effect_camera;
    float effect_matrix[4][4];
    int target_volume;
    unsigned used_cameras, camera_index;
    int camera_order[GRAFFITI_CAMERA_COUNT];
    int prompt_task, last_point_task;
    int graffiti_sequence, gesture_index, graffiti_bonus;
    int gesture_angle;
    float gesture_length;
    int gesture_state, gesture_reset;
    Vec3 graffiti_point;
    int custom_camera;
    Vec3 camera_position, camera_target;
    int camera_fov;
    float camera_duration;
    float stroke_progress;
    float inverse_motion_frames;
    int spray_count, spray_capacity;

    int combo;
    float combo_distance;
    int quick_turn_timer;
    int *grinds, *alternate_grinds, *air, *alternate_air;
    Vec3 reserved_position, air_position;

    Segment *sweep_probe;
    Hit *sweep_hits;
    Vec3 previous_probe_position;
    Segment *extension_probe;
    Hit *extension_hits;
    Segment *edge_probe;
    Hit *edge_hits;
    Vec3 ground_points[3];
    Segment *ground_probes[3];
    Hit *ground_probe_hits[3];
    Vec3 probe_offsets[3];
    Segment *offset_probes[3];
    Hit *offset_hits[3];
    CollisionGroup *collision_group;
    Hit *hits;
    Vec3 contact_points[3];
    Capsule *capsules[3];
    Hit *secondary_hits[2];
    CollisionBody *body;
    Hit *body_hits;
    int follow_disabled, follow_turn_locked, follow_angle;
    Vec3 follow_position, follow_probe;
    PlayerFollow *follow;
    int hazard_hit_cooldown;
    PlayerRespawn *respawn;
    PlayerRespawn active_respawn;
    int respawn_timer;
    Segment *water_probe;
    Hit *water_hits;
    int in_water;
    Vec3 ground_point;

    /* [0] of each set is for skating and [1] for spraying. model, far_model,
     * textures and far_textures hold the ones in use */
    TextureList *textures;
    TextureList *far_textures;
    Model *model;
    Model *far_model;
    Model *overlay_model;
    TextureList *texture_sets[2], *far_texture_sets[2];
    Model *model_sets[2], *far_model_sets[2];

    Motion *action_pose, *previous_pose, *current_pose, *overlay_pose;
    Motion *extra_poses[4];
    float motion_frame, motion_weight;
    int head_on_contact;
    float blend_step;
    int motion_done;
    float motion_progress;
    int idle_ticks, action_motion;
    unsigned action_motion_flags;
    int overlay_locked;
    int duration;
    int overlay_ticks; /* ticks left before the overlay fades out */
    int overlay_motion;
    float overlay_frame, overlay_weight;
    float extra_frame, extra_weight;
    Motion **motion_table;
    struct CollisionModel *collision_model, *collision_sets[2];
    int previous_action, transition_phase;
    float transition_weight, transition_frame;

    /* trigger is a stage challenge's current step, or null, in a list ending
     * with a TRIGGER_END step. unless trigger_result is null, *trigger_result
     * becomes 1 at TRIGGER_END and 2 on a failure. nothing adds to
     * trigger_time */
    struct TriggerStep **trigger;
    float trigger_distance, trigger_time;
    int *trigger_result;

    int aux_motion, previous_aux_motion;
    float aux_frame;
    float joint_matrix[4][4];
    Model *aux_model;
    TextureList *aux_textures;
    Motion **aux_motions;
    Angles body_angles;
#if defined(__MWERKS__) || defined(__GNUC__)
    union {
        Vec3 points[PLAYER_POINT_COUNT];
        struct {
            Vec3 joint_points[18], effect_position;
            Vec3 skate_effect_points[9], voice_position, last_joint_point;
        };
    };
#else
    Vec3 points[PLAYER_POINT_COUNT];
#endif
    Vec3 probes[3];
    Task *attackers[3];
    struct StagePlane *contact;
    Vec3 position_delta, collision_offset;
    Vec3 push;
    Vec3 probe_delta;

    PlayerView *view;
    Vec3 upper_position;
    TriggerRegion *next_view_region, *view_region;
    int raise_camera_on_drop, reverse_air_tilt;
    float effect_timer;
    Task *grind_loop_sound, *spray_loop_sound;
    int spray_point_active;

    int hit_timer, secondary_timer, attacker_damage_timer;
    float recovery;
    int health_flash_timer;

    /* clear_player_events clears the training_ fields each tick, while
     * event_distance and event_time add up across ticks */
    int training_move;
    int training_recenter, training_pickup, training_group_spray;
    int training_final_stroke;
    float event_distance, event_time;
    int event_angle, stage_progress;
    int health;
    int max_health;
    unsigned short random_seed;
};

/* the PlayerAction for action, a PlayerActionId. it is the alternate entry
 * while player->alternate_tricks is set, and its motion is a PlayerClip */
PlayerAction *player_action(Player *player, int action);

/* clip is a PlayerClip. player_motion gives its Motion, or its low-health one
 * when health is below stats->health_step and the clip has one */
Motion *player_motion(Player *player, int clip);
int player_motion_clamp(int clip);
unsigned player_motion_flags(int clip);
/* the clip's length in ticks */
float player_motion_ticks(Player *player, int clip);

/* an L press at player->target, with a can left and no attacker, sprays it and
 * uses a can. for a group target with a nonzero point_count it sprays nothing
 * and returns 1. update_resumed_player then starts the target's gestures.
 * try_player_spray returns 0 otherwise */
int try_player_spray(Player *player);

/* the number of taken slots in player->attackers. an enemy starting a grab
 * takes its slot with (Task *)1 before it attaches */
int count_player_attackers(Player *player);

/* collect this tick's pickups, even while hit_timer runs, then return the
 * PlayerHit to react to. *slot gets the first part hit's direction and
 * *strength its fastest contact's speed. either may be null, and a part hit
 * sets them even when check_player_hit returns PLAYER_HIT_NONE. effects 0
 * starts no hit effect or voice */
int check_player_hit(Player *player, int *slot, float *strength, int effects);
/* move the skater out of the surfaces its capsules hit. first filters the hits
 * in secondary_hits[0] by tag, and second those in secondary_hits[1]. the
 * skater moves vertically off tag 11, then horizontally off the tags of
 * secondary_hit_tags. along each normal it moves radius plus the deepest hit's
 * depth, and normals close to parallel count once. resolve_player_capsules
 * returns the number of horizontal normals */
unsigned resolve_player_capsules(Player *player, int *first, int *second,
                                 float radius);

/* set vertical_speed and rise_gravity for a rise of height in rise ticks. set
 * gravity for a fall of height in fall ticks. neither count may be 0 */
void player_set_jump(Player *player, float height, unsigned rise,
                     unsigned fall);

/* set gravity for a fall of stats->jump_height in ticks, and vertical_speed
 * to 0. unused_height goes unread, and ticks must not be 0 */
void player_set_fall(Player *player, float unused_height, unsigned ticks);

/* a number below range, which must not be 0. each call advances
 * player->random_seed */
int player_random(Player *player, unsigned range);
/* whether tags, a list ended by a negative tag, holds tag */
int has_contact_tag(int tag, int *tags);

/* play sound from the skater's voice_bank or effect_bank, in a task under the
 * skater. neither plays during attract playback or with every sound task
 * taken. queue_player_sound plays nothing above 8 from effect bank 5 */
void queue_player_voice(Player *player, int sound);
void queue_player_sound(Player *player, int sound);

/* reset_player_combo ends the combo unpaid, and finish_player_combo shows and
 * credits its combo_bonus first. clear_trick_names removes the trick names
 * shown and leaves player->combo. none acts during attract playback or under
 * PLAYER_HIDE_SCORE */
void reset_player_combo(Player *player);
void clear_trick_names(Player *player);
void finish_player_combo(Player *player);

/* start the popups that show a trick's name and credit its points. kind is a
 * TrickKind, and index picks the name from kind's table. the spin, turn and
 * wall ride tables hold one name each. the trick counts in player->combo unless
 * it is a TRICK_TURN. nothing happens during attract playback or under
 * PLAYER_HIDE_SCORE */
void award_trick(Player *player, int index, int kind);

/* the sphere draw_player_command tests before it draws, as draw_player does
 * for a secondary skater: a radius of PLAYER_CULL_RADIUS about the skater's
 * origin. the test fails where the origin lies deeper than
 * PLAYER_DRAW_DISTANCE */
#define PLAYER_CULL_RADIUS 25.0F
#define PLAYER_DRAW_DISTANCE 1000.0F

void update_player(Player *player);
void draw_player(Player *player);
void destroy_player(Player *player);
#if defined(DREAMCAST) && SHINE_SCENERY
/* Finish the primary skater's shadow once the stage has drawn. */
void draw_deferred_player_shadow(void);
#endif

/* hand control back to skating. resume is a PlayerResume, whose entry in
 * player_resume_initializers sets the skater up */
void player_resume(Player *player, int resume);

/* update_player_events tests this tick's training_ fields against the active
 * training lesson. update_player calls clear_player_events before the
 * movement callback sets them, and update_player_events after */
void clear_player_events(Player *player);
void update_player_events(Player *player);

/* inside the current step's fail volumes, check_trigger_failure fails the
 * challenge. inside its volumes, update_player_grind_trigger and
 * update_player_air_trigger add to a distance step's distance. each advances
 * the step once it is met */
void check_trigger_failure(Player *player);
void update_player_grind_trigger(Player *player);
void update_player_air_trigger(Player *player);

/* inside the current step's volumes, check_player_graffiti_trigger
 * advances a graffiti step. skip_player_graffiti_trigger advances it without
 * testing for TRIGGER_END, which check_trigger_success tests later */
void check_player_graffiti_trigger(Player *player);
void skip_player_graffiti_trigger(Player *player);
void check_trigger_success(Player *player);

/* each acts inside the current step's volumes, and advances a step of
 * its kind. check_player_jump_trigger also advances an air trick step while
 * air_trick_active is set, and fails that step otherwise */
void check_player_quick_turn_trigger(Player *player);
void check_player_jump_trigger(Player *player);
void check_player_ground_trigger(Player *player);

/* Bezier control points for BLEND_EASE_OUT and BLEND_EASE_IN. the curve at the
 * transition's weight gives the blend weight in x. nothing reads its y and z */
extern Vec3 player_ease_out[11], player_ease_in[11];

/* player->stats points at skater_settings[player->character], and
 * player->settings at player_settings */
extern HitStats *skater_settings[SKATER_COUNT];
extern HitSettings player_settings;

#endif

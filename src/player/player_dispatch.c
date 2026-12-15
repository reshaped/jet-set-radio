#include "player/player_movement.h"
#include "draw/player_digits.h"
#include "camera/view_commands.h"
#include "player/player_hits.h"

int stage2_group6_reserved = 0;

MotionChoice player_aux_motion_choices[AUX_COUNT] = {
    {0, MOTION_LOOP}, {1, MOTION_CLAMP}, {2, MOTION_LOOP}};

/* draw_player_digits' two quads: the ones digit right of the origin, and the
 * tens digit left of it. u and v place a quad's corners within one cell of
 * the digit sheet */
Vec3 player_digit_right[4] = {{0, 0, 0}, {3, 0, 0}, {0, 6, 0}, {3, 6, 0}};
Vec3 player_digit_left[4] = {{-3, 0, 0}, {0, 0, 0}, {-3, 6, 0}, {0, 6, 0}};
float player_digit_u[4] = {0, 0.25F, 0, 0.25F};
float player_digit_v[4] = {0, 0, 0.32F, 0.32F};

/* set_player_air_state's flags, a row for each PlayerTakeoff under its name */
unsigned player_state_flags[TAKEOFF_COUNT] = {
    /* TAKEOFF_GROUND_JUMP */
    AIR_JUMP | AIR_TRICK | AIR_ADJUST_SPEED | AIR_JUMP_TURN | AIR_TILT |
        AIR_CHECK_TRIGGERS | AIR_PUSH,
    /* TAKEOFF_WALL_JUMP */
    AIR_JUMP | AIR_TRICK | AIR_ADJUST_SPEED | AIR_WALL | AIR_TILT |
        AIR_CHECK_TRIGGERS | AIR_WALL_TURN | AIR_PUSH,
    /* TAKEOFF_GRIND_JUMP */
    AIR_JUMP | AIR_TRICK | AIR_ADJUST_SPEED | AIR_TILT | AIR_CHECK_TRIGGERS |
        AIR_GRIND_TURN | AIR_PUSH,
    /* TAKEOFF_SURFACE_JUMP */
    AIR_SURFACE_JUMP | AIR_CHECK_TRIGGERS | AIR_PUSH,
    /* TAKEOFF_GROUND_FALL */
    AIR_FALL | AIR_TILT,
    /* TAKEOFF_WALL_DROP */
    AIR_FALL | AIR_WALL | AIR_TILT,
    /* TAKEOFF_GRIND_FALL */
    AIR_FALL | AIR_TILT,
    /* TAKEOFF_WALL_IMPACT */
    AIR_LOCKED_FALL | AIR_WALL | AIR_TILT,
    /* TAKEOFF_GRIND_STOP */
    AIR_LOCKED_FALL | AIR_GRIND_OFFSET | AIR_STOP | AIR_TILT};

/* update_player_air's tables, by PlayerHit and by PlayerContact */
HitHandler player_air_hit_handlers[PLAYER_HIT_COUNT] = {
    0,
    player_air_hit_secondary,
    player_air_hit_contact,
    player_air_hit_contact,
    player_air_hit_contact,
    player_air_hit_heavy,
    player_air_hit_sequence,
    player_air_hit_blast,
    player_air_hit_trail,
    player_air_hit_knockdown,
    player_air_hit_trio};

ActionHandler player_air_actions[CONTACT_COUNT] = {
    player_air_continue,
    player_air_continue_alt,
    player_air_bump_left,
    player_air_bump_right,
    player_air_rebound_reverse,
    player_air_stagger_fall_reverse,
    player_air_rebound_forward,
    player_air_stagger_fall_forward,
    player_air_land,
    player_air_land,
    player_air_land,
    player_air_land,
    player_air_stagger_reverse,
    player_air_stagger_reverse_damage,
    player_air_stagger_reverse,
    player_air_stagger_forward,
    player_air_stagger_forward_damage,
    player_air_stagger_forward,
    player_air_enter_wall_ride,
    player_air_enter_grind};

/* update_wall_ride's tables, by PlayerHit and by PlayerContact. no hit has a
 * handler */
HitHandler player_wall_hit_handlers[PLAYER_HIT_COUNT] = {0};

ActionHandler player_wall_actions[CONTACT_COUNT] = {
    player_wall_drop,     player_wall_fall,       player_wall_fall,
    player_wall_fall,     player_wall_fall,       player_wall_fall,
    player_wall_fall,     player_wall_fall,       player_wall_land,
    player_wall_land,     player_wall_land,       player_wall_land,
    player_wall_land,     player_wall_land,       player_wall_land,
    player_wall_land,     player_wall_land,       player_wall_land,
    player_wall_continue, player_wall_enter_grind};

int player_actions_reserved = 0;

Vec3 player_camera_offset = {0, 18, 30};

/* the lens of the wall, turn, low and high views: 75 degrees */
enum { VIEW_LENS = 0x3555 };

Vec3 player_view_wall_offset = {0, 20, 25};
int player_view_wall_fov = VIEW_LENS;
Vec3 player_view_grind_offset = {0, 25, 25};
int player_view_grind_fov = VIEW_LENS;
Vec3 player_view_low_offset = {0, 10, 30};
int player_view_low_fov = VIEW_LENS;
Vec3 player_view_high_offset = {0, 25, 25};
int player_view_high_fov = VIEW_LENS;

Vec3 player_camera_target_offset = {0, VIEW_TARGET_HEIGHT, 0};
int player_camera_reserved[3] = {0};

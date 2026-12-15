#ifndef JGR_PLAYER_MOVEMENT_H
#define JGR_PLAYER_MOVEMENT_H

#include "player/player.h"

/* a row of player_state_flags, as set_player_air_state takes it */
enum PlayerTakeoff {
    TAKEOFF_GROUND_JUMP = 0,
    TAKEOFF_WALL_JUMP = 1,
    TAKEOFF_GRIND_JUMP = 2,
    TAKEOFF_SURFACE_JUMP = 3,
    TAKEOFF_GROUND_FALL = 4,
    TAKEOFF_WALL_DROP = 5,
    TAKEOFF_GRIND_FALL = 6,
    TAKEOFF_WALL_IMPACT = 7,
    TAKEOFF_GRIND_STOP = 8,
    TAKEOFF_COUNT = 9
};

/* the bits of a player_state_flags row. each row has one of AIR_JUMP,
 * AIR_SURFACE_JUMP, AIR_FALL and AIR_LOCKED_FALL, which sets the arc and the
 * first action. the other bits adjust the takeoff */
enum TakeoffFlags {
    AIR_JUMP = 0x0001,
    AIR_FALL = 0x0002,
    AIR_LOCKED_FALL = 0x0004,
    AIR_SURFACE_JUMP = 0x0008,
    AIR_TRICK = 0x0010,
    AIR_ADJUST_SPEED = 0x0020,
    AIR_JUMP_TURN = 0x0040,
    AIR_WALL = 0x0080,
    AIR_GRIND_OFFSET = 0x0100,
    AIR_STOP = 0x0200,
    AIR_TILT = 0x0400,
    AIR_CHECK_TRIGGERS = 0x0800,
    AIR_GRIND_TURN = 0x1000,
    AIR_WALL_TURN = 0x2000,
    AIR_PUSH = 0x4000
};

/* Player.air_motion_phase, which update_player_air_motion advances. a jump
 * rises, then descends from its apex. it falls from 17 decimetres below its
 * peak, or a surface jump from below its takeoff. a step off an edge starts at
 * AIR_STEPPED_OFF. either fall turns into AIR_LONG_FALL past 56 decimetres
 * below the peak */
enum AirMotionPhase {
    AIR_RISING = 0,
    AIR_STEPPED_OFF = 1,
    AIR_DESCENDING = 2,
    AIR_FALLING = 3,
    AIR_LONG_FALL = 4
};

/* set_player_air_state puts the skater in the air by takeoff's row of
 * player_state_flags. update_player_air becomes its update */
extern unsigned player_state_flags[TAKEOFF_COUNT];
void set_player_air_state(Player *player, int takeoff);
void update_player_air(Player *player);

/* the entries of player_air_actions, update_player_air's table by
 * PlayerContact. player_air_continue_alt takes CONTACT_AIR_SLIDE, and
 * player_air_land CONTACT_GROUND to CONTACT_BUMP_RIGHT. an air bump plays as
 * an overlay, and the skater flies on */
void player_air_continue(Player *player, int action);
void player_air_continue_alt(Player *player, int action);
void player_air_bump_left(Player *player, int action);
void player_air_bump_right(Player *player, int action);
void player_air_rebound_reverse(Player *player, int action);
void player_air_stagger_fall_reverse(Player *player, int action);
void player_air_rebound_forward(Player *player, int action);
void player_air_stagger_fall_forward(Player *player, int action);
void player_air_land(Player *player, int action);
void player_air_enter_wall_ride(Player *player, int action);
void player_air_enter_grind(Player *player, int action);
void player_air_stagger_reverse(Player *player, int action);
void player_air_stagger_reverse_damage(Player *player, int action);
void player_air_stagger_forward(Player *player, int action);
void player_air_stagger_forward_damage(Player *player, int action);

/* enter_wall_ride starts a wall ride on the side Player.wall_side holds. the
 * rest are the entries of player_wall_actions, the ride's table by
 * PlayerContact. player_wall_continue rides on until A is pressed or
 * settings->wall_ticks run out */
void enter_wall_ride(Player *player);
void player_wall_drop(Player *player, int action);
void player_wall_land(Player *player, int action);
void player_wall_fall(Player *player, int action);
void player_wall_continue(Player *player, int action);
void player_wall_enter_grind(Player *player, int action);

/* apply flags, a row of player_state_flags, and register the first flight
 * sweep */
void player_apply_state_flags(Player *player, unsigned flags);

/* advance the flight a tick by Player.air_motion_phase, and steer it by the
 * stick. letting go of A ends the rise once stats->min_rise_ticks have
 * passed, unless a trick is on. a trick keeps its action past the apex */
void update_player_air_motion(Player *player, int action);

/* the takeoff's steering, which player_apply_state_flags runs by its bits.
 * player_adjust_air_speed scales the speed by stats->air_speed_scale, within
 * air_speed_limit either way. a skater slower than air_min_speed, with the
 * stick past a fifth, gains up to air_min_speed */
void player_adjust_air_speed(Player *player);
/* turn the heading once toward the stick, pushed past STICK_HALF. each reads
 * its own fields of Player.settings: jump_turn_, grind_turn_ or
 * wall_turn_. each scales player_stick_turn by its _scale. it passes over a
 * turn past its _limit, and turns at most its _step. player_grind_turn
 * serves AIR_GRIND_TURN, and player_wall_turn turns only one way, by
 * Player.wall_side */
void player_jump_turn(Player *player);
void player_grind_turn(Player *player);
void player_wall_turn(Player *player);

/* enter_grind starts a grind in a random group. the rest are update_grind's
 * table by PlayerContact. continue_grind takes CONTACT_GRIND, leave_grind
 * CONTACT_AIR and resume_from_grind CONTACT_GROUND. interrupt_grind takes the
 * rest and ends the combo, which a jump keeps */
void enter_grind(Player *player);
void resume_from_grind(Player *player, int action);
void leave_grind(Player *player, int action);
void continue_grind(Player *player, int action);
void interrupt_grind(Player *player, int action);

/* steer, brake and accelerate the skater on the ground for a tick. too_far,
 * from follow_moving_target, doubles the skate and sprint speed limits.
 * special goes unread */
void update_player_movement(Player *player, int too_far, int special);

/* hand a landing skater back to the ground by action, its PlayerContact. a
 * bump lands as one, and a back contact staggers. CONTACT_GROUND and
 * CONTACT_GROUND_SLIDE take a pose by the drop from Player.air_peak_y, unless
 * resume_action_override is set. any other contact never returns. a long fall
 * lands in its first 0.6 seconds, and after them staggers with damage,
 * whatever its contact */
/* @bug player_wall_land passes on CONTACT_STAGGER_FORWARD to
 * CONTACT_HAZARD_FORWARD too. a wall ride that meets one outside a long fall
 * never returns */
void land_player(Player *player, int action);

/* zero angle_x and angle_z. air_tilt takes Player.heading_grade where the
 * skater moves up that grade, or down it under reverse_air_tilt, and 0
 * otherwise. a speed of 0 counts as moving forward */
void player_set_air_tilt(Player *player);

/* add Player.acceleration to the speed. a speed that reaches or crosses 0
 * stops there, and acceleration goes to 0 */
void player_brake(Player *player);

/* the entries of player_resume_initializers, by PlayerResume. each sets
 * Player.motion to the idle, landing, bump or skate its name gives. the
 * resets and the bumps drop the combo, and the rest bank it */
void player_resume_reset_idle(Player *player);
void player_resume_finish_idle(Player *player);
void player_resume_land_hard(Player *player);
void player_resume_land_medium(Player *player);
void player_resume_land_soft(Player *player);
void player_resume_reset_skate(Player *player);
void player_resume_land_drop(Player *player);
void player_resume_bump_left(Player *player);
void player_resume_bump_right(Player *player);
void player_resume_land_brake(Player *player);

/* the stagger entries of player_resume_moves, by PlayerContact. the brake
 * ones stagger only from about 25 km/h, and slower take ACTION_GROUND_HIT at
 * half speed */
void player_ground_stagger_reverse(Player *player);
void player_ground_stagger_reverse_damage(Player *player);
void player_ground_stagger_brake_reverse(Player *player);
void player_ground_stagger_forward(Player *player);
void player_ground_stagger_forward_damage(Player *player);
void player_ground_stagger_brake_forward(Player *player);

/* the other entries of player_resume_moves. player_ground_leave takes
 * CONTACT_AIR to CONTACT_AIR_STAGGER_FORWARD, player_ground_skate
 * CONTACT_GROUND and player_ground_slope CONTACT_GROUND_SLIDE */
void player_ground_leave(Player *player);
void player_ground_skate(Player *player);
void player_ground_slope(Player *player);
void player_ground_bump_left(Player *player);
void player_ground_bump_right(Player *player);
void player_ground_enter_wall_ride(Player *player);
void player_ground_enter_grind(Player *player);

/* stick lengths run from 0 to 1. STICK_DEAD_ZONE is the most a centered
 * stick reads, and STICK_AT_REST the most a let-go one does. most tests take
 * the stick as pushed past STICK_HALF, and as pushed all the way past
 * STICK_FULL */
#define STICK_DEAD_ZONE 0.05F
#define STICK_AT_REST 0.1F
#define STICK_HALF 0.5F
#define STICK_FULL 0.9F

/* the angle a turn rate of 1 in HitStats turns the heading a tick, about 10
 * degrees */
#define TURN_RATE_UNIT 1820.0F

/* while turn is past 5 degrees either way, ease Player.lean toward amount,
 * signed by turn. lean moves a step a tick, and amount is at most 1.
 * otherwise ease lean toward 0 */
void player_lean(Player *player, int turn, float amount);
/* fill the older entries of Player.stick_angles and stick_lengths with the
 * newest. the two hold the stick's last world headings and lengths, newest
 * first */
void reset_player_stick_history(Player *player);
/* whether the stick has swung off the heading and back. only entries pushed
 * past STICK_HALF count. the newest must point within 60 degrees of the
 * heading, but not both of the two before it. an older entry must point more
 * than stats->turn_angle off the heading. one no newer than that must point
 * within 60 degrees */
int player_quick_turn(Player *player);
/* whether the stick, past STICK_AT_REST, points more than stats->turn_angle
 * off the heading */
int player_turning(Player *player);
/* whether the stick was just let go. its newest length must be at most
 * STICK_DEAD_ZONE, and one of the two before it past STICK_HALF */
int player_stick_released(Player *player);
/* the turn from the stick's world heading to the skater's heading */
int player_stick_turn(Player *player);

/* award a trick from the skater's lists, or its alternate lists while
 * Player.alternate_tricks is set. index is the one that picked the action.
 * score_surface_trick and score_double_air read entries 2 and 3.
 * score_grind's kind follows Player.grind_stance. the last three award
 * entry 0 of their kind */
void score_grind(Player *player, int index);
void score_air(Player *player, int index);
void score_surface_trick(Player *player, int index);
void score_double_air(Player *player, int index);
void score_wall_ride(Player *player);
void score_spin(Player *player);
void score_turn(Player *player);

#endif

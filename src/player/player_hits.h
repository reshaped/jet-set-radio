#ifndef JGR_DATA_PLAYER_HITS_H
#define JGR_DATA_PLAYER_HITS_H

#include "player/player.h"
#include "collision/model.h"

/* the contact a tick's hits resolve to, as test_player_ground, test_player_air
 * and test_player_wall return it. it indexes the CONTACT_COUNT tables below */
enum PlayerContact {
    CONTACT_AIR = 0,
    CONTACT_AIR_SLIDE = 1,
    CONTACT_AIR_BUMP_LEFT = 2,
    CONTACT_AIR_BUMP_RIGHT = 3,
    CONTACT_AIR_REBOUND_BACK = 4,
    CONTACT_AIR_STAGGER_BACK = 5,
    CONTACT_AIR_REBOUND_FORWARD = 6,
    CONTACT_AIR_STAGGER_FORWARD = 7,
    CONTACT_GROUND = 8,
    CONTACT_GROUND_SLIDE = 9,
    CONTACT_BUMP_LEFT = 10,
    CONTACT_BUMP_RIGHT = 11,
    CONTACT_STAGGER_BACK = 12,
    CONTACT_DAMAGE_BACK = 13,
    CONTACT_HAZARD_BACK = 14,
    CONTACT_STAGGER_FORWARD = 15,
    CONTACT_DAMAGE_FORWARD = 16,
    CONTACT_HAZARD_FORWARD = 17,
    CONTACT_WALL_RIDE = 18,
    CONTACT_GRIND = 19,
    CONTACT_COUNT = 20
};

/* the kind of body check_player_hit found the skater hit by, which indexes
 * the HitHandler tables. a PLAYER_SECONDARY skater is hit only by other
 * skaters, as PLAYER_HIT_SECONDARY */
enum PlayerHit {
    PLAYER_HIT_NONE = 0,
    PLAYER_HIT_SECONDARY = 1,
    PLAYER_HIT_SKATER = 2,
    PLAYER_HIT_GUARD = 3,
    PLAYER_HIT_ENEMY = 4,
    PLAYER_HIT_HEAVY = 5,
    PLAYER_HIT_SEQUENCE = 6,
    PLAYER_HIT_BLAST = 7,
    PLAYER_HIT_TRAIL = 8,
    PLAYER_HIT_KNOCKDOWN = 9,
    PLAYER_HIT_TRIO = 10,
    PLAYER_HIT_COUNT = 11
};

/* the hull of a knocked-down skater, which update_player_tilted_collision and
 * update_player_scaled_collision place */
extern CollisionModel player_collision_model;

/* start vibration pattern 11, 12 or 13, unless attract playback runs or the
 * skater lacks PLAYER_VIBRATION */
void player_hit_vibration_11(Player *player);
void player_hit_vibration_12(Player *player);
void player_hit_vibration_13(Player *player);

/* a HitHandler table's entry for a PlayerHit. slot is check_player_hit's
 * reaction slot, and strength the fastest contact's speed. a nonzero return
 * means the handler has taken the skater over, and the caller's update
 * returns. a null entry lets the update go on */
typedef int (*HitHandler)(Player *player, int slot, float strength);
typedef void (*PlayerMove)(Player *player);

/* HitHandlers, each named for the PlayerHit it serves. the _contact handlers
 * serve PLAYER_HIT_SKATER, PLAYER_HIT_GUARD and PLAYER_HIT_ENEMY. they are
 * named for DAMAGE_CONTACT instead */
int player_ground_hit_secondary(Player *player, int slot, float strength);
int player_ground_hit_contact(Player *player, int slot, float strength);
int player_ground_hit_heavy(Player *player, int slot, float strength);
int player_ground_hit_sequence(Player *player, int slot, float strength);
int player_ground_hit_blast(Player *player, int slot, float strength);
int player_ground_hit_trail(Player *player, int slot, float strength);
int player_ground_hit_knockdown(Player *player, int slot, float strength);
int player_ground_hit_trio(Player *player, int slot, float strength);

/* the same for the air's tables */
int player_air_hit_secondary(Player *player, int slot, float strength);
int player_air_hit_contact(Player *player, int slot, float strength);
int player_air_hit_heavy(Player *player, int slot, float strength);
int player_air_hit_sequence(Player *player, int slot, float strength);
int player_air_hit_blast(Player *player, int slot, float strength);
int player_air_hit_trail(Player *player, int slot, float strength);
int player_air_hit_knockdown(Player *player, int slot, float strength);
int player_air_hit_trio(Player *player, int slot, float strength);

/* action is the PlayerContact that indexes the handler's table */
typedef void (*ActionHandler)(Player *player, int action);

/* update_recovery_finish's table. its last entry, past PLAYER_HIT_COUNT, is
 * null */
extern HitHandler player_hit_handlers[PLAYER_HIT_COUNT + 1];
/* update_stagger_ground's and update_stagger_air's tables, and
 * update_player_graffiti's */
extern HitHandler player_ground_hits[PLAYER_HIT_COUNT],
    player_air_hits[PLAYER_HIT_COUNT], graffiti_hits[PLAYER_HIT_COUNT];
/* update_player_air's table, and update_wall_ride's, which is all null */
extern HitHandler player_air_hit_handlers[PLAYER_HIT_COUNT],
    player_wall_hit_handlers[PLAYER_HIT_COUNT];

/* update_resumed_player's table */
extern HitHandler player_resume_hits[PLAYER_HIT_COUNT];

/* the PlayerContact tables of update_stagger_ground and update_stagger_air */
extern PlayerMove player_ground_moves[CONTACT_COUNT],
    player_air_moves[CONTACT_COUNT];
/* player_resume runs the initializer for its PlayerResume, and
 * update_resumed_player the move for its PlayerContact */
extern PlayerMove player_resume_initializers[RESUME_COUNT],
    player_resume_moves[CONTACT_COUNT];
/* the PlayerContact tables of update_player_air and update_wall_ride */
extern ActionHandler player_air_actions[CONTACT_COUNT],
    player_wall_actions[CONTACT_COUNT];

/* knock the skater down, or defeat it if Player.defeated is set. it gets up
 * once Player.recovery has run out and sweep_hits holds no hit. slot and
 * strength go unread */
void player_knockdown(Player *player, int slot, float strength);
/* take damage off Player.health, unless STAGE_NO_HEALTH is set, and end
 * the combo. health at 0 or below becomes 0 and sets Player.defeated.
 * otherwise Player.hit_timer starts again. a set voice plays a damage voice */
void damage_player(Player *player, int damage, int voice);

/* a Reaction table has an entry for each of player_impact_direction's slots.
 * each of four approaches has one for IMPACT_CENTER, IMPACT_LEFT and
 * IMPACT_RIGHT. a Reaction's result is its HitHandler's */
enum { REACTION_SLOT_COUNT = 12 };
typedef int (*Reaction)(Player *player);
typedef void (*Knockdown)(Player *player);

/* eight Reaction tables of each. a handler reads rows 0 to 3 or rows 4 to 7.
 * the skater's speed and the hit's strength pick the row */
#define REACTION_ROWS(table)                                                   \
    extern Reaction table##_0[REACTION_SLOT_COUNT],                            \
        table##_1[REACTION_SLOT_COUNT];                                        \
    extern Reaction table##_2[REACTION_SLOT_COUNT],                            \
        table##_3[REACTION_SLOT_COUNT];                                        \
    extern Reaction table##_4[REACTION_SLOT_COUNT],                            \
        table##_5[REACTION_SLOT_COUNT];                                        \
    extern Reaction table##_6[REACTION_SLOT_COUNT],                            \
        table##_7[REACTION_SLOT_COUNT]
REACTION_ROWS(play_hit_reactions);
REACTION_ROWS(ground_hit_reactions);
REACTION_ROWS(air_hit_reactions);
#undef REACTION_ROWS

/* Knockdown tables by reaction slot, a pair for each of PLAYER_HIT_HEAVY,
 * PLAYER_HIT_KNOCKDOWN and PLAYER_HIT_BLAST. the even row of each pair serves
 * the ground, and the odd row the air */
extern Knockdown knockdown_reactions_0[REACTION_SLOT_COUNT],
    knockdown_reactions_1[REACTION_SLOT_COUNT];
extern Knockdown knockdown_reactions_2[REACTION_SLOT_COUNT],
    knockdown_reactions_3[REACTION_SLOT_COUNT];
extern Knockdown knockdown_reactions_4[REACTION_SLOT_COUNT],
    knockdown_reactions_5[REACTION_SLOT_COUNT];

/* play a hit or bump action as an overlay for the length of its motion. each
 * returns 0 */
int play_ground_hit(Player *player);
int play_ground_bump_left(Player *player);
int play_ground_bump_right(Player *player);
int play_air_hit(Player *player);
int play_air_bump_left(Player *player);
int play_air_bump_right(Player *player);

/* set Player.motion to the ground hit or the left bump, halve the speed, set
 * hit_lock and return 0 */
/* @bug set_ground_bump_left_alt serves the IMPACT_RIGHT entries of
 * ground_hit_reactions, which then take the left bump */
int set_ground_hit(Player *player);
int set_ground_bump_left(Player *player);
int set_ground_bump_left_alt(Player *player);

/* react_stagger_damage and react_stagger start a reverse stagger, the first
 * with damage, and return 1. skip_ground_reaction does nothing and returns 0 */
int react_stagger_damage(Player *player);
int react_stagger(Player *player);
int skip_ground_reaction(Player *player);
/* set Player.motion to the air hit or a bump, set hit_lock and return 0.
 * set_air_hit also zeroes speed, vertical_speed and air_timer, and puts the
 * flight at AIR_DESCENDING. skip_air_reaction does nothing and returns 0 */
int set_air_hit(Player *player);
int set_air_bump_left(Player *player);
int set_air_bump_right(Player *player);
int skip_air_reaction(Player *player);

/* start a hit effect, under the HUD's task, on part of the skater whose task
 * is player_id. create_hit_sequence takes no part. none starts without the
 * HUD or a free effect ID. only create_attached_hit reads player, to set its
 * effect_timer to three tenths of a second */
void create_attached_hit(Player *player, unsigned player_id, unsigned part);
void create_billboard_hit(Player *player, unsigned player_id, unsigned part);
void create_hit_trail(Player *player, unsigned player_id, unsigned part);
void create_hit_sequence(Player *player, unsigned player_id);

/* create the skater's effect tasks as children of parent, its task. character
 * goes to the ribbon and the trails */
void create_player_effects(Task *parent, int character);

/* start a stagger: the speed brakes to zero over
 * settings->stagger_brake_ticks, and the combo ends. the reverse ones turn the
 * speed around first, and the forward ones make it point forward. the damage
 * and fall ones take DAMAGE_STAGGER. the fall ones also cut the speed to three
 * tenths and leave the ground */
void player_stagger_reverse(Player *player);
void player_stagger_reverse_damage(Player *player);
void player_stagger_brake_back(Player *player);
void player_stagger_forward(Player *player);
void player_stagger_forward_damage(Player *player);
void player_stagger_brake_forward(Player *player);
void player_stagger_fall_reverse(Player *player);
void player_stagger_fall_forward(Player *player);

/* the entries of the Knockdown tables. a launch throws the skater up at
 * SPEED_KMH(20), back or forward. a slide brakes along the ground over
 * settings->brake_ticks, and a back slide turns the speed around first. a
 * drop falls with three tenths of the speed */
void knockdown_launch_back(Player *player);
void knockdown_slide_back_a(Player *player);
void knockdown_slide_back_b(Player *player);
void knockdown_launch_forward(Player *player);
void knockdown_slide_forward_a(Player *player);
void knockdown_slide_forward_b(Player *player);
void knockdown_air_launch_back(Player *player);
void knockdown_drop_back(Player *player);
void knockdown_air_launch_forward(Player *player);
void knockdown_drop_forward(Player *player);

/* a hard landing: a braking stagger that takes DAMAGE_LANDING. land_player
 * calls it at the end of a long fall */
void player_stagger_hit(Player *player);
/* take DAMAGE_RESPAWN, fall by Player.respawn's velocity for a second, then
 * start again at its position. a skater the damage defeats is defeated
 * instead */
void player_start_respawn(Player *player);

/* the moves of player_ground_moves and player_air_moves. player_turn_ground
 * and player_stop_ground end the stagger once its motion does */
void player_leave_ground(Player *player);
void player_turn_ground(Player *player);
void player_stop_ground(Player *player);
void player_fall_air(Player *player);
void player_land_air(Player *player);
void player_damp_air(Player *player);

/* whether the skater must be defeated. it must when a time up or a stage
 * failure is requested, or Player.defeated is set. a PLAYER_SECONDARY skater,
 * and any skater while the pause menu is up, gets 0 */
int player_should_defeat(Player *player);
/* end the stage in defeat, with motion as the skater's last action. the HUD
 * and the stage group are deleted */
void player_defeat(Player *player, int motion);
/* stop the skater for good with ACTION_TIME_UP. update_resumed_player calls it
 * once a PLAYER_FINISH_ON_TAG skater's stage target has a stroke */
void player_target_finish(Player *player);
/* clear the stage, with the skater moved to get_stage_position's place. the
 * HUD is deleted */
void player_stage_finish(Player *player);
/* whether a clear is requested: player_stage_ending answers for a stage, timed
 * or target clear. player_stage_cleared answers for the first two, and
 * player_target_cleared for the last. each gives a PLAYER_SECONDARY skater 0 */
int player_stage_ending(Player *player);
int player_stage_cleared(Player *player);
int player_target_cleared(Player *player);

/* update_grind's tables, by PlayerHit and by PlayerContact */
extern HitHandler player_grind_hits[PLAYER_HIT_COUNT];
extern ActionHandler player_grind_actions[CONTACT_COUNT];

#endif

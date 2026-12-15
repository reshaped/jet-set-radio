#ifndef JGR_PLAYER_SPAWN_H
#define JGR_PLAYER_SPAWN_H

#include "player/player.h"

enum { PLAYER_SLOT_COUNT = 4 };

/* each slot's task IDs. slot_input_task_ids holds its PlayerInput task's,
 * and slot_player_task_ids its skater's. slot_prompt_task_ids holds its
 * skater's graffiti prompt's. the IDs after it, through
 * slot_last_point_task_ids, go to the skater's score popups */
extern int slot_input_task_ids[PLAYER_SLOT_COUNT],
    slot_player_task_ids[PLAYER_SLOT_COUNT];
extern int slot_prompt_task_ids[PLAYER_SLOT_COUNT],
    slot_last_point_task_ids[PLAYER_SLOT_COUNT];

enum { INPUT_LAST_RECORD = 0x80 };

/* a record of a skater's controls, as a PlayerInput task plays them. the
 * records start at PlayerSpawn.first_input and run on in memory past the
 * spawn. the low seven bits of ticks count the ticks the task waits on the
 * record. INPUT_LAST_RECORD marks the last record. buttons holds
 * PLAYER_BUTTON_ bits. angle is in 1/256 turns, and length is the
 * stick's length times 255 */
typedef struct {
    unsigned char ticks, buttons;
    signed char angle;
    unsigned char length;
} InputRecord;

typedef struct {
    int character;
    float speed;
    Vec3 position;
    Angles rotation;
    InputRecord first_input;
} PlayerSpawn;

/* what a PlayerInput task and its skater start from. init_player_input copies
 * it, and init_player reads the caller's copy. spawn is where the skater
 * starts, and holds its first input record. flags holds the skater's PLAYER_
 * flags. mode is an INPUT_ mode, and port the pad INPUT_PAD reads. parent_id
 * is the PlayerInput task's ID, and task_id the skater's. prompt_task and
 * last_point_task bound the skater's graffiti task IDs, as
 * slot_prompt_task_ids and slot_last_point_task_ids hold them. events becomes
 * Player.trigger, the stage challenge's steps. event_list becomes
 * trigger_result, the word their outcome goes to. voice_bank and effect_bank
 * are the EffectBanks of the skater's voices and sounds. model_variant picks
 * its models' and textures' variant. nothing reads index or buffer */
typedef struct {
    PlayerSpawn *spawn;
    unsigned flags;
    int mode, port;
    int parent_id, task_id;
    int prompt_task, last_point_task;
    int index;
    struct TriggerStep **events;
    int *event_list;
    void *buffer;
    int voice_bank, effect_bank, model_variant;
} PlayerSetup;

/* how far above a spawn's position player_reset_spawn and
 * player_set_spawn_position place the skater's contact points */
#define SPAWN_CONTACT_HEIGHT 14.0F

/* put player at spawn's position, rotation and speed, with its contact points
 * SPAWN_CONTACT_HEIGHT above the position. set Player.just_spawned and
 * reset_view. its fall, impulse, push, lean and stick history clear. so do its
 * grind, wall and air state. a nonzero set_body_angles also turns
 * Player.body_angles, the model's, to the rotation. player may be null */
void player_reset_spawn(Player *player, PlayerSpawn *spawn,
                        int set_body_angles);

/* reset the skater task setup->task_id names to setup->spawn, as
 * player_reset_spawn does, and resume it with RESUME_FINISH_IDLE. it does
 * nothing while no such task runs */
void player_apply_spawn(PlayerSetup *setup, int set_body_angles);

/* place the lead skater, TASK_PLAYER, at position, as player_apply_spawn
 * does with set_body_angles set. a null rotation keeps the skater's angles.
 * stop sets its speed to 0, and otherwise it keeps its speed. while no lead
 * skater runs, the original never returns, and the port does nothing */
void place_player(Vec3 *position, Angles *rotation, int stop);

/* put player at spawn's position, rotation and speed, with its contact points
 * SPAWN_CONTACT_HEIGHT above the position. unlike player_reset_spawn, it
 * always turns Player.body_angles and clears nothing */
void player_set_spawn_position(Player *player, PlayerSpawn *spawn);
/* the update of a PLAYER_WAIT_FOR_INTRO skater. it resumes the skater with
 * RESUME_RESET_IDLE once Player.stage_view is clear. under
 * PLAYER_WAIT_FOR_INPUT, it waits for the PlayerInput task to be active
 * instead */
void player_wait_for_resume(Player *player);

/* the skater task's init. arg is the PlayerSetup its PlayerInput task was
 * given, whose spawn must stay live through the call. the skater's PLAY and
 * PTEX images must be loaded */
void init_player(Task *task, void *arg);

#endif

#ifndef JGR_PLAYER_INPUT_H
#define JGR_PLAYER_INPUT_H

#include "player/player_spawn.h"

/* PlayerSetup.mode, where a PlayerInput task's controls come from.
 * INPUT_PAD reads the pad on setup.port. INPUT_SLOT leaves the controls at
 * rest. the other three play the InputRecord records that start in the spawn */
enum { INPUT_PAD, INPUT_SLOT, INPUT_ATTRACT, INPUT_SEQUENCE, INPUT_PLAYBACK };

/* the word start_player_sequence's status points to, which stage events
 * read. the task sets SEQUENCE_TARGET_COMPLETE once a PLAYER_FINISH_ON_TAG
 * skater's stage target is completed, and plays no record after it. it sets
 * SEQUENCE_DONE as it ends */
enum SequenceStatus {
    SEQUENCE_RUNNING,
    SEQUENCE_TARGET_COMPLETE,
    SEQUENCE_DONE
};

enum { SEQUENCE_WAIT_FOR_PLAYER = 1, SEQUENCE_LOOP = 2, SEQUENCE_FINISH = 4 };

/* an entry of a sequence: a spawn whose records it plays, and its flags.
 * when its records end, an entry with SEQUENCE_FINISH ends the task. one with
 * SEQUENCE_LOOP goes back to entry 0. one with neither goes on to the next
 * entry, which must exist. an entry with SEQUENCE_WAIT_FOR_PLAYER waits for
 * the lead skater to come within range of its spawn. the stage command flag
 * also starts it. the entries and their spawns must stay live while the task
 * runs */
typedef struct {
    PlayerSpawn *spawn;
    float range; /* a horizontal distance. every entry waits on entry 0's */
    unsigned flags;
} InputSequence;

typedef struct {
    Task task;
    InputRecord current;
    InputRecord *cursor;
    unsigned char previous;
    int remaining; /* ticks the cursor waits before it moves on */
    PlayerSetup setup;
    int active; /* 0 while a sequence entry waits for the lead skater */
    InputSequence *sequence;
    int index;
    int *status;
    int *complete;
    int reserved;
} PlayerInput;

#define INPUT(t) ((PlayerInput *)(t))

/* zero the stick history. under JGR_PAL50 it spells out the seven entries,
 * and otherwise it loops over STICK_HISTORY */
static inline void clear_player_stick_history(Player *player)
{
#ifdef JGR_PAL50
    player->stick_lengths[0] = 0;
    player->stick_angles[0] = 0;
    player->stick_lengths[1] = 0;
    player->stick_angles[1] = 0;
    player->stick_lengths[2] = 0;
    player->stick_angles[2] = 0;
    player->stick_lengths[3] = 0;
    player->stick_angles[3] = 0;
    player->stick_lengths[4] = 0;
    player->stick_angles[4] = 0;
    player->stick_lengths[5] = 0;
    player->stick_angles[5] = 0;
    player->stick_lengths[6] = 0;
    player->stick_angles[6] = 0;
#else
    unsigned i;
    for (i = 0; i < STICK_HISTORY; ++i) {
        player->stick_lengths[i] = 0;
        player->stick_angles[i] = 0;
    }
#endif
}

/* the current entry's flags. CodeWarrior's arm forms index times
 * sizeof(InputSequence), 12, as (index * 2 + index) * 4. it adds that to the
 * first entry's flags address as an unsigned */
static inline unsigned sequence_flags(PlayerInput *in)
{
#ifdef __MWERKS__
    unsigned offset, index;
    unsigned *address;

    index = in->index;
    address = &in->sequence->flags;
    offset = index << 1;
    offset = (offset + index) << 2;
    return *(unsigned *)(offset + (unsigned)address);
#else
    return in->sequence[in->index].flags;
#endif
}

/* the PlayerInput task's callbacks. init_player_input copies arg, a
 * PlayerSetup, and creates the skater as the task's child. update_player_input
 * sets current and previous each tick, before the child's update reads them.
 * read_player_input reads the pad into current, as a record holds controls.
 * destroy_player_input covers the screen */
void init_player_input(Task *task, void *arg);
void update_player_input(Task *task);
void destroy_player_input(Task *task);
void draw_player_input(Task *task);
void clear_player_input(Task *task);
void read_player_input(Task *task);

/* start the lead skater on the stage's spawn point, as character, under task.
 * it takes slot 0 and port 0's pad, and is the only slot counted */
void spawn_stage_player(Task *task, int character, struct TriggerStep **events,
                        int *list);

/* start a skater in slot index + 1 that plays entry's sequence from entry 0.
 * index runs from 0 to 2, and the original never returns for a higher one.
 * *status, if status isn't null, starts at SEQUENCE_RUNNING and must stay live
 * while the task runs. start_player_sequence's skater takes PLAYER_HAS_TARGET,
 * PLAYER_FINISH_ON_TAG, PLAYER_DISABLE_SPRAY and PLAYER_FORCE_FAR_MODEL.
 * start_player_sequence_alt's takes PLAYER_LOAD_OVERLAY, PLAYER_START_FULL
 * and PLAYER_ALT_GROUP_STROKE */
void start_player_sequence(Task *task, InputSequence *entry, int index,
                           int *status);
void start_player_sequence_alt(Task *task, InputSequence *entry, int index,
                               int *status);

/* start the lead skater playing the records in *spawn. *value, if value isn't
 * null, is 0 until the end record plays and 1 after it. the task then ends
 * and covers the screen */
void start_player_playback(Task *task, PlayerSpawn **spawn, int *value);

/* spawn_player_slots starts a skater for each slot counted so far, from the
 * slot's own spawn and port. spawn_attract_players starts one for each spawn
 * of the attract demo. the original never returns without attract playback,
 * the demo's task or its first spawn */
void spawn_player_slots(Task *task);
void spawn_attract_players(Task *task);

/* task's active flag, or 0 for a null task */
int player_input_active(Task *task);

#endif

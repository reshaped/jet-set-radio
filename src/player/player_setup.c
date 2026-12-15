#include "task/stage.h"
#include "event/attract.h"
#include "event/demo_replay.h"
#include "player/player_input.h"
#include "sound/playback.h"

enum {
    STAGE_PICKUPS =
        PLAYER_COLLECT_SPRAY | PLAYER_COLLECT_HEALTH | PLAYER_COLLECT_GRAFFITI,
    STAGE_SKATER = STAGE_PICKUPS | PLAYER_LOAD_OVERLAY,
    VIEW_SKATER = STAGE_SKATER | PLAYER_CREATE_VIEW | PLAYER_ACTIVE_VIEW,
    SEQUENCE_SKATER = PLAYER_SECONDARY | PLAYER_CREATE_VIEW |
                      PLAYER_HIDE_SCORE | PLAYER_WAIT_FOR_INPUT
};

typedef struct {
    PlayerSpawn spawn;
    unsigned flags;
    int port;
} PlayerSlot;

unsigned player_count;
PlayerSlot player_slots[PLAYER_SLOT_COUNT];

static inline void set_ids(PlayerSetup *setup, unsigned slot)
{
    setup->parent_id = slot_input_task_ids[slot];
    setup->task_id = slot_player_task_ids[slot];
    setup->prompt_task = slot_prompt_task_ids[slot];
    setup->last_point_task = slot_last_point_task_ids[slot];
}

void spawn_stage_player(Task *task, int character, struct TriggerStep **events,
                        int *list)
{
    PlayerSpawn spawn;
    PlayerSetup setup;
    Vec3 *position;
    Angles *rotation;
#ifdef NONMATCHING
    setup = (PlayerSetup){0};
#endif
    spawn.character = character;
    player_count = 0;
    position = stage_spawn_position();
    rotation = stage_spawn_rotation();

    spawn.position.x = position->x;
    spawn.position.y = position->y;
    spawn.position.z = position->z;
    spawn.rotation.x = rotation->x;
    spawn.rotation.y = rotation->y;
    spawn.rotation.z = rotation->z;
    spawn.speed = 0;

    setup.spawn = &spawn;
    setup.flags = VIEW_SKATER | PLAYER_WAIT_FOR_INTRO | PLAYER_VIBRATION;
    setup.mode = INPUT_PAD;
    setup.port = 0;
    set_ids(&setup, player_count);
    setup.index = player_count;
    setup.events = events;
    setup.event_list = list;
    ++player_count;
    setup.voice_bank = BANK_SKATER_VOICE;
    setup.effect_bank = BANK_SKATER;
    setup.model_variant = 0;
    create_task_with_arg(task, update_player_input, draw_player_input,
                         init_player_input, 0, sizeof(PlayerInput),
                         setup.parent_id, &setup, 0);
}

#pragma opt_propagation off
static inline void start_sequence(Task *task, InputSequence *entry,
                                  unsigned index, int *status, unsigned flags)
{
    PlayerSetup setup;
    PlayerInput *input;

#ifdef NONMATCHING
    setup = (PlayerSetup){0};
    if (index >= PLAYER_SLOT_COUNT - 1 || !entry || !entry->spawn) {
        return;
    }
#else
    if (index > 2) {
        for (;;) {
        }
    }
#endif
    setup.spawn = entry->spawn;
    setup.flags = flags;
    setup.mode = INPUT_SEQUENCE;
    set_ids(&setup, index + 1);
    setup.events = 0;
    setup.event_list = 0;
    setup.voice_bank = index + BANK_RIVAL_VOICE_1;
    setup.effect_bank = BANK_RIVAL;
    setup.model_variant = index;
    input = INPUT(
        create_task_with_arg(task, update_player_input, 0, init_player_input, 0,
                             sizeof(PlayerInput), setup.parent_id, &setup, 0));
    input->sequence = entry;
    input->index = 0;
    if (status) {
        *status = SEQUENCE_RUNNING;
    }
    input->status = status;
    if (sequence_flags(input) & SEQUENCE_WAIT_FOR_PLAYER) {
        input->active = 0;
    }
}

void start_player_sequence(Task *task, InputSequence *entry, int index,
                           int *status)
{
    start_sequence(task, entry, index, status,
                   SEQUENCE_SKATER | PLAYER_HAS_TARGET | PLAYER_FINISH_ON_TAG |
                       PLAYER_DISABLE_SPRAY | PLAYER_FORCE_FAR_MODEL);
}

void start_player_sequence_alt(Task *task, InputSequence *entry, int index,
                               int *status)
{
    start_sequence(task, entry, index, status,
                   SEQUENCE_SKATER | PLAYER_LOAD_OVERLAY | PLAYER_START_FULL |
                       PLAYER_ALT_GROUP_STROKE);
}

#pragma opt_propagation reset

void start_player_playback(Task *task, PlayerSpawn **spawn, int *value)
{
    PlayerSetup setup;
    PlayerInput *input;

#ifdef NONMATCHING
    if (!spawn || !*spawn) {
        return;
    }
    setup = (PlayerSetup){0};
#endif
    setup.spawn = *spawn;
    setup.flags = VIEW_SKATER | PLAYER_HIDE_SCORE;
    setup.mode = INPUT_PLAYBACK;
    /* slot 0's IDs, as set_ids(&setup, 0) would set them */
    setup.parent_id = TASK_PLAYER_INPUT;
    setup.task_id = TASK_PLAYER;
    setup.prompt_task = 115;
    setup.last_point_task = 155;
    setup.events = 0;
    setup.event_list = 0;
    setup.voice_bank = BANK_PLAYBACK_VOICE;
    setup.effect_bank = BANK_SKATER;
    setup.model_variant = 0;
    input = INPUT(create_task_with_arg(
        task, update_player_input, 0, init_player_input, destroy_player_input,
        sizeof(PlayerInput), setup.parent_id, &setup, 0));
    input->complete = value;
    if (input->complete) {
        *input->complete = 0;
    }
}

void spawn_player_slots(Task *task)
{
    PlayerSetup setup;
    unsigned i;

#ifdef NONMATCHING
    setup = (PlayerSetup){0};
    if (player_count > PLAYER_SLOT_COUNT) {
        return;
    }
#endif
    for (i = 0; i < player_count; ++i) {
        setup.spawn = &player_slots[i].spawn;
        setup.mode = INPUT_SLOT;
        setup.flags = player_slots[i].flags;
        setup.port = player_slots[i].port;
        set_ids(&setup, i);
        setup.index = i;
        setup.events = 0;
#ifndef NONMATCHING
        /* slot i's 64 KB of the replay buffer, which nothing reads. the port
         * leaves buffer 0 */
        setup.buffer = (void *)(unsigned long)(REPLAY_BUFFER + (i << 16));
#endif
        setup.voice_bank = BANK_SKATER_VOICE;
        setup.effect_bank = BANK_SKATER;
        setup.model_variant = 0;
        create_task_with_arg(task, update_player_input, 0, init_player_input, 0,
                             sizeof(PlayerInput), setup.parent_id, &setup, 0);
    }
}

static inline void start_attract_player(Task *task, PlayerSetup *setup,
                                        PlayerSpawn *spawn, unsigned flags)
{
    setup->spawn = spawn;
    setup->flags = flags;
    setup->mode = INPUT_ATTRACT;
    set_ids(setup, player_count);
    ++player_count;
    setup->events = 0;
    create_task_with_arg(task, update_player_input, 0, init_player_input, 0,
                         sizeof(PlayerInput), setup->parent_id, setup, 0);
}

void spawn_attract_players(Task *task)
{
#ifdef NONMATCHING
    /* @bug the original never sets the banks, so its skaters take what the
     * stack held. the port gives them spawn_stage_player's */
    PlayerSetup setup = {0};
    setup.voice_bank = BANK_SKATER_VOICE;
    setup.effect_bank = BANK_SKATER;
#else
    PlayerSetup setup;
#endif
    DemoReplay *demo;
#ifdef NONMATCHING
    if (!attract_playback) {
        return;
    }
    player_count = 0;
    demo = (DemoReplay *)find_task(TASK_DEMO_REPLAY);
    if (!demo || !demo->entry || !demo->entry->play.spawns[0]) {
        return;
    }
    for (unsigned i = 0; i < PLAYER_SLOT_COUNT; ++i) {
        if (demo->entry->play.spawns[i]) {
            start_attract_player(task, &setup, demo->entry->play.spawns[i],
                                 i ? STAGE_SKATER : VIEW_SKATER);
        }
    }
#else
    if (!attract_playback) {
        for (;;) {
        }
    }
    player_count = 0;
    demo = (DemoReplay *)find_task(TASK_DEMO_REPLAY);
    if (demo) {
        if (demo->entry->play.spawns[0]) {
            start_attract_player(task, &setup, demo->entry->play.spawns[0],
                                 VIEW_SKATER);
        } else {
            for (;;) {
            }
        }
        if (demo->entry->play.spawns[1]) {
            start_attract_player(task, &setup, demo->entry->play.spawns[1],
                                 STAGE_SKATER);
        }
        if (demo->entry->play.spawns[2]) {
            start_attract_player(task, &setup, demo->entry->play.spawns[2],
                                 STAGE_SKATER);
        }
        if (demo->entry->play.spawns[3]) {
            start_attract_player(task, &setup, demo->entry->play.spawns[3],
                                 STAGE_SKATER);
        }
    } else {
        for (;;) {
        }
    }
#endif
}

#pragma opt_propagation off
int player_button_held(Task *task, int mask)
{
    if (task && ((INPUT(task)->current.buttons & 255) & mask)) {
        return 1;
    }
    return 0;
}

int player_button_pressed(Task *task, int mask)
{
#ifdef NONMATCHING
    if (!task) {
        return 0;
    }
#endif
    int pressed =
        ~(INPUT(task)->previous & 255) & (INPUT(task)->current.buttons & 255);
    if (task && (pressed & mask)) {
        return 1;
    }
    return 0;
}

int player_stick_angle(Task *task)
{
    /* scale current.angle from 1/256 turns to 1/65536 turns */
    if (task) {
        return (short)(INPUT(task)->current.angle * 256);
    }
    return 0;
}

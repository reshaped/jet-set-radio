#pragma opt_propagation off
#include "player/player.h"
#include "player/player_spawn.h"
#include "motion/vector.h"
#include "player/player_input.h"
#include "draw/fade.h"
#include "stages/stage_targets.h"
#include "stages/stage_events.h"
#include "input/input.h"
#include "game.h"
#include "system/member_offset.h"

int player_input_active(Task *task)
{
    if (task) {
        return INPUT(task)->active;
    }
    return 0;
}

void init_player_input(Task *task, void *arg)
{
    int ticks;

    INPUT(task)->setup = *(PlayerSetup *)arg;
    switch (INPUT(task)->setup.mode) {
    case INPUT_ATTRACT:
    case INPUT_SEQUENCE:
    case INPUT_PLAYBACK:
        /* the first record times the wait for the second. its controls
         * reach current only when a waiting sequence entry starts */
        INPUT(task)->cursor = &((PlayerSetup *)arg)->spawn->first_input;
        ticks = INPUT(task)->cursor->ticks;
        INPUT(task)->remaining = (unsigned char)ticks & ~INPUT_LAST_RECORD;
        break;
    }
    clear_player_input(task);
    INPUT(task)->active = 1;
    create_task_with_arg(task, (TaskCallback)update_player,
                         (TaskCallback)draw_player, init_player,
                         (TaskCallback)destroy_player, sizeof(Player),
                         INPUT(task)->setup.task_id, arg, 0);
#ifdef NONMATCHING
    /* an INPUT_PAD setup's spawn can be a local of its caller, as
     * spawn_stage_player's is. init_player has read it by now. the port
     * clears the pointer so that it never outlives that call */
    if (INPUT(task)->setup.mode == INPUT_PAD) {
        INPUT(task)->setup.spawn = 0;
    }
#endif
}

void destroy_player_input(Task *task)
{
    cover_screen();
}

static inline void next_record(PlayerInput *input)
{
#ifdef NONMATCHING
    /* the port stays on an end record. the original steps past one that is
     * the first record once remaining is 0 */
    if (input->cursor->ticks & INPUT_LAST_RECORD) {
        return;
    }
#endif
    if (!input->remaining) {
        int ticks;
        ++input->cursor;
        input->current = *input->cursor;
        ticks = input->current.ticks;
        input->remaining = (unsigned char)ticks & ~INPUT_LAST_RECORD;
    } else {
        --input->remaining;
    }
}

static inline int last_record(PlayerInput *input)
{
    int ticks = input->cursor->ticks;
    return (unsigned char)ticks & INPUT_LAST_RECORD;
}

/* the current entry's spawn, which CodeWarrior's arm reaches as
 * sequence_flags reaches the flags */
static inline PlayerSpawn *sequence_spawn(PlayerInput *in)
{
#ifdef __MWERKS__
    unsigned offset, index;
    index = in->index;
    offset = index << 1;
    offset = (offset + index) << 2;
    return *(PlayerSpawn **)(offset + (unsigned)in->sequence);
#else
    return in->sequence[in->index].spawn;
#endif
}

void update_player_input(Task *task)
{
    Player *primary, *player;
    int ticks;

    INPUT(task)->previous = INPUT(task)->current.buttons & 255;
    switch (INPUT(task)->setup.mode) {
    case INPUT_PAD:
        read_player_input(task);
        break;
    case INPUT_ATTRACT:
        next_record(INPUT(task));
        if (last_record(INPUT(task))) {
            display_enabled = 0;
            delete_task(task);
        }
        break;
    case INPUT_SEQUENCE:
        primary = (Player *)find_task(TASK_PLAYER);
        player = (Player *)find_task(INPUT(task)->setup.task_id);
        if (INPUT(task)->status &&
            *INPUT(task)->status == SEQUENCE_TARGET_COMPLETE) {
            break;
        }
        if ((sequence_flags(INPUT(task)) & SEQUENCE_WAIT_FOR_PLAYER) &&
            !INPUT(task)->active && primary) {
            if (horizontal_distance(&primary->position,
                                    &INPUT(task)->setup.spawn->position) <
                    INPUT(task)->sequence->range ||
                get_stage_command_flag()) {
                INPUT(task)->current = *INPUT(task)->cursor;
                ticks = INPUT(task)->current.ticks;
                INPUT(task)->remaining =
                    (unsigned char)ticks & ~INPUT_LAST_RECORD;
                player_apply_spawn(&INPUT(task)->setup, 0);
                INPUT(task)->active = 1;
#ifdef NONMATCHING
                if (player) {
                    player->just_spawned = 1;
                }
#else
                player->just_spawned = 1;
#endif
            }
        }
        if (
#ifdef NONMATCHING
            player &&
#endif
            (player->flags & PLAYER_FINISH_ON_TAG) && player->stage_target &&
            player->stage_target->completed && INPUT(task)->status) {
            *INPUT(task)->status = SEQUENCE_TARGET_COMPLETE;
            break;
        }
        if (INPUT(task)->active) {
            next_record(INPUT(task));
            if (last_record(INPUT(task))) {
                if (sequence_flags(INPUT(task)) & SEQUENCE_FINISH) {
                    if (INPUT(task)->status) {
                        *INPUT(task)->status = SEQUENCE_DONE;
                    }
                    delete_task(task);
                    break;
                }
                if (sequence_flags(INPUT(task)) & SEQUENCE_LOOP) {
                    INPUT(task)->index = 0;
                } else {
                    ++INPUT(task)->index;
                }
#ifdef __MWERKS__
                /* CodeWarrior's arm stores setup.spawn, setup's first
                 * field, through setup's byte offset in the task */
                {
                    unsigned offset = MEMBER_OFFSET(PlayerInput, setup);
                    *(PlayerSpawn **)((char *)task + offset) =
                        sequence_spawn(INPUT(task));
                }
#else
                INPUT(task)->setup.spawn = sequence_spawn(INPUT(task));
#endif
                INPUT(task)->cursor = &INPUT(task)->setup.spawn->first_input;
                clear_player_input(task);
#ifdef NONMATCHING
                /* the port times the first record by its own count. the
                 * original keeps the count the last entry's end record set */
                INPUT(task)->remaining =
                    INPUT(task)->cursor->ticks & ~INPUT_LAST_RECORD;
#endif
                if (sequence_flags(INPUT(task)) & SEQUENCE_WAIT_FOR_PLAYER) {
                    INPUT(task)->active = 0;
                } else {
                    INPUT(task)->active = 1;
                }
                player_apply_spawn(&INPUT(task)->setup, 0);
            }
        }
        break;
    case INPUT_PLAYBACK:
        next_record(INPUT(task));
        if (last_record(INPUT(task))) {
            if (INPUT(task)->complete) {
                *INPUT(task)->complete = 1;
            }
            delete_task(task);
        }
        break;
    }
}

void draw_player_input(Task *task)
{
}

void clear_player_input(Task *task)
{
    INPUT(task)->current.ticks = 0;
    INPUT(task)->current.buttons = 0;
    INPUT(task)->current.angle = 0;
    INPUT(task)->current.length = 0;
    INPUT(task)->previous = 0;
}

/* the held buttons of setup.port's pad. CodeWarrior's arm forms port times
 * sizeof(Buttons), 12, as sequence_flags forms its offset */
static inline unsigned held_buttons(PlayerInput *input)
{
#ifdef __MWERKS__
    unsigned port = input->setup.port;
    unsigned offset = port << 1;
    offset = (offset + port) << 2;
    return *(unsigned *)(offset + (unsigned)buttons);
#else
    return buttons[input->setup.port].held;
#endif
}

#ifndef JGR_JP
#pragma opt_common_subs off
#endif
void read_player_input(Task *task)
{
#ifdef JGR_JP
    unsigned held = held_buttons(INPUT(task));
#define PAD_HELD held
#else
#define PAD_HELD held_buttons(INPUT(task))
#endif
    INPUT(task)->current.buttons = 0;
    if (PAD_HELD & PAD_A) {
        INPUT(task)->current.buttons =
            (INPUT(task)->current.buttons & 255) | PLAYER_BUTTON_A;
    }
    if (PAD_HELD & PAD_B) {
        INPUT(task)->current.buttons =
            (INPUT(task)->current.buttons & 255) | PLAYER_BUTTON_B;
    }
    if (PAD_HELD & PAD_L) {
        INPUT(task)->current.buttons =
            (INPUT(task)->current.buttons & 255) | PLAYER_BUTTON_L;
    }
    if (PAD_HELD & PAD_R) {
        INPUT(task)->current.buttons =
            (INPUT(task)->current.buttons & 255) | PLAYER_BUTTON_R;
    }
    INPUT(task)->current.angle = sticks[INPUT(task)->setup.port].angle >> 8;
    INPUT(task)->current.length =
        (int)(sticks[INPUT(task)->setup.port].length * 255);
#undef PAD_HELD
#ifdef JGR_JP
    /* with the stick at rest, the d-pad pushes it all the way in one of
     * eight directions. angle is in 1/256 turns clockwise from up */
    if ((INPUT(task)->current.length & 255) == 0.0F) {
        if ((held & PAD_UP) && (held & PAD_RIGHT)) {
            INPUT(task)->current.angle = 32;
            INPUT(task)->current.length = 255;
        } else if ((held & PAD_UP) && (held & PAD_LEFT)) {
            INPUT(task)->current.angle = -32;
            INPUT(task)->current.length = 255;
        } else if ((held & PAD_DOWN) && (held & PAD_RIGHT)) {
            INPUT(task)->current.angle = 96;
            INPUT(task)->current.length = 255;
        } else if ((held & PAD_DOWN) && (held & PAD_LEFT)) {
            INPUT(task)->current.angle = -96;
            INPUT(task)->current.length = 255;
        } else if (held & PAD_UP) {
            INPUT(task)->current.angle = 0;
            INPUT(task)->current.length = 255;
        } else if (held & PAD_DOWN) {
            INPUT(task)->current.angle = -128;
            INPUT(task)->current.length = 255;
        } else if (held & PAD_RIGHT) {
            INPUT(task)->current.angle = 64;
            INPUT(task)->current.length = 255;
        } else if (held & PAD_LEFT) {
            INPUT(task)->current.angle = -64;
            INPUT(task)->current.length = 255;
        }
    }
#endif
}

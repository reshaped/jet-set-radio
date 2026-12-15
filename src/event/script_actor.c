#include "event/script_effects.h"
#include "task/stage.h"
#include "event/script_actor.h"
#include "player/player_assets.h"
#include "task/draw.h"
#include "event/script_sound.h"

unsigned char script_banks_before_play[ENEMY_BANK_COUNT];
unsigned char script_banks_before_textures[ENEMY_BANK_COUNT];
ScriptActor *script_actors[SCRIPT_ACTORS];

void reset_script_banks(void)
{
    int i;
    for (i = 0; i < ENEMY_BANK_COUNT; ++i) {
        script_banks_before_textures[i] = 0;
        script_banks_before_play[i] = 0;
    }
}

#define POLL_BANKS(pending)                                                    \
    int i;                                                                     \
    for (i = 0; i < ENEMY_BANK_COUNT; ++i) {                                   \
        if (pending[i] == 1) {                                                 \
            if (!get_enemy_resources(i))                                       \
                return 0;                                                      \
            pending[i] = 0;                                                    \
        }                                                                      \
    }                                                                          \
    return 1

int poll_script_banks_before_textures(void)
{
    POLL_BANKS(script_banks_before_textures);
}

int poll_script_banks_before_play(void)
{
    POLL_BANKS(script_banks_before_play);
}

void request_script_bank(int type)
{
    if (type < 0 || type >= ENEMY_BANK_COUNT) {
        return;
    }
    if (is_rival_type(type) && stage_partner_id()) {
        return;
    }
    request_enemy_bank(find_task(camera_parent_id()), type);
    script_banks_before_textures[type] = 1;
    script_banks_before_play[type] = 1;
}

ScriptActor *get_script_actor(int slot)
{
    return script_actor_at(slot);
}

void create_script_actor(int type, int slot)
{
    Task *parent = find_task(camera_parent_id());
    int id = find_free_script_task_id();
#ifdef NONMATCHING
    if ((unsigned)slot >= SCRIPT_ACTORS || id < 0 ||
        (unsigned)type >= ENEMY_EFFECT_TYPES) {
        return;
    }
    clear_script_actor(slot);
#endif
    script_actors[slot] = (ScriptActor *)create_task_with_arg(
        parent, (TaskCallback)update_script_actor,
        (TaskCallback)draw_script_actor, (TaskInit)init_script_actor,
        destroy_script_actor, sizeof(ScriptActor), id,
        (void *)(unsigned long)type, TASK_WHEN_BUSY);
#ifdef NONMATCHING
    if (script_actors[slot]) {
        script_actors[slot]->slot = slot;
    }
#endif
}

void position_script_actor(int slot, float x, float y, float z)
{
    ScriptActor *actor = script_actor_at(slot);
#ifdef NONMATCHING
    if (!actor) {
        return;
    }
#endif
    actor->position.x = x;
    actor->position.y = y;
    actor->position.z = z;
}

static inline void start_actor_motion(int slot, Motion *motion, float frame,
                                      int mode)
{
    ScriptActor *actor = script_actor_at(slot);
#ifdef NONMATCHING
    if (!actor || !motion) {
        return;
    }
#endif
    actor->motion = motion;
    actor->frame = frame;
    actor->state = mode;
}

void set_script_actor_motion(int slot, Motion *motion)
{
    start_actor_motion(slot, motion, 0.0F, ACTOR_ONCE);
}

void set_script_actor_path(int slot, KeyMotion *path)
{
    ScriptActor *actor = script_actor_at(slot);
#ifdef NONMATCHING
    if (!actor) {
        return;
    }
#endif
    actor->path = path;
    actor->path_frame = 0.0F;
}

void play_script_actor_once(int slot, Motion *motion)
{
    start_actor_motion(slot, motion, 0.0F, ACTOR_ONCE);
}

void hold_script_actor_motion(int slot, Motion *motion)
{
    start_actor_motion(slot, motion, 0.0F, ACTOR_HOLD);
}

void loop_script_actor_motion(int slot, Motion *motion)
{
    start_actor_motion(slot, motion, 0.0F, ACTOR_LOOP);
}

void seek_script_actor_motion(int slot, Motion *motion, float frame)
{
    start_actor_motion(slot, motion, frame, ACTOR_SEEK);
}

void play_script_actor_sound(int slot, int code, int ticks)
{
    ScriptActor *actor = script_actor_at(slot);
    if (actor) {
        SoundEffect *sound =
            play_script_enemy_sound(&actor->task, &actor->position, code);
        REPLACE_SCRIPT_SOUND(ScriptActor, actor, sound, ticks);
    }
}

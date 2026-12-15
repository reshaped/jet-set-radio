#include <assert.h>
#include <stdint.h>
#include "player/player_sound.h"

static Player player;
static PlayerSound task;
static SoundEffect effect;
static SoundEffect *result;
static int calls, last_bank, last_sound;
static Vec3 *last_position;

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(type == EFFECT_POSITIONAL && parent == &task.task && channel == -1);
    ++calls;
    last_position = position;
    last_bank = bank;
    last_sound = sound;
    return result;
}

static void check(void (*init)(PlayerSound *, void *), unsigned code,
                  Vec3 *position, int bank, int sound)
{
    calls = 0;
    task.effect = 0;
    result = &effect;
    init(&task, (void *)(uintptr_t)code);
    assert(calls == 1 && task.effect == &effect);
    assert(last_position == position);
    assert(last_bank == bank && last_sound == sound);

    /* a failed request leaves the task no effect, not the one it held */
    result = 0;
    init(&task, (void *)(uintptr_t)code);
    assert(calls == 2 && !task.effect);
}

int main(void)
{
    task.task.parent = &player.task;
    check(init_player_sound, 0xfedcba98, &player.effect_position, 0xfedc,
          0xba98);
    check(init_player_voice, 0x00018000, &player.voice_position, 1, 0x8000);
    check(init_grind_loop, 0x0000ffff, &player.effect_position, 0, 0xffff);
    check(init_spray_loop, 0, &player.effect_position, 0, 0);
    check(init_stage_shot, 0x12345678, &player.effect_position, BANK_STAGE_SHOT,
          0x12345678);
    return 0;
}

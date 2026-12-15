#include <assert.h>
#include "event/script_model.h"
#include "enemy/enemy_sound.h"

ScriptModel *script_models[SCRIPT_ACTORS];
int enemy_sound_channels[25];

static ScriptModel model;
static SoundEffect first, second, *result;
static Task *deleted;
static int calls, deletes, effect_type, bank, sample, channel;

int enemy_bank_slot(unsigned group)
{
    /* each packed code in script_effects is negative, or has an
     * enemy_sound_group of 24, ENEMY_SOUND_FINAL. neither kind looks up a
     * bank slot */
    assert(0);
    return -1;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int group,
                         int index, int port)
{
    assert(parent == &model.task && position == &model.position);
    effect_type = type;
    bank = group;
    sample = index;
    channel = port;
    ++calls;
    return result;
}

void delete_task(Task *task)
{
    assert(model.sound && task == &model.sound->task);
    deleted = task;
    ++deletes;
}

int main(void)
{
    static const int expected[][4] = {
        {7, 16, 36, -1}, {7, 15, 16, -1}, {7, 18, 4, -1}, {7, 17, 15, -1},
        {7, 17, 16, -1}, {8, 12, 0, 6},   {8, 12, 1, 6},  {8, 12, 2, 6}};
    int i;
    play_script_model_effect(4, 0, 1);
    assert(!calls && !deletes);
    script_models[4] = &model;
#ifdef NONMATCHING
    play_script_model_effect(4, -1, 0);
    play_script_model_effect(4, 8, 0);
    play_script_model_effect(-1, 0, 0);
    play_script_model_effect(SCRIPT_ACTORS, 0, 0);
    assert(!calls && !deletes);
#endif
    enemy_sound_channels[24] = 6;
    for (i = 0; i < 8; ++i) {
        int frames = i - 1;
        SoundEffect *old = model.sound;
        int remaining = model.sound_ticks;
        result = 0;
        play_script_model_effect(4, i, frames);
        assert(model.sound == old && model.sound_ticks == remaining &&
               !deleted);
        result = i & 1 ? &first : &second;
        play_script_model_effect(4, i, frames);
        assert(calls == (i + 1) * 2 && deletes == i);
        assert(effect_type == expected[i][0] && bank == expected[i][1]);
        assert(sample == expected[i][2] && channel == expected[i][3]);
        assert(model.sound == result &&
               model.sound_ticks == (frames > 0 ? frames : 0x7fffffff));
        assert(deleted == (old ? &old->task : 0));
        deleted = 0;
    }
    return 0;
}

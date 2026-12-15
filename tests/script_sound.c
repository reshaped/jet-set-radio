#include <assert.h>
#include "event/script_model.h"
#include "event/script_partner.h"

ScriptActor *script_actors[SCRIPT_ACTORS];
ScriptModel *script_models[SCRIPT_ACTORS];
ScriptPlayer *script_player;
ScriptPartner *script_partner;

static SoundEffect first, second, *result;
static Task *owner, *deleted;
static Vec3 *origin;
static int bank, effect, calls, deletes;

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int group,
                         int index, int channel)
{
    assert(type == 7 && channel == -1);
    owner = parent;
    origin = position;
    bank = group;
    effect = index;
    ++calls;
    return result;
}

void delete_task(Task *task)
{
    deleted = task;
    ++deletes;
}

int main(void)
{
    ScriptActor actor = {0};
    ScriptModel model = {0};
    ScriptPlayer player = {0};
    ScriptPartner partner = {0};

    play_script_actor_bank_sound(2, 16, 9, 1);
    play_script_model_sound(4, 3, 8, 1);
    play_script_player_sound(0, 1);
    play_script_partner_sound(0, 1);
    assert(calls == 0 && deletes == 0);

    script_actors[2] = &actor;
    result = &first;
    play_script_actor_bank_sound(2, 16, 9, 10);
    assert(owner == &actor.task && origin == &actor.position);
    assert(bank == 16 && effect == 9 && actor.sound == &first &&
           actor.sound_ticks == 10);
    result = 0;
    play_script_actor_bank_sound(2, 16, 10, 0);
    assert(actor.sound == &first && actor.sound_ticks == 10 && deletes == 0);
    result = &second;
    play_script_actor_bank_sound(2, 16, 10, 0);
    assert(deletes == 1 && deleted == &first.task);
    assert(actor.sound == &second && actor.sound_ticks == 0x7fffffff);

    script_models[4] = &model;
    play_script_model_sound(4, 3, 8, -1);
    assert(owner == &model.task && origin == &model.position);
    assert(bank == 3 && effect == 8 && model.sound == &second &&
           model.sound_ticks == 0x7fffffff);

    /* IDs below 15 play from bank 4. later IDs start again at 0, in bank 6
     * for the event skater and 7 for the partner */
    script_player = &player;
    play_script_player_sound(14, 3);
    assert(owner == &player.task && origin == &player.position);
    assert(bank == 4 && effect == 14 && player.sound_ticks == 3);
    result = &first;
    play_script_player_sound(15, 0);
    assert(bank == 6 && effect == 0 && player.sound_ticks == 0x7fffffff);
    assert(player.sound == &first && deletes == 2 && deleted == &second.task);

    script_partner = &partner;
    play_script_partner_sound(30, 8);
    assert(owner == &partner.task && origin == &partner.position);
    assert(bank == 7 && effect == 15 && partner.sound == &first &&
           partner.sound_ticks == 8);
    assert(calls == 7 && deletes == 2);
    return 0;
}

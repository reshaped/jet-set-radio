#include <assert.h>
#include "stages/group.h"
#include "sound/ambient_source.h"
#include "sound/playback.h"

void update_ambient_sound(Task *owner);

int ambient_timer, attract_playback, queue_busy;
AmbientSource ambient_sources[AMBIENT_SOURCE_COUNT];
static StageGroupTask group;
static SoundEffect sounds[AMBIENT_SOURCE_COUNT];
static int hud_present, starts, stops, moves, queries;
static float distances[AMBIENT_SOURCE_COUNT];

static int source_index(Vec3 *position)
{
    int i;
    for (i = 0; i < AMBIENT_SOURCE_COUNT; ++i) {
        if (position == &ambient_sources[i].position) {
            return i;
        }
    }
    assert(0);
    return 0;
}

Task *find_task(int id)
{
    assert(id == TASK_HUD_ROOT);
    return hud_present ? &group.task : 0;
}

void delete_task(Task *effect)
{
    assert(effect != 0);
    ++stops;
}

float camera_distance_squared(Vec3 *position)
{
    ++queries;
    return distances[source_index(position)];
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    int i = source_index(position);
    assert(parent == &group.task);
    assert(type == EFFECT_POSITIONAL && bank == BANK_STAGE_VOICE &&
           sound == i && channel == -1);
    ++starts;
    return &sounds[i];
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    assert(effect == &sounds[source_index(position)]);
    ++moves;
}

int main(void)
{
    int i;
    for (i = 0; i < AMBIENT_SOURCE_COUNT; ++i) {
        ambient_sources[i].bank = BANK_STAGE_VOICE;
        ambient_sources[i].sound = i;
        ambient_sources[i].distance_squared = 20.0F;
        distances[i] = 19.0F;
    }

    hud_present = 1;
    queue_busy = 1;
    update_ambient_sound(&group.task);
    assert(ambient_timer == 0);
    queue_busy = 0;

    /* update_ambient_sound checks the sources each time it brings
     * ambient_timer to 89 modulo 90. after 88, 178 or 268, the next update
     * checks them */
    for (i = 0; i < 88; ++i) {
        update_ambient_sound(&group.task);
    }
    assert(queries == 0 && starts == 0);
    update_ambient_sound(&group.task);
    assert(queries == 4 && starts == 4 && moves == 4 && stops == 0);

    sounds[1].finished = 1;
    distances[2] = 20.0F;
    ambient_timer = 178;
    update_ambient_sound(&group.task);
    assert(!group.effects[1] && !group.effects[2]);
    assert(stops == 2 && moves == 6 && starts == 4);

    attract_playback = 1;
    distances[2] = 19.0F;
    ambient_timer = 268;
    update_ambient_sound(&group.task);
    assert(stops == 2 && moves == 8 && starts == 4);

    hud_present = 0;
    update_ambient_sound(&group.task);
    assert(stops == 4 && ambient_timer == 0);
    for (i = 0; i < AMBIENT_SOURCE_COUNT; ++i) {
        assert(!group.effects[i]);
    }
    return 0;
}

#include <assert.h>
#include "stages/scaled_bounce.h"
#include "object/area.h"

int attract_playback;
static ScaledBounce prop;
static SoundEffect effect;
static int prepared, played, moved, sound_deleted, prop_deleted;

void prepare_scaled_bounce(ScaledBounce *actor)
{
    assert(actor == &prop);
    ++prepared;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(type == 0 && parent == &prop.task && position == &prop.position);
    assert(bank == 16 && sound == 27 && channel == -1);
    ++played;
    return &effect;
}

void position_effect(SoundEffect *sound, Vec3 *position)
{
    assert(sound == &effect && position == &prop.position);
    ++moved;
}

void delete_task(Task *task)
{
    if (task == &effect.task) {
        ++sound_deleted;
    } else {
        assert(task == &prop.task);
        ++prop_deleted;
    }
}

int main(void)
{
    TaskPlacement placement = {0};
    AreaTask area = {0};
    Hit hit = {0};
    PairHit pair = {0};

    prop.placement = &placement;
    prop.sound_id = 27;
    prop.timer = 50;
    step_scaled_bounce(&prop);
    assert(prepared == 1 && prop.state == 0 && !played);

    pair.other_speed = 10;
    pair.other_direction = (Vec3){0.5F, 0, -1};
    hit.data = &pair;
    prop.hits = &hit;
    placement.flags = 8;
    placement.data.linked = &area.task;
    step_scaled_bounce(&prop);
    assert(prepared == 2 && prop.state == 0 && !played);

    area.hits = &hit;
    prop.hits = 0;
    step_scaled_bounce(&prop);
    assert(prop.state == 1 && !prop.timer && prepared == 3);
    assert(prop.velocity.x == 6 && prop.velocity.y == 6 &&
           prop.velocity.z == -12);
    assert(prop.spin.x == 300 && prop.spin.y == 400 && prop.spin.z == 500);
    assert(prop.sound == &effect && played == 1 && moved == 1);

    prop.timer = GAME_TICKS_PER_SECOND - 1;
    step_scaled_bounce(&prop);
    assert(prop.timer == GAME_TICKS_PER_SECOND && prop.state == 1 &&
           moved == 2);
    assert(prop.position.x == 6 && prop.position.y == 6 - 0.098F &&
           prop.position.z == -12);
    assert(prop.rotation.x == 300 && prop.rotation.y == 400 &&
           prop.rotation.z == 500);

    effect.finished = 1;
    step_scaled_bounce(&prop);
    assert(prop.timer == GAME_TICKS_PER_SECOND + 1 && prop.state == 2 &&
           prepared == 5);
    assert(!prop.sound && moved == 2 && sound_deleted == 1 && !prop_deleted);
    step_scaled_bounce(&prop);
    assert(prop_deleted == 1 && prepared == 5);

    placement.flags = 0;
    area.hits = 0;
    prop.state = 0;
    prop.hits = &hit;
    attract_playback = 1;
    step_scaled_bounce(&prop);
    assert(prop.state == 1 && !prop.sound && played == 1);
    prop.state = 0;
    prop.sound_id = -1;
    attract_playback = 0;
    step_scaled_bounce(&prop);
    assert(prop.state == 1 && !prop.sound && played == 1);
    return 0;
}

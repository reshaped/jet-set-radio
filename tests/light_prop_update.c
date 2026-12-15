#include <assert.h>
#include "stages/light_prop.h"
#include "object/area.h"
#include "collision/contact.h"

int attract_playback;
static LightProp prop;
/* the effect play_effect starts */
static SoundEffect playing;
static int preparations, randoms, plays, moves, stopped, removed;

/* rand returns 8192, 16384, 24576 and 0 in turn */
int rand(void)
{
    return (++randoms % 4) * 8192;
}

void prepare_light_prop(LightProp *p)
{
    assert(p == &prop);
    ++preparations;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(parent == &prop.task && !prop.sound && position == &prop.position);
    assert(type == EFFECT_POSITIONAL && bank == BANK_STAGE_SHOT &&
           sound == 23 && channel == -1);
    ++plays;
    return &playing;
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    assert(effect == &playing && !playing.finished &&
           position == &prop.position);
    ++moves;
}

void delete_task(Task *task)
{
    if (task == &playing.task) {
        assert(playing.finished);
        ++stopped;
    } else {
        assert(task == &prop.task && prop.state == BOUNCE_REMOVE);
        ++removed;
    }
}

int main(void)
{
    StageObjectPlacement placement = {0};
    AreaTask area = {0};
    PairHit pair = {0};
    Hit hit = {0};

    prop.placement = &placement;
    prop.sound_id = 23;
    prop.timer = 40;
    prop.object_state = 1;
    hit.data = &pair;
    pair.other_speed = 5;
    pair.other_direction.x = -1;
    pair.other_direction.z = 0.5F;

    /* a linked prop takes its hits from the area and ignores its own */
    prop.hits = &hit;
    placement.flags = PLACEMENT_LINKED;
    placement.data.linked = &area.task;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_IDLE && prop.timer == 40 && preparations == 1 &&
           !plays);
    /* a hit launches the prop at 0.6 of the hit's speed along its direction
     * and 0.3 upward */
    area.hits = &hit;
    prop.hits = 0;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && !prop.object_state && !prop.timer);
    assert(prop.velocity.x == -3 && prop.velocity.y == 1.5F &&
           prop.velocity.z == 1.5F);
    assert(randoms == 3 && prop.spin.x == 150 && prop.spin.y == 400 &&
           prop.spin.z == 750);
    assert(plays == 1 && moves == 1 && preparations == 2);

    prop.contacts = &hit;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && prop.timer == 1 &&
           prop.position.x == -3);
    assert(prop.position.y > 1.401F && prop.position.y < 1.403F && moves == 2);
    /* a contact while falling bounces the prop up at 0.6 of its speed. the
     * update also deletes the finished sound */
    prop.velocity.y = 0;
    playing.finished = 1;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_FALL && prop.timer == 2 && !prop.sound &&
           stopped == 1);
    assert(prop.velocity.y > 0.058F && prop.velocity.y < 0.059F);
    assert(prop.spin.x == -200 && prop.spin.y == 200 && prop.spin.z == -300);
    /* a prop in flight is removed once its timer passes
     * GAME_TICKS_PER_SECOND */
    prop.timer = GAME_TICKS_PER_SECOND - 1;
    update_light_prop(&prop);
    assert(prop.timer == GAME_TICKS_PER_SECOND && prop.state == BOUNCE_FALL &&
           prop.velocity.y < 0);
    update_light_prop(&prop);
    assert(prop.timer == GAME_TICKS_PER_SECOND + 1 &&
           prop.state == BOUNCE_REMOVE && preparations == 6);
    update_light_prop(&prop);
    assert(removed == 1 && preparations == 6);

    /* an unlinked prop launches on its own hits. attract playback and a
     * sound_id of -1 each keep the launch silent */
    placement.flags = 0;
    prop.hits = &hit;
    prop.state = BOUNCE_IDLE;
    attract_playback = 1;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && plays == 1);
    prop.timer = GAME_TICKS_PER_SECOND;
    prop.velocity.y = -1;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_REMOVE && prop.spin.x == -200);
    prop.state = BOUNCE_IDLE;
    prop.sound_id = -1;
    attract_playback = 0;
    update_light_prop(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && plays == 1);
    return 0;
}

#include <assert.h>
#include <math.h>
#include "stages/kogane/bounce.h"
#include "object/area.h"
#include "collision/bodies.h"

int attract_playback;
static int plays, moves, stops, removes, prepared;
static SoundEffect sound;
static Hit hit;
static PairHit pair;
static Stage2Bounce prop;
static int roll;
int rand(void)
{
    return ++roll * 8192;
}
void prepare_stage2_bounce(Stage2Bounce *p)
{
    assert(p == &prop);
    ++prepared;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int id, int channel)
{
    assert(!type && parent == &prop.task && position == &prop.position);
    assert(bank == 16 && id == 51 && channel == -1);
    ++plays;
    return &sound;
}

void position_effect(SoundEffect *s, Vec3 *p)
{
    assert(s == &sound && p == &prop.position && !s->finished);
    ++moves;
}

void delete_task(Task *t)
{
    if (t == &prop.task) {
        ++removes;
    } else {
        assert(t == &sound.task && sound.finished);
        ++stops;
    }
}

int main(void)
{
    StageObjectPlacement placement = {0};
    AreaTask area = {0};
    prop.placement = &placement;
    prop.hits = &hit;
    placement.flags = PLACEMENT_LINKED;
    placement.data.linked = &area.task;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_IDLE && !plays);
    area.hits = &hit;
    hit.data = &pair;
    pair.other_speed = 4;
    pair.other_direction.x = 0.5F;
    pair.other_direction.z = -0.25F;
    prop.sound_id = 51;
    prop.timer = 17;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && !prop.timer && plays == 1 &&
           moves == 1);
    assert(prop.velocity.x == 2 && prop.velocity.y == 2 &&
           prop.velocity.z == -1);
    assert(roll == 3 && prop.spin.x == 150 && prop.spin.y == 400 &&
           prop.spin.z == 750);
    prop.contacts = &hit;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && prop.timer == 1 &&
           prop.rotation.y == 400);
    assert(prop.position.x == 2 && prop.position.z == -1);
    assert(fabsf(prop.position.y - 1.902F) < 0.00001F);
    prop.velocity.y = -1;
    sound.finished = 1;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_FALL && prop.timer == 2 &&
           prop.rotation.y == 800);
    assert(fabsf(prop.velocity.y - 0.6588F) < 0.00001F);
    assert(!prop.sound && stops == 1 && moves == 2);
    assert(prop.spin.x == -200 && prop.spin.y == 200 && prop.spin.z == -300);
    /* once its timer passes one second, the prop moves to BOUNCE_REMOVE. the
     * next update deletes it */
    prop.timer = GAME_TICKS_PER_SECOND - 1;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_FALL && prop.rotation.y == 1000 &&
           prop.timer == GAME_TICKS_PER_SECOND);
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_REMOVE &&
           prop.timer == GAME_TICKS_PER_SECOND + 1 && prepared == 6);
    update_stage2_bounce(&prop);
    assert(removes == 1 && prepared == 6);

    /* the prop launches without a sound during attract playback. it also
     * launches silently when its sound_id is negative */
    prop.state = BOUNCE_IDLE;
    placement.flags = 0;
    attract_playback = 1;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && !prop.sound && plays == 1);
    prop.state = BOUNCE_IDLE;
    attract_playback = 0;
    prop.sound_id = -1;
    update_stage2_bounce(&prop);
    assert(prop.state == BOUNCE_AIRBORNE && !prop.sound && plays == 1);
    return 0;
}

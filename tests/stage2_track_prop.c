#include <assert.h>
#include "stages/kogane/track_prop.h"
#include "collision/bodies.h"

static TrackProp prop;
static SoundEffect sound;
static int played, prepared, positioned, deleted_sound, deleted_prop;

SoundEffect *play_effect(int type, Task *owner, Vec3 *position, int bank,
                         int id, int channel)
{
    assert(!type && owner == &prop.task && position == &prop.position);
    assert(bank == 16 && id == 28 && channel == -1);
    assert(prop.state == BOUNCE_IDLE && prop.timer == 0);
    assert(prop.velocity.x == 1 && prop.velocity.y == 2 &&
           prop.velocity.z == -2);
    assert(prop.spin.x == 300 && prop.spin.y == 400 && prop.spin.z == 500);
    ++played;
    return &sound;
}

void prepare_stage2_track_prop(TrackProp *p)
{
    assert(p == &prop);
    ++prepared;
}

void position_effect(SoundEffect *effect, Vec3 *position)
{
    assert(effect == &sound && !sound.finished && position == &prop.position);
    ++positioned;
}

void delete_task(Task *task)
{
    if (task == &sound.task) {
        assert(sound.finished);
        ++deleted_sound;
    } else {
        assert(task == &prop.task && prop.state == BOUNCE_REMOVE);
        ++deleted_prop;
    }
}

int main(void)
{
    KeyMotion track = {0};
    PairHit pair = {0};
    Hit ignored = {0}, impact = {0};

    track.frames = 3;
    prop.track = &track;
    prop.sound_id = 28;
    prop.timer = 12;
    /* only a hit from TASK_PLAYER launches the prop */
    prop.hits = &ignored;
    ignored.id = 105;
    update_stage2_track_prop(&prop);
    assert(prepared == 1 && !played && prop.state == BOUNCE_IDLE &&
           prop.frame == 1);

    ignored.next = &impact;
    impact.id = TASK_PLAYER;
    impact.data = &pair;
    pair.other_speed = 4;
    pair.other_direction.x = 0.25F;
    pair.other_direction.z = -0.5F;
    update_stage2_track_prop(&prop);
    assert(played == 1 && positioned == 1 && prepared == 2);
    assert(prop.state == BOUNCE_AIRBORNE && prop.sound == &sound &&
           prop.frame == 2);

    prop.contacts = &ignored;
    update_stage2_track_prop(&prop);
    assert(prop.frame == 0 && prop.state == BOUNCE_AIRBORNE && prop.timer == 1);
    assert(prop.position.x == 1 && prop.position.y == 2 - 0.098F &&
           prop.position.z == -2);
    assert(prop.rotation.x == 300 && prop.rotation.y == 400 &&
           prop.rotation.z == 500);

    prop.velocity.y = 0;
    sound.finished = 1;
    update_stage2_track_prop(&prop);
    assert(prop.state == BOUNCE_FALL && prop.timer == 2);
    assert(prop.velocity.y == 0.098F * 0.6F);
    assert(prop.spin.x == -200 && prop.spin.y == 200 && prop.spin.z == -300);
    assert(!prop.sound && deleted_sound == 1 && positioned == 2);

    /* once its timer passes one second, the prop moves to BOUNCE_REMOVE. the
     * next update deletes it */
    prop.timer = GAME_TICKS_PER_SECOND - 1;
    update_stage2_track_prop(&prop);
    assert(prop.state == BOUNCE_FALL && prop.timer == GAME_TICKS_PER_SECOND &&
           prop.velocity.y < 0);
    assert(prop.rotation.x == 400 && prop.rotation.y == 1000 &&
           prop.rotation.z == 700);
    update_stage2_track_prop(&prop);
    assert(prop.state == BOUNCE_REMOVE &&
           prop.timer == GAME_TICKS_PER_SECOND + 1 && !deleted_prop);
    update_stage2_track_prop(&prop);
    assert(deleted_prop == 1 && prepared == 6 && played == 1);

    /* a prop in BOUNCE_AIRBORNE times out the same way when it never lands */
    prop.state = BOUNCE_AIRBORNE;
    prop.timer = GAME_TICKS_PER_SECOND - 1;
    prop.contacts = 0;
    prop.velocity.y = -1;
    update_stage2_track_prop(&prop);
    assert(prop.state == BOUNCE_AIRBORNE &&
           prop.timer == GAME_TICKS_PER_SECOND && prop.velocity.y < -1);
    update_stage2_track_prop(&prop);
    assert(prop.state == BOUNCE_REMOVE &&
           prop.timer == GAME_TICKS_PER_SECOND + 1 && deleted_prop == 1 &&
           prepared == 8);
    update_stage2_track_prop(&prop);
    assert(deleted_prop == 2 && prepared == 8);
    return 0;
}

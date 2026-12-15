#include <assert.h>
#include "stages/reactive_prop.h"

static ReactiveProp prop;
static StageObjectPlacement placement;
static SoundEffect sound;
static Motion track;
static CollisionGroup primary, alternate;
static Model near_model, far_model;
static TextureList textures;
static Vec3 reference = {4, 2, -1};
static int prepared, played, moved, stopped, fading, lifted, broken, step;

void prepare_reactive_prop(ReactiveProp *p)
{
    assert(p == &prop);
    ++prepared;
}

SoundEffect *play_effect(int type, Task *parent, Vec3 *position, int bank,
                         int id, int channel)
{
    assert(parent == &prop.task && position == &prop.position && !prop.sound);
    assert(type == 0 && bank == 15 && id == 16 && channel == -1);
    ++played;
    return &sound;
}

void position_effect(SoundEffect *s, Vec3 *position)
{
    assert(s == &sound && !s->finished && position == &prop.position);
    ++moved;
}

void delete_task(Task *task)
{
    assert(task == &sound.task && sound.finished);
    ++stopped;
}

Task *create_fading_prop(Task *parent, float x, float y, float z)
{
    static const Vec3 points[] = {{11, 2, 13}, {-9, 2, 13}, {1, 2, -7}};
    Vec3 point = points[fading % 3];
    assert(parent == &prop.task && x == point.x && y == point.y &&
           z == point.z);
    ++fading;
    return 0;
}

Task *create_prop_items(Task *parent, float x, float y, float z)
{
    assert(parent == &prop.task && x == 1 && y == 17 && z == 3);
    assert(prop.state == REACTIVE_WAIT && !prop.track && prop.frame == 0);
    ++lifted;
    return 0;
}

Task *create_prop_effect(Task *parent, float x, float y, float z)
{
    assert(parent == &prop.task && x == 1 && y == 2 && z == 3 && !(broken & 1));
    ++broken;
    return 0;
}

Task *create_enemy_prop(Task *parent, float x, float y, float z)
{
    assert(parent == &prop.task && x == 1 && y == 2 && z == 3 && (broken & 1));
    ++broken;
    return 0;
}

Vec3 *get_stage_reference(void)
{
    assert(step == 0);
    step = 1;
    return &reference;
}

int njPushMatrixEx(void)
{
    assert(step == 1);
    step = 2;
    return 1;
}

void rotate_y(int angle)
{
    assert(step == 2 && angle == -1000);
    step = 3;
}

void transform_vector(Vec3 *src, Vec3 *dst)
{
    assert(step == 3 && src == dst && src->x == 3 && src->y == 0 &&
           src->z == -4);
    *dst = (Vec3){0, 0, -5};
    step = 4;
}

int njPopMatrixEx(void)
{
    assert(step == 4);
    step = 5;
    return 1;
}

float njUnitVector(Vec3 *v)
{
    assert(step == 5 && v->x == 0 && v->y == 0 && v->z == -5);
    v->z = -1;
    step = 6;
    return 5;
}

static void tick(int state)
{
    int before = prepared;
    update_reactive_prop(&prop);
    assert(prop.state == state && prepared == before + 1);
}

int main(void)
{
    Hit hit = {0}, player = {0};
    prop.position = (Vec3){1, 2, 3};
    prop.placement = &placement;
    prop.main_collision = &primary;
    prop.alt_collision = &alternate;
    prop.rotation.y = 1000;
    hit.tag = TAG_PROP_RELEASE;
    prop.hits = &hit;
    tick(REACTIVE_IDLE);

    /* a hit from TASK_PLAYER ends the scan of prop.hits, whether or not
     * sway_enabled is set. the release hit behind it is never read, though
     * priority would let it release the prop */
    player.id = TASK_PLAYER;
    player.next = &hit;
    prop.hits = &player;
    prop.priority = 1;
    tick(REACTIVE_IDLE);
    assert(!step);
    prop.sway_enabled = 1;
    placement.rotation.x = 5;
    prop.spring = 0.5F;
    prop.velocity.x = -90;
    tick(REACTIVE_IDLE);
    assert(step == 6 && !prop.settled);
    assert(prop.sway.x == -95 && prop.rotation.x == -95 &&
           prop.velocity.x == 50);
    prop.hits = 0;
    prop.sway.x = 0.05F;
    prop.velocity.x = 0.04F;
    tick(REACTIVE_IDLE);
    assert(prop.settled && !prop.sway.x && !prop.velocity.x);

    /* with priority set, TAG_PROP_RELEASE moves the prop to REACTIVE_RELEASE.
     * the release swaps in model_c, alt_c, textures_c, track_c and the
     * alternate collision. it then falls through REACTIVE_RESET to idle in the
     * same update */
    prop.hits = &hit;
    prop.sway_enabled = 0;
    prop.reacts_to_motion_tag = prop.reacts_to_delayed_release_tag = 1;
    prop.model_c = &near_model;
    prop.alt_c = &far_model;
    prop.textures_c = &textures;
    prop.track_c = &track;
    tick(REACTIVE_RELEASE);
    tick(REACTIVE_IDLE);
    assert(prop.near_model == &near_model && prop.far_model == &far_model);
    assert(prop.textures == &textures && prop.track == &track &&
           prop.collision == &alternate);
    assert(!prop.reacts_to_motion_tag && !prop.reacts_to_delayed_release_tag &&
           !prop.priority);
    assert(fading == 3 && played == 1 && moved == 1 && prop.sound == &sound);

    /* TAG_PROP_DELAYED_RELEASE moves the prop to REACTIVE_START_DELAY. that
     * state falls through to REACTIVE_WAIT, so frame advances in the same
     * update. the wait swaps in model_b, alt_b and textures_b only once frame
     * is above 90. update_reactive_prop spells that bound
     * 3 * GAME_TICKS_PER_SECOND */
    hit.tag = TAG_PROP_DELAYED_RELEASE;
    prop.reacts_to_delayed_release_tag = 1;
    prop.speed = 45;
    tick(REACTIVE_START_DELAY);
    tick(REACTIVE_WAIT);
    assert(lifted == 1 && prop.frame == 45 &&
           !prop.reacts_to_delayed_release_tag);
    tick(REACTIVE_WAIT);
    assert(prop.frame == 90 && fading == 3);
    tick(REACTIVE_IDLE);
    assert(!prop.near_model && !prop.far_model && !prop.textures);
    assert(fading == 6 && played == 1 && moved == 5);

    /* update_reactive_prop deletes prop.sound once it has finished, after the
     * state's step. REACTIVE_START_MOTION then starts a new one on the next
     * update */
    hit.tag = TAG_PROP_MOTION;
    prop.reacts_to_motion_tag = 1;
    sound.finished = 1;
    tick(REACTIVE_START_MOTION);
    assert(!prop.sound && stopped == 1 && moved == 5);
    sound.finished = 0;
    prop.model_b = &near_model;
    prop.alt_b = &far_model;
    prop.textures_b = &textures;
    prop.track_b = &track;
    track.frames = 10;
    prop.speed = 1;
    tick(REACTIVE_PLAY_MOTION);
    assert(!prop.hits && !prop.collision && !prop.frame &&
           !prop.reacts_to_motion_tag);
    assert(prop.textures == &textures && prop.track == &track);
    assert(broken == 2 && played == 2 && moved == 6);
    prop.frame = 5;
    tick(REACTIVE_PLAY_MOTION);
    assert(!prop.near_model && !prop.far_model);
    tick(REACTIVE_PLAY_MOTION);
    assert(prop.near_model == &near_model && prop.far_model == &far_model);
    tick(REACTIVE_PLAY_MOTION);
    assert(prop.frame == 8);
    tick(REACTIVE_FINISH_MOTION);
    tick(REACTIVE_IDLE);
    assert(prop.frame == 9 && prop.collision == &primary);

    prop.state = REACTIVE_START_MOTION;
    prop.track_b = 0;
    tick(REACTIVE_IDLE);
    assert(!prop.track && prop.collision == &primary && broken == 4 &&
           played == 2);
    return 0;
}

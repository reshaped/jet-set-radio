#include <assert.h>
#include "stages/benten/trigger.h"
#include "enemy/rivals/scene_trio.h"
#include "event/attract.h"
#include "player/player.h"

void update_contact_prop(TriggerProp *prop);
void update_proximity_prop(TriggerProp *prop);

static TriggerProp prop;
static Trio trio;
static EnemyTask owner;
static Player player;
static Motion motion;
static Hit hit;
static CollisionBody body;
static Segment segment;
static float distance;
static int depth, contacts, submissions, sounds, deletions, present, probes,
    bodies, refreshed;
int attract_playback;

void register_segment(Segment *s, Vec3 *from, Vec3 *to, Hit **hits, int id,
                      int mask)
{
    assert(s == &segment && hits == &trio.hits && mask == 99 && id == 77);
    assert(from->x == 1 && from->y == 5 && from->z == 3);
    assert(to->x == 4 && to->y == 4 && to->z == 6);
    ++probes;
}

void register_body_motion(CollisionBody *b, Motion *m, float frame, Hit **hits,
                          int id, Vec3 *points)
{
    assert(b == &body && m == &motion && !frame && !points &&
           hits == &trio.body_hits && id == 77);
    ++bodies;
}

void refresh_body_position(CollisionBody *b)
{
    assert(b == &body);
    ++refreshed;
}

Task *find_task(int id)
{
    assert(id == 106);
    return present ? (Task *)&player : 0;
}

int njPushMatrixEx(void)
{
    assert(!depth);
    ++depth;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth);
    --depth;
    return 1;
}
void njTranslateEx(Vec3 *v)
{
    assert(depth && v == &prop.position);
}
void njRotateEx(Angles *r, int order)
{
    assert(depth && r == &prop.rotation && !order);
}
void njScaleEx(Vec3 *v)
{
    assert(depth && v == &prop.scale);
}

void njGetMatrix(float matrix[4][4])
{
    assert(depth && matrix == prop.task.matrix &&
           (prop.task.flags & TASK_MATRIX));
}

float stage_reference_distance_sq(Vec3 *position)
{
    assert(depth && position == &prop.position);
    return distance;
}

void queue_prop_draw(Task *task, TextureList *list, Model *object, Motion *clip,
                     float frame)
{
    assert(depth && task == &prop.task && list == prop.textures &&
           object == prop.model);
    assert(clip == &motion && frame == prop.frame);
    ++submissions;
}

void register_body_track(CollisionBody *b, KeyMotion *track, float frame,
                         Hit **hits, int id, Vec3 *points)
{
    assert(depth && b == &body && !track && !frame && hits == &prop.hits &&
           id == 78 && !points);
    ++contacts;
    assert(contacts == submissions);
}

SoundEffect *play_effect(int type, Task *task, Vec3 *source, int bank, int id,
                         int channel)
{
    assert(!depth && !type && task == &prop.task && source == &prop.position);
    assert(bank == 16 && id == 31 && channel == -1 && prop.state == 1);
    ++sounds;
    return 0;
}

void delete_task(Task *task)
{
    assert(!depth && task == &prop.task);
    ++deletions;
}

int main(void)
{
    trio.task.id = 77;
    trio.enemy = &owner;
    trio.pose = &motion;
    trio.body = &body;
    trio.segment = &segment;
    trio.hits = trio.body_hits = &hit;
    owner.flags = 0x100;
    register_scene_enemy(&trio.task);
    assert(!trio.hits && !trio.body_hits && !probes && !bodies);
    owner.flags = 0;
    owner.position = (Vec3){1, 2, 3};
    trio.position = (Vec3){4, 5, 6};
    trio.state = TRIO_LEAVE;
    owner.distance = 49;
    register_scene_enemy(&trio.task);
    assert(probes == 1 && bodies == 1 && !refreshed);
    owner.distance = 50;
    trio.state = TRIO_TURN_AND_MOVE;
    trio.body_hits = &hit;
    register_scene_enemy(&trio.task);
    assert(probes == 1 && bodies == 1 && refreshed == 1 &&
           trio.body_hits == &hit);
    owner.distance = 70;
    register_scene_enemy(&trio.task);
    assert(!trio.body_hits && refreshed == 1);

    prop.motion = &motion;
    motion.frames = 3;
    prop.body = &body;
    prop.task.id = 78;
    prop.sound = 31;
    distance = 80000;
    update_contact_prop(&prop);
    assert(prop.state == 1 && !contacts);
    distance = 79999;
    update_contact_prop(&prop);
    assert(prop.state == 1 && contacts == 1);
    prop.hits = &hit;
    update_contact_prop(&prop);
    assert(prop.state == 2 && sounds == 1);
    update_contact_prop(&prop);
    update_contact_prop(&prop);
    assert(prop.state == 3 && prop.frame == 2 && contacts == 4);
    prop.state = 4;
    update_contact_prop(&prop);
    assert(deletions == 1 && contacts == 5);

    prop.state = 0;
    prop.frame = 0;
    distance = 2500;
    update_proximity_prop(&prop);
    update_proximity_prop(&prop);
    assert(prop.state == 1 && contacts == 5);
    distance = 2499;
    present = 1;
    player.position = (Vec3){6, 0, 8};
    update_proximity_prop(&prop);
    assert(prop.state == 1 && contacts == 6);
    player.position.x = 5;
    attract_playback = 1;
    update_proximity_prop(&prop);
    assert(prop.state == 2 && sounds == 1);
    update_proximity_prop(&prop);
    update_proximity_prop(&prop);
    player.position.x = 6;
    update_proximity_prop(&prop);
    assert(prop.state == 3 && prop.frame == 2);
    player.position.x = 7;
    update_proximity_prop(&prop);
    assert(prop.state == 4);
    update_proximity_prop(&prop);
    update_proximity_prop(&prop);
    assert(prop.state == 1 && prop.frame == 0);
    prop.state = 5;
    update_proximity_prop(&prop);
    assert(deletions == 2 && !depth);
    return 0;
}

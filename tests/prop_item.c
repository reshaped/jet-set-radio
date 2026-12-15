#include <assert.h>
#include "object/prop_items.h"

Vec3 prop_item_offset = {6, 0, 0};
static PropItem item;
static SoundEffect sound;
static Task group;
static int depth, spheres, bodies, prepared, children, moved, stopped, deleted;

int rand(void)
{
    return 16384;
}
int njPushMatrixEx(void)
{
    assert(!depth);
    ++depth;
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(!m && depth);
}
int njPopMatrixEx(void)
{
    assert(depth);
    --depth;
    return 1;
}
void njTranslateEx(Vec3 *p)
{
    assert(depth && (p == &item.position || p->x == 10));
}
void njRotateY(float (*m)[16], int y)
{
    assert(depth && !m && y == (int)(item.yaw * 65536.0F / 360));
}
void njRotateZ(float m[4][4], int z)
{
    assert(depth && !m && z == (int)(item.roll * 65536.0F / 360));
}
void njCalcPoint(float m[4][4], Vec3 *in, Vec3 *out)
{
    assert(depth && !m && in->x == 6);
    *out = (Vec3){10, 2, 3};
}

void register_sphere(Sphere *s, BoundingSphere *bounds, Hit **hits, int id,
                     int mask)
{
    assert(!depth && s == item.sphere && bounds->radius == 2 &&
           bounds->center.x == 10);
    assert(hits == &item.sphere_hits && id == 33 && mask == 1);
    ++spheres;
}

void register_body_track(CollisionBody *body, KeyMotion *track, float frame,
                         Hit **hits, int id, Vec3 *points)
{
    assert(depth && body == item.body && !track && !frame &&
           hits == &item.body_hits);
    assert(id == 33 && !points);
    ++bodies;
}

Task *create_prop_item(Task *p, float x, float y, float z)
{
    assert(p == &group && x == 4 && y == 5 && z == 6);
    ++children;
    return 0;
}

void delete_task(Task *t)
{
    if (t == &sound.task) {
        ++stopped;
    } else {
        assert(t == &item.task);
        ++deleted;
    }
}

void position_effect(SoundEffect *s, Vec3 *p)
{
    assert(s == &sound && p == &item.position);
    ++moved;
}

void prepare_prop_item(Task *task)
{
    assert(!depth && task == &item.task);
    ++prepared;
}

int main(void)
{
    Vec3 first = {1, 2, 3}, last = {4, 5, 6}, other = {7, 8, 9};
    Hit a = {0}, b = {0}, c = {0}, d = {0};
    item.task.id = 33;
    item.group = &group;
    item.sound = &sound;
    item.owner_id = 88;
    a.id = c.id = 88;
    b.id = d.id = 99;
    a.data = &first;
    c.data = &last;
    b.data = d.data = &other;
    a.next = &b;
    b.next = &c;
    c.next = &d;
    item.sphere_hits = &a;
    update_prop_item(&item.task);
    assert(item.ticks == 1 && item.state == 1 && item.roll == 20 &&
           item.yaw == 10);
    assert(!spheres && moved == 1);
    item.ticks = 3;
    sound.finished = 1;
    update_prop_item(&item.task);
    assert(spheres == 1 && bodies == 1 && !children && !item.sound &&
           stopped == 1);
    update_prop_item(&item.task);
    assert(children == 1 && prepared == 3);
    item.ticks = 119;
    update_prop_item(&item.task);
    assert(item.state == 1 && children == 2);
    update_prop_item(&item.task);
    assert(item.state == 2 && prepared == 5);
    update_prop_item(&item.task);
    assert(item.state == 3 && deleted == 1);
    return 0;
}

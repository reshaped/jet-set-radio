#include <assert.h>
#include "stages/flying_prop.h"
#include "stages/benten/props.h"
#include "stages/benten/breakable.h"

static FlyingProp flying;
static Stage3KnockProp placed;
static Stage3Breakable breakable;
static Motion motion;
static CollisionBody body;
static Model model;
static TextureList textures;
static int near, visible, view_tests, depth, matrices, submissions, contacts,
    sounds, deletions;
static float distance;
static Task *active;
static Hit **active_hits;

void draw_flying_prop(FlyingProp *prop)
{
    assert(prop == &flying);
}
void draw_stage3_knock_prop(Stage3KnockProp *prop)
{
    assert(prop == &placed);
}

int in_range_a(float x, float z)
{
    assert(!depth && !active->draw && x == 1 && z == 3);
    return near;
}

int in_view_a(Vec3 *position)
{
    assert(near && position->y == 2);
    ++view_tests;
    return visible;
}

int njPushMatrix(float (*matrix)[16])
{
    assert(!depth && !matrix);
    ++depth;
    return 1;
}

int njPopMatrix(unsigned count)
{
    assert(depth == 1 && count == 1);
    --depth;
    return 1;
}

int njPushMatrixEx(void)
{
    njPushMatrix(0);
    return 1;
}
int njPopMatrixEx(void)
{
    njPopMatrix(1);
    return 1;
}

void translate(float x, float y, float z)
{
    assert(depth && x == 1 && y == 2 && z == 3);
}

void njTranslateEx(Vec3 *p)
{
    translate(p->x, p->y, p->z);
}

void njRotateXYZ(float (*matrix)[16], int x, int y, int z)
{
    assert(depth && !matrix && x == 4 && y == 5 && z == 6);
}

void njRotateEx(Angles *r, int order)
{
    assert(!order);
    njRotateXYZ(0, r->x, r->y, r->z);
}

void scale_matrix(float x, float y, float z)
{
    assert(depth && x == 7 && y == 8 && z == 9);
}

void njScaleEx(Vec3 *s)
{
    scale_matrix(s->x, s->y, s->z);
}

void njGetMatrix(float matrix[4][4])
{
    assert(depth && matrix == active->matrix &&
           active->flags == (TASK_NEW | TASK_MATRIX));
    ++matrices;
}

float stage_reference_distance_sq(Vec3 *position)
{
    assert(depth && position->y == 2);
    return distance;
}

void queue_prop_draw(Task *task, TextureList *list, Model *object, Motion *clip,
                     float frame)
{
    assert(depth && task == active && list == &textures && object == &model);
    if (task == &placed.task) {
        assert(!clip && frame == 0);
    } else {
        assert(clip == &motion &&
               frame ==
                   (task == &flying.task ? flying.frame : breakable.frame));
    }
    ++submissions;
}

void register_body_track(CollisionBody *object, KeyMotion *track, float frame,
                         Hit **hits, int id, Vec3 *points)
{
    assert(depth && object == &body && !track && !frame && hits == active_hits);
    assert(id == active->id && !points);
    ++contacts;
    assert(submissions == contacts);
}

SoundEffect *play_effect(int type, Task *task, Vec3 *source, int bank, int id,
                         int channel)
{
    assert(!depth && !type && task == &breakable.task &&
           source == &breakable.position);
    assert(bank == 17 && id == 22 && channel == -1 && breakable.state == 1);
    ++sounds;
    return 0;
}

void delete_task(Task *task)
{
    assert(!depth && task == &breakable.task && breakable.state == 3);
    ++deletions;
}

#define SETUP(prop, task_id)                                                   \
    do {                                                                       \
        active = &(prop).task;                                                 \
        active->flags = TASK_NEW;                                              \
        active->id = (task_id);                                                \
        active_hits = &(prop).hits;                                            \
        (prop).position = (Vec3){1, 2, 3};                                     \
        (prop).rotation = (Angles){4, 5, 6};                                   \
        (prop).scale = (Vec3){7, 8, 9};                                        \
        (prop).model = &model;                                                 \
        (prop).textures = &textures;                                           \
        (prop).body = &body;                                                   \
    } while (0)

int main(void)
{
    Hit hit = {0};
    motion.frames = 5;
    SETUP(flying, 10);
    flying.motion = &motion;
    flying.frame = 2.5F;
    active->draw = delete_task;
    prepare_flying_prop(&flying);
    assert(!view_tests && !active->draw && !matrices);
    near = 1;
    prepare_flying_prop(&flying);
    assert(view_tests == 1 && !active->draw && !matrices);
    visible = 1;
    distance = 2500;
    prepare_flying_prop(&flying);
    assert(active->draw == (TaskCallback)draw_flying_prop && matrices == 1 &&
           !contacts);
    distance = 2499;
    prepare_flying_prop(&flying);
    assert(matrices == 2 && contacts == 1);
    flying.state = 1;
    prepare_flying_prop(&flying);
    assert(matrices == 3 && contacts == 1 && !depth);

    SETUP(placed, 11);
    prepare_stage3_knock_prop(&placed);
    assert(active->draw == (TaskCallback)draw_stage3_knock_prop &&
           matrices == 4 && contacts == 2);
    placed.state = 1;
    prepare_stage3_knock_prop(&placed);
    assert(matrices == 5 && contacts == 2 && !depth);
    near = 0;
    prepare_stage3_knock_prop(&placed);
    assert(!active->draw && matrices == 5);

    SETUP(breakable, 12);
    breakable.motion = &motion;
    breakable.flags = PROP_LOOP;
    update_stage3_breakable(active);
    assert(breakable.state == 1 && matrices == 6 && contacts == 3);
    distance = 2500;
    breakable.hits = &hit;
    hit.id = 105;
    breakable.frame = 3;
    update_stage3_breakable(active);
    assert(breakable.state == 1 && !sounds && breakable.frame == 0);
    hit.id = 106;
    update_stage3_breakable(active);
    assert(breakable.state == 2 && sounds == 1 && breakable.frame == 1);
    breakable.flags = PROP_STATIC;
    update_stage3_breakable(active);
    assert(breakable.state == 2 && breakable.frame == 1);
    breakable.flags = 0;
    breakable.frame = 3;
    update_stage3_breakable(active);
    assert(breakable.state == 3 && !deletions);
    update_stage3_breakable(active);
    assert(deletions == 1 && sounds == 1 && matrices == 11 && !depth);
    assert(contacts == 3 && submissions == contacts);
    return 0;
}

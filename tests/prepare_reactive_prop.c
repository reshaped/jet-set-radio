/* each stub checks step, its call's place in prepare_reactive_prop's order */
#include <assert.h>
#include "stages/reactive_prop.h"

int queue_busy;
static ReactiveProp prop;
static CollisionGroup group;
static Hit old_hit, hit;
static float reference_distance;
static unsigned step, draws, registrations;

float stage_reference_distance_sq(Vec3 *position)
{
    assert(step++ == 0 && position == &prop.position);
    return reference_distance;
}

int njPushMatrix(float (*matrix)[16])
{
    assert(step++ == 1 && !matrix);
    return 1;
}

void translate(float x, float y, float z)
{
    assert(step++ == 2 && x == 2.5F && y == -4.0F && z == 8.0F);
}

void njRotateXYZ(float (*matrix)[16], int x, int y, int z)
{
    assert(step++ == 3 && !matrix && x == 100 && y == -200 && z == 300);
}

void njGetMatrix(float matrix[4][4])
{
    assert(step++ == 4 && matrix == prop.task.matrix);
    assert(prop.task.flags == (TASK_NEW | TASK_MATRIX));
    matrix[3][1] = prop.position.y;
}

void register_collision_track(CollisionGroup *collision, KeyMotion *track,
                              float frame, Hit **hits, int id, Vec3 *points)
{
    assert(step == 5 && !queue_busy && collision == &group);
    assert(!track && frame == 0.0F && !points);
    assert(hits == &prop.hits && *hits == &old_hit && id == 37);
    *hits = &hit;
    ++registrations;
}

int njPopMatrix(unsigned count)
{
    assert(step++ == 5 && count == 1);
    assert(prop.hits == (registrations ? &hit : 0));
    return 1;
}

void init_reactive_command(ReactiveProp *p, ReactiveCommand *cmd)
{
    (void)p;
    (void)cmd;
}
void draw_reactive_command(ReactiveCommand *cmd)
{
    (void)cmd;
}
void destroy_reactive_command(ReactiveCommand *cmd)
{
    (void)cmd;
}

Command *create_command(Task *task, CommandCallback draw, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(step == 6 && task == &prop.task && size == sizeof(ReactiveCommand));
    assert(draw == (CommandCallback)draw_reactive_command);
    assert(init == (CommandInit)init_reactive_command);
    assert(destroy == (CommandCallback)destroy_reactive_command);
    ++draws;
    return 0;
}

/* prepare the prop with distance as its squared distance from the stage's
 * reference point. that point follows the skater or the active scene. the
 * prop draws inside 2500. it registers its collision unless it has none, or
 * the queue is busy */
static void check(float distance, int busy, CollisionGroup *collision)
{
    step = draws = registrations = 0;
    prop.task.flags = TASK_NEW;
    prop.task.id = 37;
    prop.position = (Vec3){2.5F, -4.0F, 8.0F};
    prop.rotation = (Angles){100, -200, 300};
    prop.collision = collision;
    prop.hits = &old_hit;
    prop.task.matrix[3][1] = 0;
    reference_distance = distance;
    queue_busy = busy;
    prepare_reactive_prop(&prop);
    assert(step == 6 && prop.task.matrix[3][1] == -4.0F);
    assert(draws == (distance < 2500.0F));
    assert(registrations == (collision && !busy));
}

int main(void)
{
    check(2499.0F, 0, &group);
    check(2500.0F, 0, &group);
    check(10.0F, 1, &group);
    check(2600.0F, 0, 0);
    return 0;
}

#include <assert.h>
#include "stages/stage_targets.h"
#include "task/draw.h"
#include "task/pool.h"

static StageTarget target;
static StageObject object;
static TargetAnchor anchor;
static TargetState normal_state, alternate_state;
static float transform[4][4], previous[4][4];
static TextureList textures[4];
static void *slots[] = {&textures[0], &textures[1], &textures[2], &textures[3]};
void **capture_slots[] = {&slots[0], &slots[1], &slots[2], &slots[3]};

static int alternate, anchored, fail_state, fail_anchor;

void delete_task(Task *task)
{
    assert(fail_state && task == &target.task);
    task->flags |= TASK_DELETE;
}
static enum {
    INITIAL,
    PUSHED,
    CREATED,
    POPPED,
    SEARCHED,
    ALLOCATED,
    TRANSFORMED,
    SAVING,
    IDENTITY,
    COPIED,
    DONE
} step;

int njPushMatrix(float (*matrix)[16])
{
    assert(alternate && !matrix && step == INITIAL);
    step = PUSHED;
    return 1;
}

int njPopMatrix(unsigned count)
{
    assert(alternate && count == 1 && step == CREATED);
    step = POPPED;
    return 1;
}

int njPushMatrixEx(void)
{
    if (step == INITIAL) {
        assert(!alternate);
        step = PUSHED;
    } else {
        assert(step == (anchored ? TRANSFORMED : SEARCHED));
        assert(target.transform == (anchored ? transform : 0));
        step = SAVING;
    }
    return 1;
}

int njPopMatrixEx(void)
{
    if (step == CREATED) {
        assert(!alternate);
        step = POPPED;
    } else {
        assert(step == COPIED);
        step = DONE;
    }
    return 1;
}

TargetState *create_standard_target(StageObject *arg)
{
    assert(!alternate && arg == &object && step == PUSHED);
    step = CREATED;
    return fail_state ? 0 : &normal_state;
}

TargetState *create_alternate_target(StageObject *arg)
{
    assert(alternate && arg == &object && step == PUSHED);
    step = CREATED;
    return &alternate_state;
}

TargetAnchor *find_target_anchor(Vec3 *position, Angles *rotation)
{
    assert(step == POPPED &&
           target.state == (alternate ? &alternate_state : &normal_state));
    assert(position == &object.position && rotation == &object.rotation);
    step = SEARCHED;
    return anchored ? &anchor : 0;
}

void *syMalloc(unsigned size)
{
    assert(anchored && size == sizeof(transform) && step == SEARCHED);
    if (fail_anchor) {
        anchored = 0;
        return 0;
    }
    step = ALLOCATED;
    return transform;
}

void target_anchor_transform(float matrix[4][4], Vec3 *position,
                             Angles *rotation, Vec3 *target_position,
                             Angles *target_rotation)
{
    assert(step == ALLOCATED && target.anchor == &anchor);
    assert(matrix == transform && matrix == target.transform);
    assert(position == &anchor.position && rotation == &anchor.rotation);
    assert(target_position == &object.position &&
           target_rotation == &object.rotation);
    matrix[3][0] = -position->x;
    step = TRANSFORMED;
}

#ifdef NONMATCHING
typedef NinjaMatrix MatrixArg;
#else
typedef float MatrixArg[4];
#endif

void njUnitMatrix(MatrixArg *matrix)
{
    assert(!matrix && step == SAVING);
    step = IDENTITY;
}

void njGetMatrix(MatrixArg *matrix)
{
    int row, col;
    unsigned flags = TASK_WHEN_BUSY | TASK_MATRIX;
#ifdef NONMATCHING
    flags |= TASK_DEFER_MATRIX;
#endif
    assert(matrix == MATRIX_ARG(target.task.matrix) && step == IDENTITY);
    assert(target.task.flags == flags);
    for (row = 0; row < 4; ++row) {
        for (col = 0; col < 4; ++col) {
            target.task.matrix[row][col] = row == col;
        }
    }
    step = COPIED;
}

static void check(int use_alternate, int use_anchor, int group)
{
    alternate = use_alternate;
    anchored = use_anchor;
    step = INITIAL;
    object.group = group;
    object.position = (Vec3){-14, 21.5F, 37};
    object.rotation = (Angles){17, -42, 133};
    anchor.position = (Vec3){24, -3, 15};
    anchor.rotation = (Angles){-21, 52, 91};
    target = (StageTarget){0};
    target.task.flags = TASK_WHEN_BUSY;
    /* each field below starts with a value that init_stage_target and
     * init_alternate_target must both overwrite */
    target.anchor = anchored ? 0 : &anchor;
    target.transform = previous;
    target.color = (TargetColor){0, 0, 1, 1};
    target.frame = 12;
    target.flash_timer = 31;
    transform[3][0] = 0;

    if (alternate) {
        init_alternate_target(&target.task, &object);
    } else {
        init_stage_target(&target.task, &object);
    }

    if (fail_state) {
        assert(step == POPPED && (target.task.flags & TASK_DELETE));
        return;
    }
    assert(step == DONE && target.object == &object);
    assert(target.state == (alternate ? &alternate_state : &normal_state));
    assert(object.group == group && target.textures == &textures[group]);
    assert(target.position.x == -14 && target.position.y == 21.5F &&
           target.position.z == 37);
    assert(target.rotation.x == 17 && target.rotation.y == -42 &&
           target.rotation.z == 133);
    assert(target.color.alpha == 1 && target.color.red == 1);
    assert(!target.color.green && !target.color.blue && !target.frame &&
           !target.flash_timer);
    assert(target.anchor == (anchored ? &anchor : 0));
    assert(target.transform == (anchored ? transform : 0));
    assert(transform[3][0] == (anchored ? -24 : 0));
    assert(target.task.matrix[0][0] == 1 && target.task.matrix[3][3] == 1);
}

int main(void)
{
    int group;
    for (group = 1; group <= 3; ++group) {
        check(0, 0, group);
        check(0, 1, group);
        check(1, 0, group);
        check(1, 1, group);
    }
    /* the port drops the anchor when syMalloc fails. it deletes a target
     * that gets no state. the original checks neither */
#ifdef NONMATCHING
    fail_anchor = 1;
    check(0, 1, 1);
    fail_state = 1;
    check(0, 0, 1);
#endif
    return 0;
}

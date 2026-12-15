#include <assert.h>
#include "enemy/final/stagelast_group.h"
#include "motion/allocate.h"
#include "motion/bake.h"

/* a completed target acts once its delay passes COMPLETION_DELAY ticks */
#define COMPLETION_DELAY (3 * GAME_TICKS_PER_SECOND)

/* a target with an odd index plays its moving sound while its
 * overlay_frame is below MOVING_SOUND_END */
#define MOVING_SOUND_END 259

static GroupTarget group;
static TargetState target;
static CollisionGroup collision;
static Hit hit;
static Model model, alternate;
static Motion base = {.frames = 4}, collision_base = {.frames = 4};
static Motion output = {.frames = 1}, collision_output = {.frames = 1};
static Motion overlay = {.frames = 3}, collision_overlay = {.frames = 3};
static Motion effect = {.frames = 3};
static SoundEffect moving, completion;
static float joint[4][4];
static int starts, moves, completions, positions;
static int allocations, layers, registrations, instances, transforms;
static int collision_frame, joint_frame;
static enum { IDLE, JOINT_READY, PUSHED, MATRIX_SET, TRANSFORMED } matrix_step;
static Motion *registered;

int queue_busy, attract_playback, stagelast_phase;
Motion *stagelast_group_overlays[4], *stagelast_group_collision_overlays[4];
JointMatrix stagelast_group_joints[] = {{1, joint}, {-1, 0}};
Vec3 stagelast_group_sound_positions[4];

static void reset(int index)
{
    group = (GroupTarget){0};
    group.task.id = 1701;
    group.index = index;
    group.model = &model;
    group.alternate_model = &alternate;
    group.motion = &base;
    group.collision_motion = &collision_base;
    group.effect_motion = &effect;
    group.collision = &collision;
    target = (TargetState){0};
    group.target = &target;
    stagelast_group_overlays[index] = &overlay;
    stagelast_group_collision_overlays[index] = &collision_overlay;
    moving = (SoundEffect){0};
    completion = (SoundEffect){0};
    queue_busy = attract_playback = stagelast_phase = 0;
    starts = moves = completions = positions = 0;
    allocations = layers = registrations = instances = transforms = 0;
    assert(matrix_step == IDLE);
}

SoundEffect *play_effect(int type, Task *owner, Vec3 *position, int bank,
                         int sound, int channel)
{
    assert(!type && owner == &group.task && bank == 17 && channel == -1);
    if (sound == 13) {
        assert((group.index & 1) &&
               position == &stagelast_group_sound_positions[group.index]);
        ++starts;
        return &moving;
    }
    assert(sound == 14 && position == &target.center && !attract_playback);
    ++completions;
    return &completion;
}

void position_effect(SoundEffect *sound, Vec3 *position)
{
    if (sound == &moving) {
        assert(position == &stagelast_group_sound_positions[group.index]);
        ++moves;
    } else {
        assert(sound == &completion && position == &target.center);
        ++positions;
    }
}

void delete_task(Task *task)
{
    assert(task == &group.task || task == &moving.task ||
           task == &completion.task);
    assert(!(task->flags & TASK_DELETE));
    task->flags |= TASK_DELETE;
}

void register_collision_motion(CollisionGroup *object, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
    assert(!queue_busy && object == &collision &&
           motion == group.collision_motion);
    assert(frame == group.frame && hits == &group.hits && id == 1701 &&
           !points);
    *hits = &hit;
    registered = motion;
    collision_frame = group.frame;
    ++registrations;
}

void njGetMatrix(float matrix[4][4])
{
    assert(group.task.flags & TASK_MATRIX);
    assert(matrix == group.task.matrix && registrations == transforms + 1);
    matrix[0][0] = (float)registrations;
}

Motion *allocate_motion(Model *object, Motion *source, unsigned frames)
{
    assert(frames == 1 && allocations < 2);
    if (++allocations == 1) {
        assert(object == &model && source == &base);
        return &output;
    }
    assert(object == &alternate && source == &collision_base);
    return &collision_output;
}

int bake_layers(Model *object, Motion *out, int frame, Motion *source,
                float source_frame, Motion *layer, float layer_frame)
{
    assert(frame == 0 && source_frame == group.base_frame &&
           layer_frame == group.overlay_frame);
    if (layers % 2 == 0) {
        assert(object == &model && out == &output && source == &base &&
               layer == &overlay);
    } else {
        assert(object == &alternate && out == &collision_output &&
               source == &collision_base && layer == &collision_overlay);
    }
    ++layers;
    return 1;
}

int motion_matrices(Model *object, Motion *motion, float frame,
                    JointMatrix *targets)
{
    assert(object == &model && motion == group.motion && frame == group.frame);
    assert(targets == stagelast_group_joints && matrix_step == IDLE &&
           !queue_busy);
    assert(group.task.matrix[0][0] == registrations);
    matrix_step = JOINT_READY;
    joint_frame = group.frame;
    return 1;
}

int njPushMatrixEx(void)
{
    assert(matrix_step == JOINT_READY);
    matrix_step = PUSHED;
    return 1;
}

void njSetMatrix(float dest[4][4], float src[4][4])
{
    assert(matrix_step == PUSHED && !dest && src == joint);
    matrix_step = MATRIX_SET;
}

void transform_target(TargetState *state)
{
    assert(matrix_step == MATRIX_SET && state == &target);
    ++transforms;
    matrix_step = TRANSFORMED;
}

void update_target_instance(TargetState *state, int *result)
{
    assert(matrix_step == TRANSFORMED && state == &target &&
           !target.completed && !result);
    ++instances;
}

int njPopMatrixEx(void)
{
    assert(matrix_step == TRANSFORMED);
    matrix_step = IDLE;
    return 1;
}

static void moving_target(void)
{
    reset(3);
    queue_busy = 1;
    group.frame = 3;
    group.effect_frame = 2.5F;
    group.overlay_frame = MOVING_SOUND_END - 1;
    update_group_target(&group);
    assert(!group.frame && starts == 1 && group.moving_sound == &moving);
    update_group_target(&group);
    assert(moves == 1 && group.frame == 1 && group.effect_frame == 2.5F);
    moving.finished = 1;
    update_group_target(&group);
    assert(!group.moving_sound && (moving.task.flags & TASK_DELETE));
    assert(!registrations && !transforms && !instances && !group.task.flags);

    queue_busy = 0;
    group.overlay_frame = MOVING_SOUND_END;
    update_group_target(&group);
    assert(starts == 1 && group.effect_frame == 0.5F && group.hits == &hit);
    assert(registered == &collision_base && collision_frame == 3 &&
           joint_frame == 3);
    update_group_target(&group);
    assert(group.effect_frame == 1.5F && !group.frame && !group.delay);
    assert(registrations == 2 && transforms == 2 && instances == 2 &&
           matrix_step == IDLE);
}

static void completion_cycle(void)
{
    reset(2);
    target.completed = 1;
    stagelast_phase = 3;
    group.delay = COMPLETION_DELAY - 1;
    queue_busy = 1;
    update_group_target(&group);
    assert(group.delay == COMPLETION_DELAY - 1 && !registrations &&
           !allocations && group.frame == 1);
    queue_busy = 0;
    update_group_target(&group);
    assert(group.delay == COMPLETION_DELAY && !allocations && !layers &&
           !group.effect_frame);
    assert(stagelast_phase == 3 && !starts && !completions && !instances);
    update_group_target(&group);
    assert(group.delay == COMPLETION_DELAY + 1 && allocations == 2 &&
           layers == 2 && stagelast_phase == 4);
    assert(group.motion == &output && group.base == &base &&
           group.overlay == &overlay);
    assert(group.collision_motion == &collision_output &&
           group.collision_base == &collision_base);
    assert(group.collision_overlay == &collision_overlay &&
           !group.overlay_frame);
    assert(registered == &collision_base && collision_frame == 3 &&
           group.base_frame == 3);
    assert(!joint_frame && !group.frame && completions == 1 && positions == 1);
    assert(group.completion_sound == &completion);

    update_group_target(&group);
    assert(registered == &collision_output && !collision_frame &&
           !group.base_frame);
    assert(group.overlay_frame == 1 && positions == 2 && layers == 4);
    completion.finished = 1;
    update_group_target(&group);
    assert(!group.completion_sound && (completion.task.flags & TASK_DELETE));
    assert(group.overlay_frame == 2 && !(group.task.flags & TASK_DELETE));
    update_group_target(&group);
    assert((group.task.flags & TASK_DELETE) && group.overlay_frame == 2);
    assert(stagelast_phase == 4 && layers == 8 && transforms == 5);
    assert(!instances && matrix_step == IDLE);
}

static void final_phase(void)
{
    reset(1);
    attract_playback = 1;
    target.completed = 1;
    stagelast_phase = 4;
    group.delay = COMPLETION_DELAY;
    update_group_target(&group);
    assert(stagelast_phase == 5 && starts == 1 && !completions &&
           !group.completion_sound);
    assert(!(group.task.flags & TASK_DELETE) && layers == 2);
    update_group_target(&group);
    assert((group.task.flags & TASK_DELETE) && !group.overlay_frame &&
           group.base_frame == 1);
    assert(allocations == 2 && layers == 4 && moves == 1);
    assert(transforms == 2 && matrix_step == IDLE);
}

int main(void)
{
    moving_target();
    completion_cycle();
    final_phase();
    return 0;
}

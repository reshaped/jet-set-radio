#include <assert.h>
#include "enemy/squad/guard_command.h"
#include "enemy/onishima/onishima.h"
#include "enemy/turban/turban.h"
#include "motion/bake.h"
#include "motion/mix.h"

static Onishima onishima;
static Turban turban;
static EnemyTask owner;
static GuardMember guard;
static CollisionBody extra;
static Model model;
/* the animations write pose from the other three */
static Motion pose, overlay_motion, base_motion, blend_motion;
static Vec3 joint_positions[3];
static JointPoints joints[] = {{5, 1, 0, joint_positions + 2},
                               {10, 1, 0, joint_positions + 1},
                               {13, 1, 0, joint_positions},
                               {-1, 0, 0, 0}};
JointPoints *guard_joint_targets = joints;
static int switched, steps, copies, mixes, layers;
static int commands, refreshes, registrations, bodies, depth;

static void step_onishima(Task *task)
{
    assert(task == &onishima.task && !switched && onishima.animation == 0);
    ++steps;
}

static void step_onishima_switched(Task *task)
{
    assert(task == &onishima.task && switched && onishima.animation == 1);
    assert(!onishima.started &&
           onishima.previous_animation == onishima.animation);
    assert(!onishima.frame && !onishima.blend_frame && !onishima.overlay_frame);
    assert(!onishima.blend && !onishima.overlay && !onishima.effect_motion);
    ++steps;
}

static void step_turban(Task *task)
{
    assert(task == &turban.task && !switched && turban.animation == 0);
    ++steps;
}

static void step_turban_switched(Task *task)
{
    assert(task == &turban.task && switched && turban.animation == 1);
    assert(!turban.started && turban.previous_animation == turban.animation);
    assert(!turban.frame && !turban.blend_frame && !turban.overlay_frame);
    assert(!turban.blend && !turban.overlay && !turban.effect_motion);
    ++steps;
}

/* each table steps animation 0 while it holds, then animation 1 after a
 * switch. the switch clears the frames and motions before the step */
TaskCallback onishima_motion_steps[] = {step_onishima, step_onishima_switched};
TaskCallback turban_motion_steps[TURBAN_ANIM_COUNT] = {step_turban,
                                                       step_turban_switched};

int copy_motion_frame(Model *m, Motion *out, int frame, Motion *src,
                      unsigned index)
{
    assert(m == onishima.model && out == &pose && src == &base_motion);
    assert(!frame && index == (switched ? 0 : 2));
    ++copies;
    return 1;
}
int bake_mix(Model *m, Motion *out, int frame, Motion *base, float base_frame,
             Motion *other, float other_frame, float weight)
{
    assert(m == onishima.model && out == &pose && !frame);
    assert(base == &base_motion && base_frame == 2.75F);
    assert(other == &blend_motion && other_frame == 2 && weight == 0.25F);
    ++mixes;
    return 1;
}
int bake_layers(Model *m, Motion *out, int frame, Motion *base,
                float base_frame, Motion *overlay, float overlay_frame)
{
    assert(m == onishima.model && out == &pose && !frame);
    assert(base == out && !base_frame);
    assert(overlay == &overlay_motion && overlay_frame == 5);
    assert(mixes == layers + 1);
    ++layers;
    return 1;
}
int njPushMatrixEx(void)
{
    ++depth;
    return 1;
}
int njPopMatrixEx(void)
{
    assert(depth == 1);
    --depth;
    return 1;
}
void njUnitMatrix(float m[4][4])
{
    assert(!m && depth == 1);
}
void njTranslateEx(Vec3 *v)
{
    assert(v == &joint_positions[2 - guard.member.action_data[0]] &&
           depth == 1);
}
int motion_points(Model *m, Motion *motion, float frame, JointPoints **targets)
{
    assert(m == guard.member.model && motion == guard.member.motion && !frame);
    assert(targets == &guard_joint_targets);
    assert(*targets == joints);
    return 1;
}
void register_body_motion(CollisionBody *body, Motion *motion, float frame,
                          Hit **hits, int id, Vec3 *points)
{
    assert(body == &extra && !motion && !frame && !points && id == 42);
    assert(hits == &guard.extra_hits && depth == 1);
    ++bodies;
}
void refresh_body_position(CollisionBody *body)
{
    assert(body == &extra);
    ++refreshes;
}
void register_member_collision(Task *task)
{
    assert(task == &guard.member.task && !depth);
    ++registrations;
}
void init_guard_command(Task *task, Command *entry)
{
    (void)task;
    (void)entry;
}
void destroy_guard_command(Command *entry)
{
    (void)entry;
}
void draw_guard_command(Command *entry)
{
    (void)entry;
}
Command *create_command(Task *task, CommandCallback execute, CommandInit init,
                        CommandCallback destroy, unsigned size)
{
    assert(task == &guard.member.task && execute == draw_guard_command);
    assert(init == init_guard_command && destroy == destroy_guard_command);
    assert(size == sizeof(GuardCommand));
    ++commands;
    return 0;
}

int main(void)
{
    onishima.model = turban.model = &model;
    onishima.owner = &owner;
    onishima.motion = &pose;
    onishima.base = &base_motion;
    guard.member.model = &model;
    guard.member.motion = &pose;
    owner.position.x = 17;
    owner.position.y = 3;
    owner.position.z = 99;
    /* ENEMY_DEPARTED or ENEMY_HIDDEN stops the animation before it steps */
    owner.flags = ENEMY_DEPARTED;
    animate_onishima(&onishima.task);
    owner.flags = ENEMY_HIDDEN;
    animate_onishima(&onishima.task);
    assert(!steps && onishima.previous_position.x == 0);
    owner.flags = 0;
    onishima.frame = 2.75F;
    animate_onishima(&onishima.task);
    assert(steps == 1 && copies == 1 && onishima.previous_position.x == 17);
    assert(onishima.previous_position.y == 3 &&
           onishima.previous_position.z == 99);
    onishima.blend = &blend_motion;
    onishima.overlay = onishima.effect_motion = &overlay_motion;
    onishima.weight = 0.25F;
    onishima.blend_frame = 2;
    onishima.overlay_frame = 5;
    animate_onishima(&onishima.task);
    assert(steps == 2 && mixes == 1 && layers == 1 && copies == 1);
    onishima.started = onishima.animation = switched = 1;
    animate_onishima(&onishima.task);
    assert(steps == 3 && mixes == 1 && layers == 1 && copies == 2);

    switched = steps = copies = mixes = layers = 0;
    turban.owner = &owner;
    turban.motion = &base_motion;
    turban.pose = &pose;
    owner.flags = ENEMY_DEPARTED;
    animate_turban(&turban);
    owner.flags = ENEMY_HIDDEN;
    animate_turban(&turban);
    assert(!steps && !turban.previous_position.x);
    owner.flags = 0;
    turban.frame = 2.75F;
    animate_turban(&turban);
    assert(steps == 1 && copies == 1 && turban.previous_position.x == 17);
    assert(turban.previous_position.y == 3 && turban.previous_position.z == 99);
    turban.blend = &blend_motion;
    turban.overlay = &overlay_motion;
    turban.effect_motion = &overlay_motion;
    turban.weight = 0.25F;
    turban.blend_frame = 2;
    turban.overlay_frame = 5;
    animate_turban(&turban);
    assert(steps == 2 && mixes == 1 && layers == 1 && copies == 1);
    turban.started = turban.animation = switched = 1;
    animate_turban(&turban);
    assert(steps == 3 && mixes == 1 && layers == 1 && copies == 2);

    /* a guard with a first or second motion registers its extra body. only
     * a guard nearer than 500 queues a command */
    guard.member.task.id = 42;
    guard.member.extra = &extra;
    guard.member.point.distance = 500;
    register_guard_collision(&guard.member.task);
    assert(!bodies && !commands && refreshes == 1 && registrations == 1);
    guard.member.point.distance = 499;
    guard.first = &pose;
    register_guard_collision(&guard.member.task);
    guard.first = 0;
    guard.member.action_data[0] = GUARD_EXTRA_JOINT_10;
    guard.second = &pose;
    register_guard_collision(&guard.member.task);
    assert(!depth && bodies == 2 && commands == 2 && refreshes == 1 &&
           registrations == 3);
    guard.member.action_data[0] = GUARD_EXTRA_JOINT_13;
    guard.first = &pose;
    guard.member.point.distance = 501;
    register_guard_collision(&guard.member.task);
    assert(!depth && bodies == 3 && commands == 2 && refreshes == 1 &&
           registrations == 4);
    return 0;
}

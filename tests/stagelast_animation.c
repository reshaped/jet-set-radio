#include <assert.h>
#include "enemy/final/stagelast_alt.h"
#include "motion/mix.h"

void animate_set00(Set00Task *actor);

int stagelast_phase, stagelast_contact, queue_busy;
Model *stagelast_set17_model;
Motion *stagelast_set17_motions[4], *stagelast_group_collision_motions[6];
Set00TaskStep stagelast_set00_steps[4];
float stagelast_joint63[4][4];
float stagelast_alt_frame_steps[6] = {0, 0, 0, 0.5F, 1.25F, 1};
JointMatrix stagelast_alt_targets[1];

static Set00Task actor;
static int starts, copies, mixes, advances, finished, steps;
static LastGroup group;
static int transforms, registrations, updates, matrices;

int copy_motion_frame(Model *model, Motion *out, int frame, Motion *source,
                      unsigned index)
{
    assert(model == stagelast_set17_model && frame == 0);
    if (out == actor.from) {
        assert(source == actor.current && !index && !actor.weight &&
               !actor.frame);
        ++starts;
    } else {
        assert(out == actor.current && source == actor.motion &&
               index == (unsigned)actor.frame);
        ++copies;
    }
    return 1;
}

int bake_mix(Model *model, Motion *out, int frame, Motion *base,
             float base_frame, Motion *other, float other_frame, float weight)
{
    assert(model == stagelast_set17_model && out == actor.current && !frame);
    assert(base == actor.from && !base_frame && other == actor.motion);
    assert(other_frame == actor.frame && weight == actor.weight);
    ++mixes;
    return 1;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(motion == actor.motion && frame == &actor.frame && speed == 1 &&
           clamp == 1);
    *frame += speed;
    ++advances;
    return finished;
}

static void step_actor(Set00Task *owner)
{
    assert(owner == &actor && finished);
    ++steps;
}

static void test_animation(void)
{
    Model model = {0};
    Motion current = {0}, from = {0}, chosen = {0};
    stagelast_set17_model = &model;
    stagelast_set17_motions[3] = &chosen;
    stagelast_set00_steps[3] = step_actor;
    actor.current = &current;
    actor.from = &from;
    actor.state = 3;
    actor.reserved_after_state = 42;
    actor.frame = 12;
    actor.weight = 1;
    animate_set00(&actor);
    assert(actor.previous == 3 && !actor.reserved_after_state &&
           actor.motion == &chosen);
    assert(!actor.frame && actor.weight == 0.2F && starts == 1 && mixes == 1);
    actor.weight = 0.8F;
    animate_set00(&actor);
    assert(actor.weight == 1 && mixes == 2 && !copies && !advances);
    actor.weight = 0.9F;
    actor.frame = 3.75F;
    animate_set00(&actor);
    assert(actor.weight > 1 && copies == 1 && !advances);
    animate_set00(&actor);
    assert(copies == 2 && advances == 1 && !steps && actor.frame == 4.75F);
    finished = 1;
    animate_set00(&actor);
    assert(copies == 3 && advances == 2 && steps == 1 && starts == 1);
}

void set_stagelast_matrix(float matrix[4][4])
{
    assert(matrix == stagelast_joint63);
    assert((group.flags & 1) &&
           group.collision_motion == stagelast_group_collision_motions[5]);
    ++transforms;
}

void register_collision_motion(CollisionGroup *which, Motion *motion,
                               float frame, Hit **hits, int id, Vec3 *points)
{
    assert(!queue_busy && motion == group.collision_motion &&
           frame == group.frame);
    assert(which == (group.flags & 1 ? group.alternate : group.base));
    assert(hits ==
           (!(group.flags & 1) && stagelast_phase == 4 ? &group.hits : 0));
    assert(id == group.task.id && !points);
    ++registrations;
}

int motion_matrices(Model *model, Motion *motion, float frame,
                    JointMatrix *targets)
{
    assert(model == group.model && motion == group.motion &&
           frame == group.frame);
    assert(group.flags & 1);
    assert(!queue_busy && targets == stagelast_alt_targets);
    ++updates;
    return 1;
}

void njGetMatrix(float matrix[4][4])
{
    assert(group.task.flags & TASK_MATRIX);
    assert(matrix == group.task.matrix);
    ++matrices;
}

static void test_alternate(void)
{
    CollisionGroup base = {0}, alternate = {0};
    Motion motion = {0}, first = {0}, second = {0};
    Hit hit = {0};
    group.task.id = 123;
    group.base = &base;
    group.alternate = &alternate;
    group.motion = &motion;
    group.collision_motion = &first;
    group.flags = 2;
    motion.frames = 3;
    stagelast_group_collision_motions[5] = &second;
    stagelast_phase = 3;
    update_stagelast_alt(&group);
    assert(group.frame == 0.5F && registrations == 1 && !transforms);
    stagelast_phase = 4;
    /* only a hit from TASK_PLAYER makes contact */
    hit.id = 105;
    group.hits = &hit;
    update_stagelast_alt(&group);
    assert(!stagelast_contact && group.frame == 1.75F);
    hit.id = TASK_PLAYER;
    update_stagelast_alt(&group);
    assert(stagelast_contact && !group.frame && registrations == 3);
    queue_busy = 1;
    stagelast_phase = 5;
    update_stagelast_alt(&group);
    assert(transforms == 1 && group.flags == 3 && group.frame == 1);
    assert(!updates && registrations == 3 && matrices == 4);
    queue_busy = 0;
    update_stagelast_alt(&group);
    assert(transforms == 1 && updates == 1 && registrations == 4 &&
           matrices == 5);
}

static void test_texture_cycle(void)
{
    TextureName names[7];
    TextureList list = {names, 7};
    int i, count;
    for (count = 0; count <= 6; ++count) {
        for (i = 0; i < 7; ++i) {
            names[i].filename = &names[i];
            names[i].attributes = 10 + i;
            names[i].address = 20 + i;
        }
        cycle_set00_textures(&actor, &list, count);
        for (i = 0; i < 7; ++i) {
            int source = i < count ? (i + 1) % count : i;
            assert(names[i].filename == &names[source]);
            assert(names[i].attributes == 10 + source);
            assert(names[i].address == 20 + source);
        }
    }
}

int main(void)
{
    test_animation();
    test_alternate();
    test_texture_cycle();
    return 0;
}

#include <assert.h>
#include "enemy/final/stagelast_set00.h"
#include "motion/mix.h"

void animate_set00(Set00Task *actor);

static Model model;
static Motion current, from, selected;
static Set00Task actor;
static int copies, mixes, advances, callbacks, finished;

static void enter_next(Set00Task *task)
{
    assert(task == &actor && finished);
    ++callbacks;
}

Model *stagelast_set17_model = &model;
Motion *stagelast_set17_motions[] = {0, &selected};
Set00TaskStep stagelast_set00_steps[] = {0, enter_next};

int copy_motion_frame(Model *m, Motion *out, int frame, Motion *source,
                      unsigned index)
{
    assert(m == &model && frame == 0);
    if (out == &from) {
        assert(source == &current && !index);
        assert(actor.frame == 0 && actor.weight == 0);
    } else {
        assert(out == &current && source == &selected &&
               index == (unsigned)actor.frame);
    }
    ++copies;
    return 1;
}

int bake_mix(Model *m, Motion *out, int frame, Motion *base, float first,
             Motion *other, float last, float weight)
{
    assert(m == &model && out == &current && frame == 0);
    assert(base == &from && first == 0 && other == &selected);
    assert(last == actor.frame && weight == actor.weight);
    ++mixes;
    return 1;
}

int advance_motion(Motion *motion, float *frame, float speed, int clamp)
{
    assert(motion == &selected && frame == &actor.frame);
    assert(speed == 1 && clamp == MOTION_CLAMP);
    ++advances;
    *frame += speed;
    return finished;
}

int main(void)
{
    actor.current = &current;
    actor.from = &from;
    actor.state = 1;
    actor.reserved_after_state = 9;
    actor.frame = 5;
    actor.weight = 1;
    animate_set00(&actor);
    assert(actor.previous == 1 && actor.reserved_after_state == 0 &&
           actor.motion == &selected);
    assert(copies == 1 && mixes == 1 && actor.frame == 0 &&
           actor.weight == 0.2F);
    actor.frame = 4.5F;
    actor.weight = 0.8F;
    animate_set00(&actor);
    assert(copies == 1 && mixes == 2 && actor.weight == 1.0F && !advances);
    actor.weight = 0.95F;
    animate_set00(&actor);
    assert(copies == 2 && mixes == 2 && !advances && actor.weight > 1);
    animate_set00(&actor);
    assert(copies == 3 && advances == 1 && !callbacks);
    finished = 1;
    animate_set00(&actor);
    assert(copies == 4 && advances == 2 && callbacks == 1);
    return 0;
}

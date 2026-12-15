#include <assert.h>
#include "save/models.h"

static int draws, stills, level;
static float drawn_frame;

int draw_motion(Model *model, Motion *motion, float frame, int mode)
{
    assert(model && frame >= 0 && frame < motion->frames && mode == MESH_EASY);
    drawn_frame = frame;
    ++draws;
    return 1;
}

void njCnkEasyDrawObject(Model *model)
{
    assert(model && !level);
    ++stills;
}

int njPushMatrix(NinjaMatrix *matrix)
{
    assert(!matrix);
    return ++level;
}

int njPopMatrix(unsigned count)
{
    assert(level == 1 && count == 1);
    return --level;
}

void translate(float x, float y, float z)
{
    assert(level == 1 && x == 0 && y == 0 && z == 0.25F);
}

int main(void)
{
    Model model = {0}, *object = &model;
    Motion motion = {.frames = 4}, *slot = &motion;
    Model **objects[] = {&object, &object, 0};
    Motion **motions[] = {0, &slot};
    Model **single[] = {&object};
    Motion **animated[] = {&slot, 0};

    assert(!animate_loop(objects, motions, 6.5F));
    assert(stills == 1 && draws == 1 && drawn_frame == 2);
    assert(!animate_raised(objects, motions, 9, 1));
    assert(stills == 2 && draws == 2 && drawn_frame == 1 && !level);
    assert(!animate_range(single, animated, 3, 0, 0, 1));
    assert(draws == 3 && drawn_frame == 3 && !level);
    assert(!animate_range(objects, motions, 0, 0, 4, 1));
    assert(!animate_range(objects, motions, 0, 0, -1, 1));
    assert(!animate_range(0, 0, 0, 0, 0, 0));
    assert(animate_loop(objects, motions, -1));
    assert(animate_loop(objects, motions, 0x1p31F));
    motion.frames = 0;
    assert(animate_loop(objects, motions, 2));
    assert(animate_selection(objects, motions, 2, 1));
    assert(animate_raised(objects, motions, 2, 1));
    assert(animate_range(objects, motions, 2, 1, 1, 1));
    slot = 0;
    assert(animate_once(objects, animated, 0));
    assert(draws == 3 && !level);
    return 0;
}

#include <assert.h>
#include "draw/fade.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "input/input.h"
#include "menu/logo.h"
#include "sh4zam_splash.h"
#include "task/factories.h"

Buttons buttons[INPUT_PAD_COUNT];
static FadeTask fade;
static int available, loaded, draws, fades;

Task *create_camera_task(Task *parent, TaskCallback update, TaskCallback draw,
                         TaskCallback init, TaskCallback destroy, unsigned size)
{
    return parent;
}

Task *create_fade_task(Task *parent)
{
    return &fade.task;
}

void begin_fade(FadeTask *task, unsigned color, float step)
{
    assert(task == &fade && loaded);
    assert(fades == 0 ? step < 0 : step > 0);
    ++fades;
    task->state = FADE_RUNNING;
}

int get_fade_state(FadeTask *task)
{
    return task->state;
}

int sh4zam_splash_load(void)
{
    assert(!loaded);
    loaded = available;
    return loaded;
}

void sh4zam_splash_draw(void)
{
    assert(loaded);
    ++draws;
}

void sh4zam_splash_release(void)
{
    loaded = 0;
}

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}
void translate(float x, float y, float z)
{
}
void rotate_y(int angle)
{
}
void njGetMatrix(NJS_MATRIX *matrix)
{
}
void njCnkSetSimpleLight(float x, float y, float z)
{
}
void njCnkSetSimpleLightIntensity(float diffuse, float ambient)
{
}
void njInitCamera(Camera *camera)
{
}
void njSetCamera(Camera *camera)
{
}

static void play(int load, unsigned skip, int when)
{
    OpeningLogo logo = {0};
    available = load;
    draws = fades = 0;
    for (int tick = 0; tick < 150 && !(logo.task.flags & TASK_DELETE); ++tick) {
        buttons[0].pressed = tick == when ? skip : 0;
        update_opening_logo(&logo.task);
        draw_opening_logo(&logo.task);
        if (tick >= 2) {
            fade.state = FADE_IDLE;
        }
    }
    assert(logo.task.flags & TASK_DELETE);
    assert(fades == 2 * load && loaded == load);
    if (!load) {
        assert(!draws);
    } else if (skip) {
        assert(draws >= when && draws <= when + 3);
    } else {
        assert(draws >= 120);
    }
    destroy_opening_logo(&logo.task);
    assert(!loaded);
}

int main(void)
{
    play(1, 0, 0);
    play(1, PAD_A, 1);
    play(1, PAD_START, 10);
    play(0, 0, 0);
    return 0;
}

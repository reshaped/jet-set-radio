/* the fade task draws a black quad over the whole screen. a fade moves the
 * quad's opacity by a step each tick. the opacity stays where a fade leaves
 * it */
#include "draw/ninja_state.h"
#include "draw/fade.h"
#include "draw/render.h"
#include "task/factories.h"
#include "task/scene.h"

/* the depth the quad draws at */
#define FADE_Z 10

void njFadeDisable(void);

static inline void start_fade(FadeTask *fade, unsigned color, float step)
{
    fade->color = color;
    fade->state = FADE_RUNNING;
    fade->step = step;
    if (fade->step >= 0) {
        fade->opacity = 0;
        fade->visible = 1;
    } else {
        fade->opacity = 1;
    }
}

static inline int fade_state(FadeTask *fade)
{
    return fade->state;
}

void begin_fade(FadeTask *fade, unsigned color, float step)
{
    start_fade(fade, color, step);
}

int get_fade_state(FadeTask *fade)
{
    return fade_state(fade);
}

FadeTask *ensure_fade(Task *parent)
{
    FadeTask *fade = (FadeTask *)find_task(TASK_FADE);
    if (fade) {
        return fade;
    }
    return (FadeTask *)create_fade_task_alt(parent);
}

void clear_fade(void)
{
    Task *task = find_task(TASK_FADE);
    if (task) {
        delete_task(task);
    }
}

void fade_screen(unsigned color, float step)
{
    FadeTask *fade = (FadeTask *)find_task(TASK_FADE);
    if (!fade) {
        fade = ensure_fade(find_task(TASK_SCENE));
    }
    start_fade(fade, color, step);
}

int fade_active(void)
{
    FadeTask *fade = (FadeTask *)find_task(TASK_FADE);
    if (!fade) {
        fade = ensure_fade(find_task(TASK_SCENE));
    }
    return fade_state(fade);
}

void cover_screen(void)
{
    FadeTask *fade = (FadeTask *)find_task(TASK_FADE);
    if (!fade) {
        fade = ensure_fade(find_task(TASK_SCENE));
    }
    fade->opacity = 1;
    fade->visible = 1;
}

void uncover_screen(void)
{
    FadeTask *fade = (FadeTask *)find_task(TASK_FADE);
    if (!fade) {
        fade = ensure_fade(find_task(TASK_SCENE));
    }
    fade->opacity = 0;
    fade->visible = 0;
}

void init_fade_task(Task *task)
{
    FadeTask *fade = (FadeTask *)task;
    fade->state = FADE_IDLE;
    fade->color = 0xff000000;
    fade->opacity = 0;
    fade->step = 0;
    fade->visible = 0;
}

void update_fade_task(Task *task)
{
    FadeTask *fade = (FadeTask *)task;
    switch (fade->state) {
    case FADE_IDLE:
        break;
    case FADE_RUNNING:
#ifdef NONMATCHING
        /* the port ends a fade whose step is too small to move the opacity. the
         * original leaves it running */
        if (fade->step != 0.0F) {
            float prev = fade->opacity;
            fade->opacity += fade->step;
            if (fade->opacity == prev) {
                if (fade->step > 0.0F) {
                    fade->opacity = 1;
                    fade->state = FADE_IDLE;
                } else {
                    fade->opacity = 0;
                    fade->state = FADE_IDLE;
                    fade->visible = 0;
                }
                break;
            }
        }
#else
        fade->opacity += fade->step;
#endif
        if (fade->opacity > 1) {
            fade->opacity = 1;
            fade->state = FADE_IDLE;
        } else if (fade->opacity < 0) {
            fade->opacity = 0;
            fade->state = FADE_IDLE;
            fade->visible = 0;
        }
        break;
    }
}

void draw_fade_task(Task *task)
{
    FadeTask *fade = (FadeTask *)task;
    PolygonVertex vertices[4];
    int alpha = (int)(fade->opacity * 255.0F);
    unsigned color;
    if (alpha) {
        njControl3D(0);
        color = (unsigned)(unsigned char)alpha << 24;
        vertices[0].x = 0;
        vertices[0].y = 0;
        vertices[0].z = FADE_Z;
        vertices[0].col = color;
        vertices[1].x = 0;
        vertices[1].y = 480;
        vertices[1].z = FADE_Z;
        vertices[1].col = color;
        vertices[2].x = 640;
        vertices[2].y = 0;
        vertices[2].z = FADE_Z;
        vertices[2].col = color;
        vertices[3].x = 640;
        vertices[3].y = 480;
        vertices[3].z = FADE_Z;
        vertices[3].col = color;
        njDrawPolygon(vertices, 4, 1);
    }
}

void destroy_fade_task(Task *task)
{
    njFadeDisable();
}

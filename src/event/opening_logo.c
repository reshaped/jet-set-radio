#include "timing.h"
#include "menu/logo.h"
#include "textures/interface.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "event/opening_sprite.h"
#include "draw/fade.h"
#include "task/factories.h"
#include "motion/motion.h"
#include "draw/sprites.h"
#include "input/input.h"
#ifdef NONMATCHING
#include "sh4zam_splash.h"
#endif

#ifdef NONMATCHING
enum {
    LOGO_STATE_SH4ZAM_START = 12,
    LOGO_STATE_SH4ZAM_FADE_IN,
    LOGO_STATE_SH4ZAM_HOLD,
    LOGO_STATE_SH4ZAM_FADE_OUT_START,
    LOGO_STATE_SH4ZAM_FADE_OUT,
    LOGO_SH4ZAM_HOLD_TICKS = 120
};
#endif

enum OpeningLogoState {
    SPLASH_INIT = 0,
    SPLASH_FADE_IN = 1,
    SPLASH_HOLD = 2,
    SPLASH_START_FADE_OUT = 3,
    SPLASH_FADE_OUT = 4,
    SPLASH_NEXT = 5,
    SPLASH_NEXT_FADE_IN = 6,
    SPLASH_NEXT_DELAY = 7,
    SPLASH_NEXT_HOLD = 8,
    SPLASH_NEXT_START_FADE_OUT = 9,
    SPLASH_NEXT_FADE_OUT = 10,
    SPLASH_DELETE = 11
};

typedef struct {
    Task task;
    int state;
    Camera camera;
} OpeningCamera;

void update_opening_camera(Task *);
void draw_opening_camera(Task *);

/* the first splash holds for SPLASH_HOLD_SECONDS. the next holds for up to
 * NEXT_HOLD_SECONDS, and a button ends it in its last
 * NEXT_SKIPPABLE_SECONDS */
#define SPLASH_HOLD_SECONDS 2
#define NEXT_HOLD_SECONDS 15
#define NEXT_SKIPPABLE_SECONDS 10
#define LOGO_SPIN 300
#define LOGO_Z -7.5F

static FadeTask *logo_fade;

void update_opening_logo(Task *task)
{
    OpeningLogo *logo = (OpeningLogo *)task;

    switch (logo->state) {
    case SPLASH_INIT:
        create_camera_task(task, update_opening_camera, draw_opening_camera, 0,
                           0, sizeof(OpeningCamera));
        logo->reserved = 0;
        logo_fade = (FadeTask *)create_fade_task(task);
        begin_fade(logo_fade, 0, -(SCREEN_FADE_STEP * MOTION_STEP));
        ++logo->state;
        break;
    case SPLASH_FADE_IN:
        if (!get_fade_state(logo_fade)) {
            logo->timer = SPLASH_HOLD_SECONDS * GAME_TICKS_PER_SECOND;
            ++logo->state;
        }
        break;
    case SPLASH_HOLD:
        --logo->timer;
        if (logo->timer < 0) {
            ++logo->state;
        }
        break;
    case SPLASH_START_FADE_OUT:
        begin_fade(logo_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
        ++logo->state;
        break;
    case SPLASH_FADE_OUT:
        if (!get_fade_state(logo_fade)) {
#ifdef NONMATCHING
            if (sh4zam_splash_load()) {
                logo->state = LOGO_STATE_SH4ZAM_START;
            } else {
                ++logo->state;
            }
#else
            ++logo->state;
#endif
        }
        break;
#ifdef NONMATCHING
    case LOGO_STATE_SH4ZAM_START:
        begin_fade(logo_fade, 0, -(SCREEN_FADE_STEP * MOTION_STEP));
        logo->state = LOGO_STATE_SH4ZAM_FADE_IN;
        break;
    case LOGO_STATE_SH4ZAM_FADE_IN:
        if (buttons[0].pressed & (PAD_A | PAD_START)) {
            logo->state = LOGO_STATE_SH4ZAM_FADE_OUT_START;
        } else if (!get_fade_state(logo_fade)) {
            logo->timer = LOGO_SH4ZAM_HOLD_TICKS;
            logo->state = LOGO_STATE_SH4ZAM_HOLD;
        }
        break;
    case LOGO_STATE_SH4ZAM_HOLD:
        if (--logo->timer < 0 || (buttons[0].pressed & (PAD_A | PAD_START))) {
            logo->state = LOGO_STATE_SH4ZAM_FADE_OUT_START;
        }
        break;
    case LOGO_STATE_SH4ZAM_FADE_OUT_START:
        begin_fade(logo_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
        logo->state = LOGO_STATE_SH4ZAM_FADE_OUT;
        break;
    case LOGO_STATE_SH4ZAM_FADE_OUT:
        if (!get_fade_state(logo_fade)) {
            sh4zam_splash_release();
            logo->state = SPLASH_NEXT;
        }
        break;
#endif
    case SPLASH_NEXT:
        logo->reserved = 0;
        logo_fade = (FadeTask *)create_fade_task(task);
        begin_fade(logo_fade, 0, -(SCREEN_FADE_STEP * MOTION_STEP));
        ++logo->state;
        break;
    case SPLASH_NEXT_FADE_IN:
        if (!get_fade_state(logo_fade)) {
            logo->timer = NEXT_HOLD_SECONDS * GAME_TICKS_PER_SECOND;
            ++logo->state;
        }
        break;
    case SPLASH_NEXT_DELAY:
        if (--logo->timer < NEXT_SKIPPABLE_SECONDS * GAME_TICKS_PER_SECOND) {
            ++logo->state;
        }
        break;
    case SPLASH_NEXT_HOLD:
        if (--logo->timer < 0 || (buttons[0].pressed & (PAD_A | PAD_START))) {
            ++logo->state;
        }
        break;
    case SPLASH_NEXT_START_FADE_OUT:
        begin_fade(logo_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
        ++logo->state;
        break;
    case SPLASH_NEXT_FADE_OUT:
        if (!get_fade_state(logo_fade)) {
            ++logo->state;
        }
        break;
    case SPLASH_DELETE:
        delete_task(task);
        break;
    }

    logo->angle += LOGO_SPIN;
    translate(0, 0, LOGO_Z);
    rotate_y(logo->angle);
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}

void draw_opening_logo(Task *task)
{
    OpeningLogo *logo = (OpeningLogo *)task;

    switch (logo->state) {
    case SPLASH_INIT:
    case SPLASH_FADE_IN:
    case SPLASH_HOLD:
    case SPLASH_START_FADE_OUT:
    case SPLASH_FADE_OUT:
        draw_sprites(&segalogo_03_set_000, &opening_sprites);
        break;
    case SPLASH_NEXT:
    case SPLASH_NEXT_FADE_IN:
    case SPLASH_NEXT_DELAY:
    case SPLASH_NEXT_HOLD:
    case SPLASH_NEXT_START_FADE_OUT:
    case SPLASH_NEXT_FADE_OUT:
    case SPLASH_DELETE:
        draw_opening_sprite(&segalogo_03_set_000, 1);
        break;
#ifdef NONMATCHING
    case LOGO_STATE_SH4ZAM_START:
    case LOGO_STATE_SH4ZAM_FADE_IN:
    case LOGO_STATE_SH4ZAM_HOLD:
    case LOGO_STATE_SH4ZAM_FADE_OUT_START:
    case LOGO_STATE_SH4ZAM_FADE_OUT:
        sh4zam_splash_draw();
        break;
#endif
    }
}

#ifdef NONMATCHING
void destroy_opening_logo(Task *task)
{
    (void)task;
    sh4zam_splash_release();
}
#endif

enum { OPENING_CAMERA_INIT, OPENING_CAMERA_READY };

void update_opening_camera(Task *task)
{
    switch (((OpeningCamera *)task)->state) {
    case OPENING_CAMERA_INIT:
        njInitCamera(&((OpeningCamera *)task)->camera);
        ++((OpeningCamera *)task)->state;
        break;
    case OPENING_CAMERA_READY:
        break;
    }
}

void draw_opening_camera(Task *task)
{
    njCnkSetSimpleLight(0, 0, 1);
    njCnkSetSimpleLightIntensity(1, 0.5F);
    njSetCamera(&((OpeningCamera *)task)->camera);
}

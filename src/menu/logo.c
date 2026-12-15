#include "sound/music.h"
#include "timing.h"
#include "textures/interface.h"
#include "draw/matrix.h"
#include "menu/logo.h"
#include "motion/motion.h"
#include "draw/rectangle.h"

enum { STARTUP_IDLE, STARTUP_GAME = 3 };

/* nothing reads startup_mode, startup_reserved_a or startup_reserved_b */
int startup_mode = STARTUP_IDLE, startup_reserved_a = 0, startup_reserved_b = 0;

void start_game(void)
{
    startup_reserved_b = 0;
    startup_reserved_a = 0;
    startup_mode = STARTUP_GAME;
}

void update_logo(Task *base)
{
    LogoTarget *target;
    LogoTask *logo = (LogoTask *)base;

    switch (logo->state) {
    case LOGO_START:
        logo->reserved = 0;
        logo->opacity = 1;
        logo->step = -1.0F / (2 * GAME_TICKS_PER_SECOND);
        logo->fade_reserved = 0;
        logo->visible = 1;
        ++logo->state;
        stop_music();
        break;
    case LOGO_FADE_IN:
        logo->opacity += logo->step;
        if (logo->opacity < 0) {
            logo->opacity = 0;
            logo->timer = 2 * GAME_TICKS_PER_SECOND;
            ++logo->state;
        }
        break;
    case LOGO_HOLD:
        logo->visible = 0;
        --logo->timer;
        if (logo->timer < 0) {
            ++logo->state;
        }
        break;
    case LOGO_BEGIN_FADE_OUT:
        logo->opacity = 0;
        logo->step = 1.0F / (2 * GAME_TICKS_PER_SECOND);
        logo->opacity += logo->step;
        logo->fade_reserved = 0;
        logo->visible = 1;
        ++logo->state;
        break;
    case LOGO_FADE_OUT:
        logo->opacity += logo->step;
        if (logo->opacity > 1) {
            logo->opacity = 1;
            ++logo->state;
        }
        break;
    case LOGO_FINISH:
        delete_task(&logo->task);
        break;
    }
    logo->angle += 300;
    target = (LogoTarget *)find_task(TASK_CAMERA);
    if (target) {
        target->fade_reserved = logo->fade_reserved;
        target->visible = logo->visible;
        target->opacity = logo->opacity;
    }
    translate(0, 0, -7.5F);
    rotate_y(logo->angle);
    base->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(base->matrix));
}

#define WHITE {0xffffffff, 0xffffffff, 0xffffffff, 0xffffffff}
static Sprite sprites[] = {
    /* y, near -2^31, keeps this sprite off the screen */
    {1, 0x2580, 153, -2147483264.0F, 68, 36, 0, 0, 0.5F, 0.5F, WHITE, 0, 0, 1,
     1},
    {0, 0x2580, 0, 0, 640, 480, 0, 2, 0.5F, 0.5F, WHITE, 0.8066F, 0.0098F,
     0.8359F, 0.0352F},
    {0, 0x2580, 226, 198, 189, 85, 0, 4, 0.5F, 0.5F, WHITE, 0.0234F, 0.6172F,
     0.3926F, 0.7832F}};

static SpriteList logo_sprites = {
    sprites, 3, 0, 0, -1, 0, 1, 1, {1, 1, 1, 1, 0, 0, 0, 0}};

void draw_logo(Task *base)
{
    LogoTask *logo = (LogoTask *)base;
    position_sprites(&logo_sprites, 0, 0, -3);
    draw_sprites(&segalogo_03_set_000, &logo_sprites);
    if (logo->visible) {
        draw_rectangle(0, 0, 640, 480, -2,
                       (unsigned)(logo->opacity * 255) << 24, 0x60);
    }
}

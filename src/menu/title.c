#include "save/card.h"
#include "sound/music.h"
#include "timing.h"
#include "archives/buffers.h"
#include "menu/title.h"
#include "event/attract.h"
#include "runtime.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/angles.h"
#include "motion/vector.h"
#include "input/input.h"
#include "draw/material.h"
#include "menu/menu_render.h"
#include "draw/sprites.h"
#include "task/scene.h"
#include "sound/playback.h"
#include "sound/stream.h"
#include "save/settings.h"

enum { TITLE_NEW_GAME, TITLE_LOAD, TITLE_TRAINING };

enum {
    TITLE_START_INTRO = 2,
    TITLE_PLAY_INTRO,
    TITLE_START_LOOP,
    TITLE_WAIT_PROMPT,
    TITLE_SKIP_INTRO,
    TITLE_LOOP
};

typedef struct {
    Task task;
    int camera_state[18];
    float frame;
} TitleTarget;

/* the last tick's stick tells a new push from a held one */
float title_previous_length;
int title_previous_angle;

/* the distance between two choices on the title menu. a scroll covers it
 * in a fifth of a second */
#define TITLE_ROW_SPACING 28.0F

/* the title's motions play their intro up to INTRO_LAST_FRAME, then loop
 * from LOOP_FIRST_FRAME to LOOP_LAST_FRAME */
#define INTRO_LAST_FRAME 159.0F
#define LOOP_FIRST_FRAME 160.0F
#define LOOP_LAST_FRAME 259.0F

/* the stream track the title plays */
#if defined(JGR_EU) || defined(JGR_JP)
#define TITLE_TRACK 157
#else
#define TITLE_TRACK 183
#endif

void init_title(Task *task, void *arg)
{
    TitleTask *title = (TitleTask *)task;
    title->state = (int)(long)arg;
    if (!title->state) {
        title->animation = TITLE_START_INTRO;
    } else {
        title->animation = TITLE_SKIP_INTRO;
    }
    title->show_prompt = 1;
    if (!buIsExistFile(0, title_save_name) ||
        !buIsExistFile(1, title_save_name)) {
        title->selection = TITLE_LOAD;
    } else {
        title->selection = TITLE_NEW_GAME;
    }
    title->show_menu = 0;
    title->timer = 0;
    title->delay = 2 * GAME_TICKS_PER_SECOND;
    select_fixed_stream_track(TITLE_TRACK);
    set_next_task(TASK_ATTRACT);
}

static inline void show_title_prompt(Task *task)
{
#ifdef NONMATCHING
    if (((TitleTask *)task)->state >= TITLE_MENU ||
        find_task(TASK_TITLE_PROMPT)) {
        return;
    }
#endif
    create_task(task, update_title_prompt, draw_title_prompt, 0, 0,
                sizeof(RootTask), TASK_TITLE_PROMPT, 0);
}

void update_title(Task *task)
{
    TitleTask *title = (TitleTask *)task;
    TitleTarget *target;
    int angle = sticks[0].angle;
    float length = sticks[0].length;
    Task *prompt;
    target = (TitleTarget *)find_task(TASK_CAMERA);

    switch (title->state) {
    case TITLE_INIT:
        njSetBackColor(0xffd0d0d0, 0xffd0d0d0, 0xffd0d0d0);
        ++title->state;
        title->timer = 0;
        break;
    case TITLE_FADE_IN:
        if (title->timer < GAME_TICKS_PER_SECOND) {
            ++title->timer;
        } else {
            title->state = TITLE_INTRO;
            title->timer = 0;
        }
        if (title->animation >= TITLE_SKIP_INTRO) {
            title->state = TITLE_WAIT_START;
        }
        break;
    case TITLE_INTRO:
        if (title->animation >= TITLE_SKIP_INTRO) {
            ++title->state;
        }
        break;
    case TITLE_WAIT_START:
        if (!find_task(TASK_DEMO_REPLAY)) {
            title->state = TITLE_EXIT;
#ifdef NONMATCHING
            break;
#endif
        }
        if (buttons[0].pressed & PAD_START) {
            prompt = find_task(TASK_TITLE_PROMPT);
            set_next_task(TASK_DEMO);
            ++title->state;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            delete_task(prompt);
            title->timer = 0;
        } else if (title->timer < 7 * GAME_TICKS_PER_SECOND) {
            ++title->timer;
        } else {
            title->state = TITLE_EXIT;
            set_next_task(TASK_ATTRACT);
        }
        break;
    case TITLE_MENU:
        title->show_menu = 1;
        if (!find_task(TASK_DEMO_REPLAY)) {
            title->state = TITLE_EXIT;
#ifdef NONMATCHING
            break;
#endif
        }
        if ((buttons[0].pressed & PAD_START) || (buttons[0].pressed & PAD_A)) {
            title->state = TITLE_EXIT;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            switch (title->selection) {
            case TITLE_LOAD:
                set_next_task(TASK_SAVE_DIALOG);
                break;
            case TITLE_TRAINING:
                set_next_task(TASK_TRAINING);
                select_practice_title_music();
                break;
            default:
                reset_game_progress(1);
                set_next_task(TASK_DEMO);
                break;
            }
        } else if ((!(njCos(title_previous_angle) > 0 &&
                      title_previous_length > 0) &&
                    njCos(angle) > 0 && length > 0) ||
                   (buttons[0].pressed & PAD_UP)) {
            if (--title->selection < TITLE_NEW_GAME) {
                title->selection = TITLE_TRAINING;
            }
            title->timer = 0;
            title->scroll = -TITLE_ROW_SPACING;
            title->state = TITLE_SCROLL_UP;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if ((!(njCos(title_previous_angle) < 0 &&
                      title_previous_length > 0) &&
                    njCos(angle) < 0 && length > 0) ||
                   (buttons[0].pressed & PAD_DOWN)) {
            if (++title->selection > TITLE_TRAINING) {
                title->selection = TITLE_NEW_GAME;
            }
            title->timer = 0;
            title->scroll = TITLE_ROW_SPACING;
            title->state = TITLE_SCROLL_DOWN;
            PLAY_MENU_SOUND(MENU_SOUND_CURSOR);
        } else if (title->timer < 7 * GAME_TICKS_PER_SECOND) {
            ++title->timer;
        } else {
            title->state = TITLE_EXIT;
            set_next_task(TASK_ATTRACT);
        }
        break;
    case TITLE_SCROLL_DOWN:
        title->scroll -= TITLE_ROW_SPACING / (GAME_TICKS_PER_SECOND / 5);
        if (title->scroll <= 0.0F) {
            title->scroll = 0.0F;
            title->state = TITLE_MENU;
        }
        break;
    case TITLE_SCROLL_UP:
        title->scroll += TITLE_ROW_SPACING / (GAME_TICKS_PER_SECOND / 5);
        if (title->scroll >= 0.0F) {
            title->scroll = 0.0F;
            title->state = TITLE_MENU;
        }
        break;
    case TITLE_EXIT:
        title->timer = 0;
        ++title->state;
        break;
    case TITLE_FADE_OUT:
        if (title->timer < GAME_TICKS_PER_SECOND) {
            ++title->timer;
        } else {
            njSetBackColor(OPAQUE_BLACK, OPAQUE_BLACK, OPAQUE_BLACK);
            ++title->state;
        }
        break;
    case TITLE_DONE:
        delete_task(task);
        break;
    }

    switch (title->animation) {
    case TITLE_START_INTRO:
        title->speed = MOTION_STEP;
        title->start = 0.0F;
        title->end = INTRO_LAST_FRAME;
        title->frame = title->start;
        ++title->animation;
        /* fall through */
    case TITLE_PLAY_INTRO:
        title->frame += title->speed;
        if (buttons[0].pressed & PAD_START) {
            title->frame = LOOP_FIRST_FRAME;
            ++title->animation;
        } else if (title->frame > title->end) {
            title->frame = LOOP_FIRST_FRAME;
            ++title->animation;
        }
        break;
    case TITLE_START_LOOP:
        title->speed = MOTION_STEP;
        title->start = LOOP_FIRST_FRAME;
        title->end = LOOP_LAST_FRAME;
        title->frame = title->start;
        ++title->animation;
        /* fall through */
    case TITLE_WAIT_PROMPT:
        title->frame += title->speed;
        if (title->frame > title->end) {
            title->frame = title->start;
        }
        if (title->delay > 0) {
            --title->delay;
            if (title->delay <= 0) {
                show_title_prompt(task);
                title->animation = TITLE_LOOP;
            }
        }
        break;
    case TITLE_SKIP_INTRO:
        title->speed = MOTION_STEP;
        title->start = LOOP_FIRST_FRAME;
        title->end = LOOP_LAST_FRAME;
        title->frame = title->start;
        show_title_prompt(task);
        ++title->animation;
        /* fall through */
    case TITLE_LOOP:
        title->frame += title->speed;
        if (title->frame > title->end) {
            title->frame = title->start;
        }
        break;
    }

    if (target) {
        target->frame = title->frame;
    }
    title_previous_angle = angle;
    title_previous_length = length;
    task->flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(task->matrix));
}

/* the head of the title archive's data. the original spells option_buffer
 * as its address, 0x8cf00000 */
typedef struct {
    int reserved;
    Model *models[4];
    Motion *motions[4];
    Camera *camera;
} TitleArchive;

#ifdef NONMATCHING
#define TITLE_ARCHIVE ((TitleArchive *)option_buffer)
#else
#define TITLE_ARCHIVE ((TitleArchive *)0x8cf00000)
#endif

void draw_title(Task *task)
{
    TitleTask *title = (TitleTask *)task;
    Camera camera;
    Vec3 direction;
    NinjaMaterial material;
    int i;
    float x, y, z, scale, bottom;

    njPushMatrixEx();
    njInitCamera(&camera);
    camera.position.x = -10.634224F;
    camera.position.y = 28.193449F;
    camera.position.z = 604.963745F;
    direction.x = 13.865647F;
    direction.y = -23.700476F;
    direction.z = -607.210876F;
    njUnitVector(&direction);
    camera.direction.x = direction.x;
    camera.direction.y = direction.y;
    camera.direction.z = direction.z;
    camera.roll = 0;
    camera.angle = 0x471c;
    njSetCameraDepth(&camera, TITLE_ARCHIVE->camera->near_clip,
                     TITLE_ARCHIVE->camera->far_clip);
    njSetCamera(&camera);
    njCnkSetSimpleLightColor(1, 1, 1);
    njCnkSetSimpleLight(1, 1, 1);
    njCnkSetSimpleLightIntensity(1, 0.5F);

    switch (title->state) {
    case TITLE_INIT:
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(~0U, NJD_FST_UA);
        material.alpha = -1.0F;
        material.red = 0;
        material.green = 0;
        material.blue = 0;
        set_constant_material(&material);
        break;
    case TITLE_FADE_IN:
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(~0U, NJD_FST_UA);
        material.alpha = -1.0F + title->timer * (1.0F / GAME_TICKS_PER_SECOND);
        material.red = 0;
        material.green = 0;
        material.blue = 0;
        set_constant_material(&material);
        break;
    case TITLE_EXIT:
        njControl3D(0);
        break;
    case TITLE_FADE_OUT:
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(~0U, NJD_FST_UA);
        material.alpha = title->timer * (-1.0F / GAME_TICKS_PER_SECOND);
        material.red = 0;
        material.green = 0;
        material.blue = 0;
        set_constant_material(&material);
        break;
    case TITLE_DONE:
        njControl3D(NJD_CONTROL_3D_OFFSET_MATERIAL |
                    NJD_CONTROL_3D_CNK_CONSTANT_ATTR);
        njSetConstantAttr(~0U, NJD_FST_UA);
        material.alpha = -1.0F;
        material.red = 0;
        material.green = 0;
        material.blue = 0;
        set_constant_material(&material);
        break;
    default:
        njControl3D(0);
        break;
    }

    x = -10.6F;
    y = 28.15F;
    z = 600.0F;
    scale = 0.017F;
    if (title->show_menu) {
        translate(x, y, z);
        scale_matrix(scale, scale, scale);
        draw_simple_model_depth(*title_models[0], -0.2F);
    } else {
        translate(x, y, z);
        scale_matrix(scale, scale, scale);
        for (i = 0; i < 4L; ++i) {
            if (title_textures[i]) {
                njSetTexture(title_textures[i]);
            }
            if (title->state >= TITLE_WAIT_START && i != 3) {
                draw_simple_model_depth(*title_models[i], -0.2F);
            } else {
#ifdef NONMATCHING
                if (!title_motions[i] || !*title_motions[i] ||
                    !(*title_motions[i])->frames) {
                    draw_simple_model_depth(*title_models[i], -0.2F);
                    continue;
                }
#endif
                draw_depth_motion(*title_models[i], *title_motions[i],
                                  (int)title->frame %
                                      (*title_motions[i])->frames,
                                  DEPTH_SIMPLE, -0.2F);
            }
        }
    }
    njPopMatrixEx();
    njControl3D(0);

    switch (title->state) {
    case TITLE_MENU: {
        int i;
        for (i = 0; i < 3L; ++i) {
            SpriteList *list =
                *title_menu_sprites[title_menu_order[title->selection][i]];
            set_title_colors(list, title_menu_colors[i]);
            position_sprites(list, 0, title_menu_y[1][i], -1.5F);
            draw_sprites(&attract_textures, list);
        }
        break;
    }
    case TITLE_SCROLL_DOWN:
    case TITLE_SCROLL_UP:
        for (i = 0; i < 4L; ++i) {
            int alpha;
            unsigned color;
            SpriteList *list =
                *title_menu_sprites[title_menu_order[title->selection][i]];
            if (title->state == TITLE_SCROLL_DOWN) {
                y = title->scroll + title_menu_y[0][i];
            } else {
                y = title_menu_y[1][i] + title->scroll;
            }
            bottom = y + 23.0F;
            position_sprites(list, 0, y, -1.5F);
            y = (y - 11.5F) / TITLE_ROW_SPACING;
            bottom = (bottom - 11.5F) / TITLE_ROW_SPACING;
            alpha = (int)(fabsf(y) * 255);
            if (alpha > 255) {
                alpha = 255;
            }
            color = ((unsigned)(255 - alpha) << 24) | 0x737300;
            list->sprites[0].colors[0] = color;
            list->sprites[0].colors[2] = color;
            alpha = (int)(fabsf(bottom) * 255);
            if (alpha > 255) {
                alpha = 255;
            }
            color = ((unsigned)(255 - alpha) << 24) | 0x737300;
            list->sprites[0].colors[1] = color;
            list->sprites[0].colors[3] = color;
            draw_sprites(&attract_textures, list);
        }
        break;
    }
}

void update_title_prompt(Task *task)
{
    RootTask *prompt = (RootTask *)task;
    if (prompt->counter < GAME_TICKS_PER_SECOND) {
        ++prompt->counter;
    } else {
        prompt->counter = 0;
    }
}

void draw_title_prompt(Task *task)
{
    TitleTask *title = (TitleTask *)find_task(TASK_TITLE);
    if (title && title->show_prompt &&
        ((RootTask *)task)->counter < GAME_TICKS_PER_SECOND * 0.5F) {
        position_sprites(title_prompt, 0, 118.0F, -0.5F);
        draw_sprites(&attract_textures, title_prompt);
    }
}

#pragma opt_unroll_loops off
void set_title_colors(SpriteList *list, unsigned *colors)
{
    int count = list->count;
    int i;
    for (i = 0; i < count; ++i) {
        Sprite *sprite = &list->sprites[i];
        sprite->colors[0] = colors[0];
        sprite->colors[1] = colors[1];
        sprite->colors[2] = colors[2];
        sprite->colors[3] = colors[3];
    }
}

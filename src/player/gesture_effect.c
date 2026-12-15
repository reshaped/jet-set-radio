/* a model drawn in a view of its own. complete_graffiti_stroke shows it once a
 * target's last stroke is done */
#include "timing.h"
#include "draw/ninja_state.h"
#include "draw/screen.h"
#include "menu/menu_render.h"
#include "draw/matrix.h"
#include "player/player_graffiti.h"
#include "hud/hud_meters.h"

#define GESTURE_EFFECT_TICKS 60
/* the effect's model stands at GESTURE_EFFECT_Y and GESTURE_EFFECT_Z in its
 * own view, at GESTURE_EFFECT_SCALE. the view's screen is
 * GESTURE_SCREEN_DISTANCE from the eye */
#define GESTURE_EFFECT_Y (-0.3F)
#define GESTURE_EFFECT_Z (-1.2F)
#define GESTURE_EFFECT_SCALE 0.025F
#define GESTURE_SCREEN_DISTANCE 500
#define SCREEN_CENTER_X 320
#define SCREEN_CENTER_Y 240

typedef struct {
    Task task;
    int reserved, timer;
    float frame;
    Vec3 position;
    float scale;
} GestureEffect;

extern Model *gesture_effect_model;
extern Motion *gesture_effect_motion;

void init_gesture_effect(GestureEffect *effect);
void update_gesture_effect(GestureEffect *effect);
void draw_gesture_effect(GestureEffect *effect);
void destroy_gesture_effect(Task *task);

Task *create_gesture_effect(Task *parent, int ticks)
{
    GestureEffect *effect;

    if (find_task(TASK_GESTURE_EFFECT)) {
        return 0;
    }
    if (!parent) {
        Task *hud = find_task(TASK_HUD_ROOT);
        if (hud) {
            parent = hud;
        } else {
#ifdef NONMATCHING
            return 0;
#else
            for (;;) {
            }
#endif
        }
    }
    effect = (GestureEffect *)create_task(
        parent, (TaskCallback)update_gesture_effect,
        (TaskCallback)draw_gesture_effect, (TaskCallback)init_gesture_effect,
        destroy_gesture_effect, sizeof(GestureEffect), TASK_GESTURE_EFFECT, 0);
    if (ticks < 0) {
        effect->timer = ticks;
    } else {
        effect->timer = GESTURE_EFFECT_TICKS;
    }
    return &effect->task;
}

void init_gesture_effect(GestureEffect *effect)
{
    effect->frame = 0;
    effect->position.x = 0;
    effect->position.y = GESTURE_EFFECT_Y;
    effect->position.z = GESTURE_EFFECT_Z;
    effect->scale = GESTURE_EFFECT_SCALE;
}

void update_gesture_effect(GestureEffect *effect)
{
    if (effect->timer <= 0) {
        delete_task(&effect->task);
    } else {
        --effect->timer;
#ifdef NONMATCHING
        /* the port can draw twice a tick, so it advances the frame here. the
         * original advances it in draw */
        if (!find_task(TASK_PAUSE_MENU)) {
            effect->frame += MOTION_STEP;
        }
#endif
    }
}

void draw_gesture_effect(GestureEffect *effect)
{
    Model *model = gesture_effect_model;
    Motion *motion = gesture_effect_motion;
    RenderScreen screen;
    View view;
    float matrix[4][4];

    /* the original needs the model, its motion and a TASK_CAMERA task, whose
     * view it restores. without them the port draws nothing */
#ifdef NONMATCHING
    PlayerView *camera = (PlayerView *)find_task(TASK_CAMERA);
    if (!camera || !model || !motion) {
        return;
    }
#endif
    if (find_task(TASK_PAUSE_MENU)) {
        return;
    }
    init_game_screen(&screen, GESTURE_SCREEN_DISTANCE, SCREEN_CENTER_X,
                     SCREEN_CENTER_Y);
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(matrix));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1, 1);
    njCnkSetEasyLightColor(1, 1, 1);
    njTranslate(0, effect->position.x, effect->position.y, effect->position.z);
    njScale(0, effect->scale, effect->scale, effect->scale);
#ifndef NONMATCHING
    effect->frame += MOTION_STEP;
#endif
    if (effect->frame < motion->frames) {
        draw_easy_motion_offset(model, motion, effect->frame, 0, 0, 1);
    } else {
        njCnkEasyDrawObject(model);
    }
    njSetMatrix(0, MATRIX_ARG(matrix));
    init_game_screen(&screen, GESTURE_SCREEN_DISTANCE, SCREEN_CENTER_X,
                     SCREEN_CENTER_Y);
    njSetScreen(&screen);
#ifdef NONMATCHING
    njSetCamera(&camera->current);
#else
    njSetCamera(&((PlayerView *)find_task(TASK_CAMERA))->current);
#endif
}

void destroy_gesture_effect(Task *task)
{
    (void)task;
}

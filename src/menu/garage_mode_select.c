/* the Combo-or-Cube screen picks the skater for the next Grind City story
 * stage. that is Bantam Street, or Grind Square once Bantam Street is
 * cleared */
#include "menu/garage_skaters.h"
#include "task/stage.h"
#include "task/demo.h"
#include "menu/garage_menu.h"
#include "timing.h"
#include "motion/shadow.h"
#include "object/scene_load.h"
#include "menu/garage_assets.h"
#include "textures/interface.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "ninja_memory.h"
#include "task/factories.h"
#include "draw/chunk_light.h"
#include "draw/matrix.h"
#include "event/letterbox.h"
#include "task/scene.h"
#include "motion/motion.h"
#include "save/settings.h"
#include "draw/fade.h"
#include "sound/playback.h"
#include "input/input.h"
#include "draw/sprites.h"
/* a pan takes the skater select's timing. at PAN_HALFWAY the bars return,
 * and the headings turn to the new choice */
#include "menu/character_select.h"

/* indexes of the garage_mode_ tables, and SPECIAL_CANCEL for a cancel */
enum { SPECIAL_COMBO, SPECIAL_CUBE, SPECIAL_COUNT, SPECIAL_CANCEL };

enum {
    SPECIAL_START,
    SPECIAL_FADE_IN,
    SPECIAL_BROWSE,
    SPECIAL_PAN,
    SPECIAL_FADE_OUT,
    SPECIAL_LEAVE
};

typedef struct {
    Task task;
    unsigned state;
    int selected, previous;
    float frame, transition;
    float reserved;
    int confirmed;
} GarageSelection;

float garage_frame;

void draw_garage_headings(GarageSelection *menu, int left, int current,
                          int right);

void update_garage_mode_select(Task *);
void draw_garage_mode_select(GarageSelection *);
void init_garage_mode_select(GarageSelection *);
void destroy_garage_mode_select(Task *);

Task *create_garage_mode_select(Task *parent)
{
    return create_task(parent, update_garage_mode_select,
                       (TaskCallback)draw_garage_mode_select,
                       (TaskCallback)init_garage_mode_select,
                       destroy_garage_mode_select, sizeof(GarageSelection),
                       TASK_CHARACTER_SELECT, 0);
}

void init_garage_mode_select(GarageSelection *menu)
{
    Scene *scene = (Scene *)find_task(TASK_SCENE);
    long i;

    if (game_settings.progress[PROGRESS_BANTAM] != MISSION_CLEARED) {
        scene->selection.stage_group = STAGE_BANTAM;
        scene->selection.stage_index = 0;
    } else {
        scene->selection.stage_group = STAGE_GRIND_SQUARE;
        scene->selection.stage_index = 0;
    }
    menu->state = SPECIAL_START;
    menu->confirmed = 0;
    menu->selected = SPECIAL_COMBO;
    ensure_scene_loader();
    for (i = 0; i < GARAGE_SKATERS; ++i) {
        garage_active_motions[i] = garage_idle_motions_a[i];
        garage_frames[i] = 0.0F;
    }
}

#pragma opt_propagation off

static inline void accept_skater(GarageSelection *menu, Task *bars)
{
    Task *fade = find_task(TASK_FADE);

    if (!menu->confirmed) {
        ensure_demo_stage_loader();
        menu->confirmed = 1;
    }
    if (bars) {
        hide_menu_letterbox(bars, 0.5F);
    }
    if (!fade) {
        ensure_fade(&menu->task);
    }
    fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
    menu->state = SPECIAL_FADE_OUT;
    PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
}

/* whether a decrement took index below the first choice. a long local holds
 * this -1, so CodeWarrior loads it apart from the -1 play_effect takes below */
static inline int below_first(int index)
{
    long invalid = -1;
    return index == invalid;
}

void update_garage_mode_select(Task *task)
{
    GarageSelection *menu = (GarageSelection *)task;
    Task *bars = find_task(TASK_LETTERBOX);
    Bar top, bottom;
    Task *fade;
    Scene *scene;

    if (bars) {
        get_letterbox_bar(&top, 0);
        get_letterbox_bar(&bottom, 1);
        top.limit = bottom.limit = 86.0F;
        top.depth = bottom.depth = -0.99F;
        set_letterbox_bar(&top, 0);
        set_letterbox_bar(&bottom, 1);
    }

    switch (menu->state) {
    case SPECIAL_START:
        fade = find_task(TASK_FADE);
        if (!bars) {
            bars = ensure_menu_letterbox(task);
        }
        show_menu_letterbox(bars, 0.5F);
        if (!fade) {
            ensure_fade(task);
        }
        fade_screen(0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
        menu->state = SPECIAL_FADE_IN;
        menu->previous = menu->selected;
        menu->frame = 0.0F;
        menu->transition = 0.0F;
        break;
    case SPECIAL_FADE_IN:
        if (!fade_active()) {
            menu->state = SPECIAL_BROWSE;
        }
        break;
    case SPECIAL_BROWSE:
        if (buttons[0].pressed & PAD_A) {
            accept_skater(menu, bars);
        } else if (buttons[0].pressed & PAD_B) {
            if (!find_task(TASK_FADE)) {
                ensure_fade(task);
            }
            fade_screen(0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = SPECIAL_FADE_OUT;
            menu->previous = menu->selected;
            menu->selected = SPECIAL_CANCEL;
            delete_scene_loader();
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if (garage_stick_held(PAD_LEFT) ||
                   (buttons[0].held & PAD_LEFT)) {
            menu->previous = menu->selected;
            if (below_first(--menu->selected)) {
                menu->selected = SPECIAL_CUBE;
            }
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = SPECIAL_PAN;
            play_effect(2, 0, 0, 1, 0, -1);
        } else if (garage_stick_held(PAD_RIGHT) ||
                   (buttons[0].held & PAD_RIGHT)) {
            menu->previous = menu->selected;
            if (++menu->selected == SPECIAL_COUNT) {
                menu->selected = SPECIAL_COMBO;
            }
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = SPECIAL_PAN;
            play_effect(2, 0, 0, 1, 0, -1);
        }
        break;
    case SPECIAL_PAN:
        if (buttons[0].pressed & PAD_A) {
            accept_skater(menu, bars);
            menu->previous = menu->selected;
            break;
        }
        if (menu->transition < PAN_TARGET_FRAMES &&
            menu->frame < PAN_TARGET_FRAMES) {
            menu->transition += MOTION_STEP;
        }
        if (menu->frame < PAN_EYE_FRAMES) {
            menu->frame += MOTION_STEP;
        } else {
            menu->state = SPECIAL_BROWSE;
            menu->previous = menu->selected;
            menu->frame = 0.0F;
            menu->transition = 0.0F;
        }
        if (menu->frame >= PAN_HALFWAY && bars) {
            show_menu_letterbox(bars, 0.5F);
        }
        break;
    case SPECIAL_FADE_OUT:
        if (!fade_active()) {
            menu->state = SPECIAL_LEAVE;
        }
        break;
    case SPECIAL_LEAVE:
        if (bars) {
            delete_task(bars);
        }
        if (menu->selected == SPECIAL_CANCEL) {
            set_garage_selection(GARAGE_CAROUSEL);
        } else {
            scene = (Scene *)find_task(TASK_SCENE);
            find_task(TASK_GARAGE);
            scene->selection.character = garage_mode_skaters[menu->selected];
            set_garage_selection(GARAGE_LEAVE);
        }
        break;
    }
}

#pragma opt_propagation reset

static inline void interpolate(Vec3 *out, Vec3 *from, Vec3 *to, float t)
{
    out->x = (to->x - from->x) * t + from->x;
    out->y = (to->y - from->y) * t + from->y;
    out->z = (to->z - from->z) * t + from->z;
}

void draw_garage_mode_select(GarageSelection *menu)
{
    Camera camera;
    Vec3 input, light, eye, target;
    Camera *view = &garage_camera;
    long current, left, right, moving;

    if (menu->selected == SPECIAL_CANCEL) {
        current = menu->previous;
        moving = 0;
    } else if (menu->selected == menu->previous) {
        current = menu->selected;
        moving = 0;
    } else {
        if (menu->frame < PAN_HALFWAY) {
            current = menu->previous;
        } else {
            current = menu->selected;
        }
        moving = 1;
    }
    left = current - 1;
    if (left == -1) {
        left = 1;
    }
    right = current + 1;
    if (right == 2) {
        right = 0;
    }
    if (moving) {
        {
            Vec3 *from, *to;
            float t;
            from = &(*garage_mode_eyes[menu->previous])->position;
            to = &(*garage_mode_eyes[menu->selected])->position;
            t = menu->frame * (1.0F / PAN_EYE_FRAMES);
            interpolate(&eye, from, to, t);
        }
        {
            Vec3 *from, *to;
            float t;
            from = &(*garage_mode_targets[menu->previous])->position;
            to = &(*garage_mode_targets[menu->selected])->position;
            t = menu->transition * (1.0F / PAN_TARGET_FRAMES);
            interpolate(&target, from, to, t);
        }
    } else {
        njMemCopy(&eye, &(*garage_mode_eyes[current])->position, sizeof(Vec3));
        njMemCopy(&target, &(*garage_mode_targets[current])->position,
                  sizeof(Vec3));
        draw_garage_stats(&menu->task, current);
    }

    njPushMatrixEx();
    njUnitMatrix(0);
    njInitCamera(&camera);
    njTranslateCameraPosition(&camera, eye.x, eye.y, eye.z);
    njPointCameraInterest(&camera, target.x, target.y, target.z);
    njSetCameraAngle(&camera, view->angle);
    njSetCameraDepth(&camera, view->near_clip, view->far_clip);
    njSetCamera(&camera);

    set_skater_lighting(&input, &light);

    draw_skater_room(&garage_frame);
    njSetTexture(&garage_02_set_007);
    njCnkEasyDrawObject(garage_furniture);
    njPopMatrixEx();
    draw_garage_headings(menu, left, current, right);
    draw_garage_skaters(&menu->task);
}

void draw_garage_headings(GarageSelection *menu, int left, int current,
                          int right)
{
    Bar bar;
    SpriteList *heading;

    if (!find_task(TASK_LETTERBOX)) {
        return;
    }
    get_letterbox_bar(&bar, 0);
    heading = garage_heading;
    if (heading) {
        position_sprites(heading, 0, bar.height - bar.limit, -0.5F);
        draw_sprites(&garage_00_set_000, heading);
    }
    position_sprites(garage_borders, 0, bar.height - bar.limit, -0.8F);
    draw_sprite(&garage_00_set_000, garage_borders, 0);
    position_sprites(garage_borders, 0, bar.limit - bar.height, -0.8F);
    draw_sprite(&garage_00_set_000, garage_borders, 1);
    position_sprites(garage_footer, 0, bar.limit - bar.height, -0.6F);
    draw_sprites(&garage_00_set_000, garage_footer);
    if (garage_mode_headings[current]) {
        position_sprites(*garage_mode_headings[current], 0,
                         bar.limit - bar.height, -0.5F);
        draw_sprites(&garage_00_set_000, *garage_mode_headings[current]);
    }
    if (garage_mode_numbers[left]) {
        position_sprites(*garage_mode_numbers[left], 0, bar.limit - bar.height,
                         -0.5F);
        draw_sprites(&garage_00_set_000, *garage_mode_numbers[left]);
    }
    if (garage_mode_numbers[right]) {
        float dx = garage_right_anchor->sprites[0].x -
                   (*garage_mode_numbers[right])->sprites[0].x;
        position_sprites(*garage_mode_numbers[right], dx,
                         bar.limit - bar.height, -0.5F);
        draw_sprites(&garage_00_set_000, *garage_mode_numbers[right]);
    }
}

#include "player/skater.h"
#include "timing.h"
#include "motion/shadow.h"
#include "menu/garage_assets.h"
#include "text/menu.h"
#include "textures/interface.h"
#include "draw/matrix.h"
#include "draw/ninja_state.h"
#include "motion/vector.h"
#include "menu/garage_menu.h"
#include "draw/chunk_light.h"
#include "menu/garage_skaters.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "event/letterbox.h"
#include "task/scene.h"
#include "input/input.h"
#include "menu/menu.h"
#include "text/text.h"

enum { PAN_START, PAN_IDLE, PAN_FORWARD, PAN_BACK };

enum {
    CAROUSEL_START,
    CAROUSEL_FADE_IN,
    CAROUSEL_BROWSE,
    CAROUSEL_PAN,
    CAROUSEL_PAN_TO_CHALLENGE,
    CAROUSEL_WAIT_BARS,
    CAROUSEL_FADE_OUT,
    CAROUSEL_OPEN
};

/* the carousel's items, in camera track order. browsing passes over
 * ITEM_CHALLENGE, which the carousel pans to only on its own. it also passes
 * over ITEM_STAGE_MAP while ALTERNATE_CAROUSEL holds, and ITEM_COMBO_OR_CUBE
 * while it doesn't */
enum {
    ITEM_EDITOR,
    ITEM_COMBO_OR_CUBE,
    ITEM_STAGE_MAP,
    ITEM_CHALLENGE,
    ITEM_PASSPORT,
    ITEM_MUSIC,
    ITEM_SAVE,
    ITEM_COUNT
};

typedef struct {
    Task task;
    int state;
    int selected;
    float frame;
    int reserved;
} GarageCamera;

/* selected is the item the camera is at or panning to, and target the
 * screen it opens. previous is the item whose labels show. a pan changes
 * previous only once it ends */
typedef struct {
    Task task;
    unsigned state;
    int selected, target, previous;
    GarageCamera *camera;
} Carousel;

/* whether the carousel uses its alternate layout, on its own camera track.
 * that needs Shibuya 3 cleared and Combo available. clearing Grind Square or
 * the story ends it */
#define ALTERNATE_CAROUSEL()                                                   \
    (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED &&          \
     game_settings.characters[SKATER_COMBO] == SKATER_AVAILABLE &&             \
     game_settings.progress[PROGRESS_GRIND_SQUARE] != MISSION_CLEARED &&       \
     game_settings.story_clear_count == 0)

void draw_carousel_skaters(Task *task);
int carousel_item_id(int index);
void set_carousel_camera(GarageCamera *camera, int selected);
int pan_carousel_forward(GarageCamera *camera, int selected);
int pan_carousel_back(GarageCamera *camera, int selected);
int carousel_camera_state(GarageCamera *camera);
void init_carousel_camera(GarageCamera *camera);
void update_carousel_camera(GarageCamera *camera);
void draw_carousel_camera(GarageCamera *camera);
void destroy_carousel_camera(GarageCamera *camera);

void init_garage_carousel(Carousel *menu);
void update_garage_carousel(Carousel *menu);
void draw_garage_carousel(Carousel *menu);
void destroy_garage_carousel(Task *task);

float carousel_frame;
FadeTask *carousel_fade;

#define CAROUSEL_FADE(step)                                                    \
    carousel_fade = (FadeTask *)create_fade_task(&menu->task);                 \
    begin_fade(carousel_fade, 0xff000000, step)

Task *create_garage_carousel(Task *parent)
{
    return create_task(
        parent, (TaskCallback)update_garage_carousel,
        (TaskCallback)draw_garage_carousel, (TaskCallback)init_garage_carousel,
        destroy_garage_carousel, sizeof(Carousel), TASK_GARAGE_CAROUSEL, 0);
}

void init_garage_carousel(Carousel *menu)
{
    long i;
    menu->state = CAROUSEL_START;
    menu->camera = 0;
    for (i = 0; i < GARAGE_SKATERS; ++i) {
        garage_active_motions[i] = garage_idle_motions_a[i];
        garage_frames[i] = 0.0F;
    }
}

#pragma opt_propagation off
void update_garage_carousel(Carousel *menu)
{
    GarageMenu *parent = (GarageMenu *)find_task(TASK_GARAGE);
    Task *bars = find_task(TASK_LETTERBOX);
    Bar top, bottom;
    if (bars) {
        get_letterbox_bar(&top, 0);
        get_letterbox_bar(&bottom, 1);
        top.limit = bottom.limit = 86.0F;
        top.depth = bottom.depth = -2.0F;
        set_letterbox_bar(&top, 0);
        set_letterbox_bar(&bottom, 1);
    }
    switch (menu->state) {
    case CAROUSEL_START:
        menu->camera = (GarageCamera *)create_camera_task(
            &menu->task, (TaskCallback)update_carousel_camera,
            (TaskCallback)draw_carousel_camera,
            (TaskCallback)init_carousel_camera,
            (TaskCallback)destroy_carousel_camera, sizeof(GarageCamera));
        if (!bars) {
            bars = ensure_menu_letterbox(&menu->task);
        }
        show_menu_letterbox(bars, 0.5F);
        CAROUSEL_FADE(-(SCREEN_FADE_STEP * MOTION_STEP));
        menu->state = CAROUSEL_FADE_IN;
        switch (parent->screen) {
        case GARAGE_CHALLENGE:
            menu->selected = ITEM_CHALLENGE;
            break;
        case GARAGE_PASSPORT:
            menu->selected = ITEM_PASSPORT;
            break;
        case GARAGE_SAVE:
            menu->selected = ITEM_SAVE;
            break;
        case GARAGE_EDITOR:
            menu->selected = ITEM_EDITOR;
            break;
        case GARAGE_COMBO_OR_CUBE:
            if (game_settings.characters[SKATER_COMBO] == SKATER_CHALLENGER) {
                menu->selected = ITEM_STAGE_MAP;
            } else {
                menu->selected = ITEM_COMBO_OR_CUBE;
            }
            break;
        case GARAGE_MUSIC:
            menu->selected = ITEM_MUSIC;
            break;
        default:
            if (ALTERNATE_CAROUSEL()) {
                menu->selected = ITEM_COMBO_OR_CUBE;
            } else {
                menu->selected = ITEM_STAGE_MAP;
            }
            break;
        }
        menu->previous = menu->selected;
        set_carousel_camera(menu->camera, menu->selected);
        break;
    case CAROUSEL_FADE_IN:
        if (!carousel_fade) {
            menu->state = CAROUSEL_BROWSE;
        } else if (!get_fade_state(carousel_fade)) {
            switch (menu->selected) {
            case ITEM_STAGE_MAP:
                if (parent->return_mode == GARAGE_RETURN_CHALLENGE) {
                    menu->selected = ITEM_CHALLENGE;
                    pan_carousel_forward(menu->camera, menu->selected);
                    if (bars) {
                        hide_menu_letterbox(bars, 0.5F);
                    }
                    menu->state = CAROUSEL_PAN_TO_CHALLENGE;
                } else {
                    menu->state = CAROUSEL_BROWSE;
                }
                break;
            case ITEM_CHALLENGE:
                menu->selected = ITEM_STAGE_MAP;
                pan_carousel_back(menu->camera, menu->selected);
                if (bars) {
                    hide_menu_letterbox(bars, 0.5F);
                }
                menu->state = CAROUSEL_PAN_TO_CHALLENGE;
                break;
            default:
                menu->state = CAROUSEL_BROWSE;
                break;
            }
            delete_task_reparent_child(&carousel_fade->task);
            carousel_fade = 0;
        }
        break;
    case CAROUSEL_BROWSE:
        if (buttons[0].pressed & PAD_A) {
            if ((menu->target = carousel_item_id(menu->selected)) >= 0) {
                CAROUSEL_FADE((SCREEN_FADE_STEP * MOTION_STEP));
                if (bars) {
                    hide_menu_letterbox(bars, 0.5F);
                }
                menu->state = CAROUSEL_FADE_OUT;
                PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
            } else {
                PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
            }
        } else if (garage_stick_held(PAD_LEFT) ||
                   (buttons[0].held & PAD_LEFT)) {
            unsigned selected = --menu->selected;
            unsigned end = (unsigned)-1;
            if (selected == end) {
                menu->selected = ITEM_SAVE;
            }
            if (menu->selected == ITEM_CHALLENGE) {
                --menu->selected;
            }
            if (ALTERNATE_CAROUSEL()) {
                if (menu->selected == ITEM_STAGE_MAP) {
                    --menu->selected;
                }
            } else {
                if (menu->selected == ITEM_COMBO_OR_CUBE) {
                    --menu->selected;
                }
            }
            pan_carousel_back(menu->camera, menu->selected);
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = CAROUSEL_PAN;
            play_effect(2, 0, 0, 1, 0, -1);
        } else if (garage_stick_held(PAD_RIGHT) ||
                   (buttons[0].held & PAD_RIGHT)) {
            if (++menu->selected == ITEM_COUNT) {
                menu->selected = ITEM_EDITOR;
            }
            if (ALTERNATE_CAROUSEL()) {
                if (menu->selected == ITEM_STAGE_MAP) {
                    ++menu->selected;
                }
            } else {
                if (menu->selected == ITEM_COMBO_OR_CUBE) {
                    ++menu->selected;
                }
            }
            if (menu->selected == ITEM_CHALLENGE) {
                ++menu->selected;
            }
            pan_carousel_forward(menu->camera, menu->selected);
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            menu->state = CAROUSEL_PAN;
            play_effect(2, 0, 0, 1, 0, -1);
        }
        break;
    case CAROUSEL_PAN:
        if (carousel_camera_state(menu->camera) == PAN_IDLE) {
            menu->state = CAROUSEL_BROWSE;
            if (bars) {
                Bar bar;
                show_menu_letterbox(bars, 0.5F);
                get_letterbox_bar(&bar, 0);
            }
            menu->previous = menu->selected;
        }
        break;
    case CAROUSEL_PAN_TO_CHALLENGE:
        if (carousel_camera_state(menu->camera) == PAN_IDLE) {
            menu->state = CAROUSEL_WAIT_BARS;
            if (bars) {
                Bar bar;
                show_menu_letterbox(bars, 0.5F);
                get_letterbox_bar(&bar, 0);
                if (bar.height == 0) {
                    menu->previous = menu->selected;
                }
            }
        }
        break;
    case CAROUSEL_WAIT_BARS:
        if (bars) {
            Bar bar;
            get_letterbox_bar(&bar, 0);
            if (bar.height == bar.limit) {
                menu->target = carousel_item_id(menu->selected);
                CAROUSEL_FADE((SCREEN_FADE_STEP * MOTION_STEP));
                hide_menu_letterbox(bars, 0.5F);
                menu->state = CAROUSEL_FADE_OUT;
            }
        }
        break;
    case CAROUSEL_FADE_OUT:
        if (!carousel_fade) {
            if (bars) {
                Bar bar;
                get_letterbox_bar(&bar, 0);
                if (bar.height == 0) {
                    menu->state = CAROUSEL_OPEN;
                }
            }
        } else if (!get_fade_state(carousel_fade)) {
            menu->state = CAROUSEL_OPEN;
            carousel_fade = 0;
        }
        break;
    case CAROUSEL_OPEN:
        if (menu->target == GARAGE_EDITOR) {
            set_garage_selection(GARAGE_LEAVE);
            set_next_task(TASK_EDITOR);
        } else {
            set_garage_selection(menu->target);
            set_next_task(TASK_PLAY);
        }
        break;
    }
    menu->task.flags |= TASK_MATRIX;
    njGetMatrix(MATRIX_ARG(menu->task.matrix));
}

#pragma opt_common_subs off
void draw_garage_carousel(Carousel *menu)
{
    MenuSprites icons = menu_icons;
    MenuCaptions captions = menu_captions;
    MenuSprites labels = menu_labels;
    MenuSprites overlays = menu_overlays;
    Task *bars = find_task(TASK_LETTERBOX);
    Vec3 input, light;
    Bar bar;
    int frame_bias;

    carousel_frame += MOTION_STEP;
    frame_bias = -1;
    if (carousel_frame >= (*garage_room_motion)->frames + frame_bias) {
        carousel_frame = 0;
    }

    njControl3D(0);
    set_skater_lighting(&input, &light);

    njControl3D(NJD_CONTROL_3D_SHADOW);
    njSetTexture(garage_texture);
    njCnkEasyDrawMotion(*garage_room_model, *garage_room_motion,
                        carousel_frame);
    njControl3D(0);

    if (bars) {
        int text_x, text_y;
        get_letterbox_bar(&bar, 0);
        if (icons.items[menu->previous]) {
            float x = 0;
            float y = bar.height - bar.limit;
            float z = -0.5F;
            position_sprites(*icons.items[menu->previous], x, y, z);
            draw_sprites(&garage_00_set_000, *icons.items[menu->previous]);
            position_sprites(*labels.items[menu->previous], x, y, z);
            draw_sprites(&garage_00_set_000, *labels.items[menu->previous]);
            position_sprites(*overlays.items[menu->previous], x, y, z);
            draw_sprites(&garage_00_set_000, *overlays.items[menu->previous]);
            position_sprites(menu_marker, x, y, z);
            draw_sprites(&garage_00_set_000, menu_marker);
        }
        set_text_font(0);
        text_x =
            (640 - plain_full_width(map_text[captions.ids[menu->previous]])) /
            2;
        text_y = (int)(bar.limit + 409 - bar.height);
        draw_text(text_x, text_y, -0.5F, map_text[captions.ids[menu->previous]],
                  0xfff0f0f0);
        position_sprites(garage_borders, 0, bar.height - bar.limit, -0.75F);
        draw_sprite(&garage_00_set_000, garage_borders, 0);
        position_sprites(garage_borders, 0, bar.limit - bar.height, -0.75F);
        draw_sprite(&garage_00_set_000, garage_borders, 1);
    }
    if (game_settings.progress[PROGRESS_SHIBUYA_3] == MISSION_CLEARED &&
        game_settings.characters[SKATER_COMBO] == SKATER_AVAILABLE) {
        njSetTexture(&garage_02_set_007);
        njCnkEasyDrawObject(garage_furniture);
    }
    draw_carousel_skaters(&menu->task);
    draw_garage_display();
    draw_garage_alternate();
}

#pragma opt_common_subs reset
#pragma opt_propagation reset

void draw_carousel_skaters(Task *task)
{
    draw_garage_lineup(1);
}

void destroy_garage_carousel(Task *task)
{
}

int carousel_item_id(int index)
{
    MenuIds menu = menu_item_ids;
    return menu.ids[index];
}

/* the camera track's frame at each item. frames[ITEM_COUNT] ends the track,
 * and a pan between ITEM_SAVE and ITEM_EDITOR jumps between it and
 * frames[ITEM_EDITOR] */
static inline float *camera_frames(void)
{
    if (ALTERNATE_CAROUSEL()) {
        return menu_alternate_frames;
    }
    return menu_frames;
}

void set_carousel_camera(GarageCamera *camera, int selected)
{
    float *frames = camera_frames();
    camera->selected = selected;
    camera->frame = frames[camera->selected];
}

int pan_carousel_forward(GarageCamera *camera, int selected)
{
    if (!camera) {
        return 0;
    }
    camera->selected = selected;
    camera->state = PAN_FORWARD;
    return 1;
}

int pan_carousel_back(GarageCamera *camera, int selected)
{
    float *frames = camera_frames();
    if (!camera) {
        return 0;
    }
    if (!camera->selected) {
        camera->frame = frames[ITEM_COUNT];
    }
    camera->selected = selected;
    camera->state = PAN_BACK;
    return 1;
}

int carousel_camera_state(GarageCamera *camera)
{
    return camera->state;
}

void init_carousel_camera(GarageCamera *camera)
{
    camera->state = PAN_START;
    set_carousel_camera(camera, ITEM_STAGE_MAP);
}

void update_carousel_camera(GarageCamera *camera)
{
    float *frames = camera_frames();
    switch (camera->state) {
    case PAN_START:
        camera->state = PAN_IDLE;
        break;
    case PAN_IDLE:
        break;
    case PAN_FORWARD:
        if (camera->selected == 0) {
            camera->frame += MOTION_STEP;
            if (camera->frame >= frames[ITEM_COUNT]) {
                camera->frame = frames[camera->selected];
                camera->state = PAN_IDLE;
            }
        } else {
            camera->frame += MOTION_STEP;
            if (camera->frame >= frames[camera->selected]) {
                camera->frame = frames[camera->selected];
                camera->state = PAN_IDLE;
            }
        }
        break;
    case PAN_BACK:
        camera->frame -= MOTION_STEP;
        if (camera->frame <= frames[camera->selected]) {
            camera->frame = frames[camera->selected];
            camera->state = PAN_IDLE;
        }
        break;
    }
}

void draw_carousel_camera(GarageCamera *camera)
{
    Camera *view = &garage_camera;
    njSetCamera(view);
    if (ALTERNATE_CAROUSEL()) {
        njCameraMotion(view, menu_alternate_track, camera->frame);
    } else {
        njCameraMotion(view, menu_camera_track, camera->frame);
    }
}

void destroy_carousel_camera(GarageCamera *camera)
{
}

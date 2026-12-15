#include "menu/map_input.h"
#include "player/skater.h"
#include "task/stage.h"
#include "draw/ninja_state.h"
#include "timing.h"
#include "object/scene_load.h"
#include "motion/math.h"
#include "menu/garage_map.h"
#include "menu/garage_menu.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "event/letterbox.h"
#include "graffiti/graffiti_menu.h"
#include "task/scene.h"
#include "input/input.h"

FadeTask *garage_map_fade;

#define MAP_FADE(step)                                                         \
    garage_map_fade = (FadeTask *)create_fade_task(&map->task);                \
    begin_fade(garage_map_fade, 0xff000000, step)

void update_garage_map_task(StageMap *map)
{
    GarageMenu *menu = (GarageMenu *)find_task(TASK_GARAGE);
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
    switch (map->state) {
    case MAP_START:
        if (!bars) {
            bars = ensure_menu_letterbox(&map->task);
        }
        show_menu_letterbox(bars, 0.5F);
        MAP_FADE(-(SCREEN_FADE_STEP * MOTION_STEP));
        map->drive = 0;
        map->scanning = start_graffiti_scan(map->drive);
        map->state = MAP_FADE_IN;
        break;
    case MAP_FADE_IN:
        if (map->scanning) {
            finish_map_scan(map);
        }
        if (!get_fade_state(garage_map_fade)) {
            delete_task_reparent_child(&garage_map_fade->task);
            map->state = MAP_WAIT_SCAN;
        }
        break;
    case MAP_WAIT_SCAN:
        if (map->scanning) {
            finish_map_scan(map);
        } else {
            map->state = MAP_BROWSE;
        }
        break;
    case MAP_BROWSE:
        if (buttons[0].pressed & PAD_A) {
            MAP_FADE(SCREEN_FADE_STEP * MOTION_STEP);
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            map->state = MAP_FADE_OUT;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        } else if (buttons[0].pressed & PAD_B) {
            menu->return_mode = GARAGE_RETURN_MAP;
            MAP_FADE((SCREEN_FADE_STEP * MOTION_STEP));
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            map->state = MAP_FADE_OUT;
            map->stage_group = MAP_CANCELLED;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if (garage_stick_pressed(PAD_LEFT) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            MOVE_MAP_CURSOR(map, adjacent_map_location, 135, 180, -180, -135,
                            112.5F, -112.5F);
        } else if (garage_stick_pressed(PAD_RIGHT) ||
                   (buttons[0].pressed & PAD_RIGHT)) {
            MOVE_MAP_CURSOR(map, adjacent_map_location, -45, 0, 0, 45, -67.5F,
                            67.5F);
        } else if (garage_stick_pressed(PAD_UP) ||
                   (buttons[0].pressed & PAD_UP)) {
            MOVE_MAP_CURSOR(map, adjacent_map_location, 45, 90, 90, 135, 22.5F,
                            157.5F);
        } else if (garage_stick_pressed(PAD_DOWN) ||
                   (buttons[0].pressed & PAD_DOWN)) {
            MOVE_MAP_CURSOR(map, adjacent_map_location, -135, -90, -90, -45,
                            -157.5F, -22.5F);
        }
        break;
    case MAP_FADE_OUT:
        if (!get_fade_state(garage_map_fade)) {
            map->state = MAP_LEAVE;
        }
        break;
    case MAP_LEAVE:
        if (map->stage_group == MAP_CANCELLED) {
            set_garage_selection(GARAGE_CAROUSEL);
        } else if (map->selected == MARKER_TOKYO) {
            menu->alternate_menu = 0;
            set_garage_selection(GARAGE_STAGE_MAP);
        } else {
            Scene *scene = (Scene *)find_task(TASK_SCENE);
            menu->skater_select_mode = SELECT_SOLO;
            switch (map->selected) {
            case MARKER_BANTAM:
                map->stage_group = STAGE_BANTAM;
                map->stage_index = GRIND_STORY;
                break;
            case MARKER_GRIND_SQUARE:
                map->stage_group = STAGE_GRIND_SQUARE;
                map->stage_index = GRIND_STORY;
                break;
            case MARKER_BANTAM_GRAFFITI:
                map->stage_group = STAGE_BANTAM;
                map->stage_index = GRIND_JET_GRAFFITI;
                break;
            case MARKER_BANTAM_TECHNIQUE:
                map->stage_group = STAGE_BANTAM;
                map->stage_index = GRIND_JET_TECHNIQUE;
                break;
            case MARKER_BANTAM_CRUSH:
                map->stage_group = STAGE_BANTAM;
                menu->skater_select_mode = SELECT_WITH_RIVAL;
                scene->selected_skater = SKATER_COMBO;
                map->stage_index = GRIND_JET_CRUSH;
                break;
            case MARKER_SQUARE_GRAFFITI:
                map->stage_group = STAGE_GRIND_SQUARE;
                map->stage_index = GRIND_JET_GRAFFITI;
                break;
            case MARKER_SQUARE_TECHNIQUE:
                map->stage_group = STAGE_GRIND_SQUARE;
                map->stage_index = GRIND_JET_TECHNIQUE;
                break;
            case MARKER_SQUARE_CRUSH:
                map->stage_group = STAGE_GRIND_SQUARE;
                menu->skater_select_mode = SELECT_WITH_RIVAL;
                scene->selected_skater = SKATER_CUBE;
                map->stage_index = GRIND_JET_CRUSH;
                break;
            }
            scene->selection.stage_group = map->stage_group;
            scene->selection.stage_index = map->stage_index;
            ensure_scene_loader();
            set_garage_selection(GARAGE_SKATER_SELECT);
        }
        break;
    }
}

void finish_map_scan(StageMap *map)
{
    map->scanning = 0;
}

int adjacent_map_location(StageMap *map, float low, float high, float low2,
                          float high2)
{
    int i;
    int next = map->selected;
    float distance = MARKER_SEARCH_DISTANCE;
    float x = (*garage_map_anchors[next])->position.x;
    float y = (*garage_map_anchors[next])->position.y;
    for (i = 0; i < GRIND_CITY_MARKERS; ++i) {
        if (i != map->selected && !map->marker_states[i]) {
            float dx = (*garage_map_anchors[i])->position.x - x;
            float dy = (*garage_map_anchors[i])->position.y - y;
            float angle = game_angle(dy, dx) * 360.0F / 65536.0F;
            if ((angle > low && angle <= high) ||
                (angle >= low2 && angle < high2)) {
                float length = game_sqrt(dx * dx + dy * dy);
                if (length < distance) {
                    distance = length;
                    next = i;
                }
            }
        }
    }
    return next;
}

void draw_garage_map_task(StageMap *map)
{
    njSetPerspective(MAP_PERSPECTIVE);
    draw_garage_map(map);
}

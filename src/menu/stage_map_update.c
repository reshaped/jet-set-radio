#include "menu/map_input.h"
#include "player/skater.h"
#include "task/stage.h"
#include "graffiti/graffiti_menu.h"
#include "timing.h"
#include "object/scene_load.h"
#include "menu/stage_map.h"
#include "task/scene.h"
#include "task/factories.h"
#include "draw/fade.h"
#include "event/letterbox.h"
#include "menu/garage_menu.h"
#include "input/input.h"

static FadeTask *map_fade;

/* BANK_SYSTEM's sound as the map opens on its cover */
#define COVER_SOUND 14

void update_stage_map_task(Task *task)
{
    StageMap *map = (StageMap *)task;
    GarageMenu *garage = (GarageMenu *)find_task(TASK_GARAGE);
    Task *bars = find_task(TASK_LETTERBOX);

    if (bars) {
        Bar top, bottom;
        get_letterbox_bar(&top, 0);
        get_letterbox_bar(&bottom, 1);
        top.limit = bottom.limit = 86;
        top.depth = bottom.depth = -2;
        set_letterbox_bar(&top, 0);
        set_letterbox_bar(&bottom, 1);
    }

    switch (map->state) {
    case MAP_START:
        if (!bars) {
            bars = ensure_menu_letterbox(task);
        }
        show_menu_letterbox(bars, 0.5F);
        map_fade = (FadeTask *)create_fade_task(task);
        begin_fade(map_fade, 0xff000000, -(SCREEN_FADE_STEP * MOTION_STEP));
        map->drive = 0;
        map->scanning = start_graffiti_scan(map->drive);
        if (map->show_cover) {
            PLAY_MENU_SOUND(COVER_SOUND);
        }
        map->state = MAP_FADE_IN;
        break;
    case MAP_FADE_IN:
        if (map->scanning) {
            end_map_scan(map);
        }
        if (!get_fade_state(map_fade)) {
            delete_task_reparent_child(&map_fade->task);
            map->state = MAP_WAIT_SCAN;
        }
        break;
    case MAP_WAIT_SCAN:
        if (map->scanning) {
            end_map_scan(map);
        } else if (map->show_cover) {
            map->state = MAP_REVEAL_CHALLENGE;
        } else {
            map->state = MAP_BROWSE;
        }
        break;
    case MAP_BROWSE:
        if (buttons[0].pressed & PAD_A) {
            map_fade = (FadeTask *)create_fade_task(task);
            begin_fade(map_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            map->state = MAP_FADE_OUT;
            PLAY_MENU_SOUND(MENU_SOUND_CONFIRM);
        } else if (buttons[0].pressed & PAD_B) {
            garage->return_mode = GARAGE_RETURN_MAP;
            map_fade = (FadeTask *)create_fade_task(task);
            begin_fade(map_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
            if (bars) {
                hide_menu_letterbox(bars, 0.5F);
            }
            map->state = MAP_FADE_OUT;
            map->stage_group = MAP_CANCELLED;
            PLAY_MENU_SOUND(MENU_SOUND_CANCEL);
        } else if (garage_stick_pressed(PAD_LEFT) ||
                   (buttons[0].pressed & PAD_LEFT)) {
            MOVE_MAP_CURSOR(map, nearest_marker, 135, 180, -180, -135, 112.5F,
                            -112.5F);
        } else if (garage_stick_pressed(PAD_RIGHT) ||
                   (buttons[0].pressed & PAD_RIGHT)) {
            MOVE_MAP_CURSOR(map, nearest_marker, -45, 0, 0, 45, -67.5F, 67.5F);
        } else if (garage_stick_pressed(PAD_UP) ||
                   (buttons[0].pressed & PAD_UP)) {
            MOVE_MAP_CURSOR(map, nearest_marker, 45, 90, 90, 135, 22.5F,
                            157.5F);
        } else if (garage_stick_pressed(PAD_DOWN) ||
                   (buttons[0].pressed & PAD_DOWN)) {
            MOVE_MAP_CURSOR(map, nearest_marker, -135, -90, -90, -45, -157.5F,
                            -22.5F);
        }
        break;
    case MAP_REVEAL_CHALLENGE:
        garage->return_mode = GARAGE_RETURN_CHALLENGE;
        map->stage_group = MAP_CANCELLED;
        map_fade = (FadeTask *)create_fade_task(task);
        begin_fade(map_fade, 0xff000000, (SCREEN_FADE_STEP * MOTION_STEP));
        if (bars) {
            hide_menu_letterbox(bars, 0.5F);
        }
        map->state = MAP_FADE_OUT;
        break;
    case MAP_FADE_OUT:
        if (!get_fade_state(map_fade)) {
            map->state = MAP_LEAVE;
        }
        break;
    case MAP_LEAVE:
        if (map->stage_group == MAP_CANCELLED) {
            set_garage_selection(GARAGE_CAROUSEL);
        } else if (map->selected == MARKER_GRIND_CITY) {
            garage->alternate_menu = 1;
            set_garage_selection(GARAGE_GRIND_CITY_MAP);
        } else {
            Scene *scene = (Scene *)find_task(TASK_SCENE);
            garage->skater_select_mode = SELECT_SOLO;
            switch (map->selected) {
            case MARKER_SHIBUYA_GRAFFITI:
                map->stage_group = STAGE_SHIBUYA;
                map->stage_index = TOKYO_JET_GRAFFITI;
                break;
            case MARKER_SHIBUYA_1:
                map->stage_group = STAGE_SHIBUYA;
                map->stage_index = 0;
                break;
            case MARKER_SHIBUYA_TECHNIQUE:
                map->stage_group = STAGE_SHIBUYA;
                map->stage_index = TOKYO_JET_TECHNIQUE;
                break;
            case MARKER_SHIBUYA_2:
                map->stage_group = STAGE_SHIBUYA;
                map->stage_index = 1;
                break;
            case MARKER_SHIBUYA_CRUSH:
                map->stage_group = STAGE_SHIBUYA;
                garage->skater_select_mode = SELECT_WITH_RIVAL;
                scene->selected_skater = SKATER_BEAT;
                map->stage_index = TOKYO_JET_CRUSH;
                break;
            case MARKER_SHIBUYA_3:
                map->stage_group = STAGE_SHIBUYA;
                map->stage_index = 2;
                scene->selected_skater = SKATER_POISON_JAM;
                break;
            case MARKER_SHIBUYA_4:
                map->stage_group = STAGE_SHIBUYA;
                map->stage_index = 3;
                break;
            case MARKER_KOGANE_GRAFFITI:
                map->stage_group = STAGE_KOGANE;
                map->stage_index = TOKYO_JET_GRAFFITI;
                break;
            case MARKER_KOGANE_1:
                map->stage_group = STAGE_KOGANE;
                map->stage_index = 0;
                break;
            case MARKER_KOGANE_TECHNIQUE:
                map->stage_group = STAGE_KOGANE;
                map->stage_index = TOKYO_JET_TECHNIQUE;
                break;
            case MARKER_KOGANE_2:
                map->stage_group = STAGE_KOGANE;
                map->stage_index = 1;
                break;
            case MARKER_KOGANE_CRUSH:
                map->stage_group = STAGE_KOGANE;
                garage->skater_select_mode = SELECT_WITH_RIVAL;
                scene->selected_skater = SKATER_GUM;
                map->stage_index = TOKYO_JET_CRUSH;
                break;
            case MARKER_KOGANE_3:
                map->stage_group = STAGE_KOGANE;
                map->stage_index = 2;
                scene->selected_skater = SKATER_NOISE_TANKS;
                break;
            case MARKER_KOGANE_4:
                map->stage_group = STAGE_KOGANE;
                map->stage_index = 3;
                break;
            case MARKER_BENTEN_GRAFFITI:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = TOKYO_JET_GRAFFITI;
                break;
            case MARKER_BENTEN_1:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = 0;
                break;
            case MARKER_BENTEN_TECHNIQUE:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = TOKYO_JET_TECHNIQUE;
                break;
            case MARKER_BENTEN_2:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = 1;
                break;
            case MARKER_BENTEN_CRUSH:
                map->stage_group = STAGE_BENTEN;
                garage->skater_select_mode = SELECT_WITH_RIVAL;
                scene->selected_skater = SKATER_TAB;
                map->stage_index = TOKYO_JET_CRUSH;
                break;
            case MARKER_BENTEN_3:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = 2;
                scene->selected_skater = SKATER_LOVE_SHOCKERS;
                break;
            case MARKER_BENTEN_4:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = 3;
                break;
            case MARKER_BENTEN_5:
                map->stage_group = STAGE_BENTEN;
                map->stage_index = 4;
                break;
            case MARKER_FINAL:
                map->stage_group = STAGE_FINAL;
                map->stage_index = 0;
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

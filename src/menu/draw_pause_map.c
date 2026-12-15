#include "timing.h"
#include "menu/pause_menu.h"
#include "draw/screen.h"
#include "draw/matrix.h"
#include "save/settings.h"
#include "enemy/enemy_tracking.h"
#include "player/player.h"
#include "stages/stage_targets.h"

/* CodeWarrior optimizes this file for speed, not size */
#ifdef __MWERKS__
#pragma optimize_for_size off
#endif

#if defined(__MWERKS__) || defined(DREAMCAST)
#include "draw/game_resources.h"
#else
extern Model *pause_map_models[];
extern Motion *pause_map_motions[];
#define GAME_MODEL(offset) pause_map_models[(offset) / 4]
#define GAME_MOTION(offset) pause_map_motions[(offset) / 4]
#endif

#ifdef __MWERKS__
#define AREA_TARGET_LIMIT 256

typedef union {
    Vec3 row[TARGET_AREA_COUNT][AREA_TARGET_LIMIT];
    union {
        Vec3 start;
        float words[256];
    } block[18];
} MapPositions;

/* AREA_POINT(i, j) is positions.row[i][j], reached through block 3i. each
 * row's AREA_TARGET_LIMIT points fill three 256-word blocks */
#define AREA_POINT(i, j)                                                       \
    ((&positions.block[((i) << 1) + (unsigned)(i)].start)[j])
#else
/* the port draws the targets the original draws. it walks the area's list
 * once to find them, where the original calls required_target_at for each
 * index */
static void draw_area_targets(PauseMenu *menu, int area, float size)
{
    StageTarget *target = required_target_at(area, 0);
    for (; target; target = (StageTarget *)target->task.next) {
        if (target->required && target->state && !target->state->completed &&
            target->object) {
            draw_pause_marker(menu, 0, GAME_MODEL(0x190), 0, size, 0,
                              target->object->position);
        }
    }
}
#endif

void draw_pause_map(PauseMenu *menu)
{
    RenderScreen screen;
    View view;
    float saved[4][4];
#ifdef __MWERKS__
    MapPositions positions;
    int completed[TARGET_AREA_COUNT][AREA_TARGET_LIMIT];
    MapPlayers others = game_menu_initial;
    MapOverview last = game_menu_last;
#else
    MapPlayers others;
#endif
    int count;
    int i;
#ifdef __MWERKS__
    int j;
#endif
    Player *player;
    EnemyPoint *enemy;
#ifdef __MWERKS__
    StageTarget *target;
#endif
    Model *model;
    Motion *motion;
    float size;
    int k;

#ifndef __MWERKS__
    if (!menu->view || !menu->view->models || menu->view->scale == 0 ||
        (unsigned)menu->group >= MAP_GROUP_COUNT) {
        return;
    }
#endif
    player = (Player *)find_task(TASK_PLAYER);
    others.player[0] = (Player *)find_task(TASK_PLAYER + 1);
    others.player[1] = (Player *)find_task(TASK_PLAYER + 2);
    others.player[2] = (Player *)find_task(TASK_PLAYER + 3);
    screen.dist = 500;
    screen.w = 640;
    screen.h = 480;
    screen.cx = menu->view->position.x;
    screen.cy = menu->view->position.y;
    njSetScreen(&screen);
    njGetMatrix(MATRIX_ARG(saved));
    njInitView(&view);
    njSetView(&view);
    njControl3D(0);
    njCnkSetEasyLight(1, 1, 1);
    njCnkSetEasyLightIntensity(1 / menu->view->scale, 0.5F / menu->view->scale);
    njCnkSetEasyLightColor(1, 1, 1);
    njPushMatrix(0);
    translate(0, 0, menu->view->position.z);
    scale_matrix(menu->view->scale, menu->view->scale, menu->view->scale);
    for (i = 0; menu->view->models[i]; ++i) {
        draw_easy_model_depth(*menu->view->models[i], -0.5F);
    }
    if (menu->frame % GAME_TICKS_PER_SECOND < GAME_TICKS_PER_SECOND / 2 &&
        menu->group != STAGE_FINAL
#ifndef __MWERKS__
        && player
#endif
    ) {
        draw_pause_marker(menu, player->angle, GAME_MODEL(0x000), 0, 0.25F,
                          0.3F, player->position);
    }
    if (menu->frame % GAME_TICKS_PER_SECOND < GAME_TICKS_PER_SECOND / 2) {
        for (i = 0; i < 3L; ++i) {
            player = others.player[i];
            if (!player || !(player->flags & PLAYER_SECONDARY)) {
                continue;
            }
            if ((player->flags & PLAYER_FINISH_ON_TAG) &&
                player->stage_target && player->stage_target->completed) {
                continue;
            }
            switch (player->character) {
            case SKATER_POISON_JAM:
            case SKATER_POISON_JAM_ALT:
                model = GAME_MODEL(0x194);
                motion = GAME_MOTION(0x198);
                break;
            case SKATER_LOVE_SHOCKERS:
                model = GAME_MODEL(0x19c);
                motion = GAME_MOTION(0x1a0);
                break;
            case SKATER_NOISE_TANKS:
                model = GAME_MODEL(0x1a4);
                motion = GAME_MOTION(0x1a8);
                break;
            default:
                model = GAME_MODEL(0x004);
                motion = 0;
                break;
            }
            draw_pause_marker(menu, player->angle, model, motion, 0.25F, 0.145F,
                              player->position);
        }
    }
    enemy = get_enemy_points(&count);
    for (k = 0; (unsigned)k < (unsigned)count; ++k, ++enemy) {
        switch (enemy->attribute) {
        case 17:
            draw_pause_marker(menu, 0, GAME_MODEL(0x180), GAME_MOTION(0x184),
                              0.25F, 0.4F, enemy->position);
            break;
        case 13:
        case 15:
        case 32:
            draw_pause_marker(menu, 0, GAME_MODEL(0x1ac), GAME_MOTION(0x1b0),
                              0.25F, 0.4F, enemy->position);
            break;
        default:
            draw_pause_marker(menu, 0, GAME_MODEL(0x188), GAME_MOTION(0x18c),
                              0.25F, 0.4F, enemy->position);
            break;
        }
    }
    if (get_play_state() == PLAY_UNUSED_7 ||
        get_play_state() == PLAY_JET_CRUSH) {
        size = 0.48F;
    } else {
        size = 0.32F;
    }
#ifdef __MWERKS__
    /* the whole-map view, Benten 2 and the compact menu show every area's
     * targets. other views show their own area's. nothing checks that an
     * area has no more than AREA_TARGET_LIMIT */
    if (menu->area == last.area[menu->group] ||
        get_stage_id() == PROGRESS_BENTEN_2 || menu->mode == PAUSE_COMPACT) {
        for (i = 0; (unsigned)i < TARGET_AREA_COUNT; ++i) {
            j = 0;
            do {
                target = required_target_at(i, j);
                if (target) {
                    Vec3 *point = &target->object->position;
                    positions.row[i][j].x = point->x;
                    positions.row[i][j].y = point->y;
                    positions.row[i][j].z = point->z;
                    completed[i][j] = target->state->completed;
                    if (!completed[i][j]) {
                        draw_pause_marker(menu, 0, GAME_MODEL(0x190), 0, size,
                                          0, positions.row[i][j]);
                    }
                }
                ++j;
            } while (target);
        }
    } else {
        i = menu->area;
        j = 0;
        do {
            target = required_target_at(i, j);
            if (target) {
                Vec3 *point = &target->object->position;
                AREA_POINT(i, j).x = point->x;
                AREA_POINT(i, j).y = point->y;
                AREA_POINT(i, j).z = point->z;
                completed[i][j] = target->state->completed;
                if (!completed[i][j]) {
                    draw_pause_marker(menu, 0, GAME_MODEL(0x190), 0, size, 0,
                                      AREA_POINT(i, j));
                }
            }
            ++j;
        } while (target);
    }
#else
    if (menu->area == game_menu_last.area[menu->group] ||
        get_stage_id() == PROGRESS_BENTEN_2 || menu->mode == PAUSE_COMPACT) {
        for (i = 0; i < TARGET_AREA_COUNT; ++i) {
            draw_area_targets(menu, i, size);
        }
    } else if ((unsigned)menu->area < TARGET_AREA_COUNT) {
        draw_area_targets(menu, menu->area, size);
    }
#endif
    njPopMatrix(1);
    njSetMatrix(0, MATRIX_ARG(saved));
    init_game_screen(&screen, 500, 320, 240);
    njSetScreen(&screen);
}

#include "save/settings.h"
#include "stages/group.h"
#include "menu/pause_menu.h"

void destroy_pause_menu(PauseMenu *menu)
{
    set_pause_hud_visible(1);
    resume_vibration();
}

int pause_map_group(void)
{
    StageGroupTask *stage = (StageGroupTask *)find_task(TASK_STAGE);
#ifdef NONMATCHING
    if (!stage) {
        return 0;
    }
#endif
    switch (stage->group) {
    case STAGE_SHIBUYA:
        return 0;
    case STAGE_KOGANE:
        return 1;
    case STAGE_BENTEN:
        return 2;
    case STAGE_FINAL:
        return 3;
    case STAGE_BANTAM:
        return 4;
    case STAGE_GRIND_SQUARE:
        return 5;
    }
    return 0;
}

int pause_map_area(int group)
{
    MapAreaLimits areas = game_area_last;
    int area, stage, state;
#ifdef NONMATCHING
    if ((unsigned)group >= MULTI_AREA_GROUPS) {
#else
    if (group >= MULTI_AREA_GROUPS) {
#endif
        return 0;
    }
    area = get_stage_area();
    stage = get_stage_id();
    state = get_play_state();
#ifdef NONMATCHING
    if (area < 0) {
        return areas.last[group];
    }
#endif
    if (area > areas.last[group] || stage == PROGRESS_COMBO_AND_CUBE ||
        stage == PROGRESS_SLATE || stage == PROGRESS_YOYO ||
        (unsigned)state - 7 <= 1 || (!group && !area)) {
        return areas.last[group];
    }
    return area;
}

void draw_pause_marker(PauseMenu *menu, int angle, Model *model, Motion *motion,
                       float size, float depth, Vec3 point)
{
    float scale;
#ifdef NONMATCHING
    if (!model || !menu->view || menu->view->scale == 0) {
        return;
    }
    if (motion && !motion->frames) {
        motion = 0;
    }
#else
    get_stage_area();
    pause_map_group();
#endif
    njPushMatrix(0);
    scale = 0.01024F - menu->view->scale * 0.012F;
    translate(point.x * scale, -(point.z * scale), depth);
    scale_matrix(size * 0.035F / menu->view->scale,
                 size * 0.035F / menu->view->scale, 0.035F / menu->view->scale);
    rotate_z(angle);
    if (!motion) {
        draw_easy_model_depth(model, -0.5F);
    } else {
        draw_easy_motion_offset(model, motion, menu->frame % motion->frames, 0,
                                0, 1);
    }
    njPopMatrix(1);
}

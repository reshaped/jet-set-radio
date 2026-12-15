#include "timing.h"
#include "effect/player_effects.h"
#include "motion/angles.h"
#include "effect/effect_skate.h"
#include "player/player_assets.h"

#define SPRAY(task) ((PointSpray *)(task))

void init_point_spray(Task *task, void *arg)
{
    SPRAY(task)->model = player_effect_models[EFFECT_SPRAY];
    SPRAY(task)->textures = effect_texture(EFFECT_SPRAY);
    SPRAY(task)->motion = player_effect_motions[EFFECT_SPRAY];
    SPRAY(task)->frame = 0;
    SPRAY(task)->index = (int)arg;
}

void update_point_spray(Task *task)
{
    Player *player = (Player *)task->parent;
    float scale = 1;
    SPRAY(task)->visible = 0;
    if (player->spray_point_active) {
        int index = SPRAY(task)->index;
        Vec3 point = *vec_at(player->points, index);

        njPushMatrixEx();
        njTranslateEx(&point);
        rotate_x(ANGLE_QUARTER_TURN);
        scale_matrix(scale, scale, scale);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();
        advance_motion(SPRAY(task)->motion, &SPRAY(task)->frame, MOTION_STEP,
                       MOTION_LOOP);
        SPRAY(task)->visible = 1;
    }
}

void draw_point_spray(Task *task)
{
    if (origin_visible(25, 500) && SPRAY(task)->visible) {
        njControl3D(0);
        njSetTexture(SPRAY(task)->textures);
        draw_motion(SPRAY(task)->model, SPRAY(task)->motion, SPRAY(task)->frame,
                    MESH_SIMPLE);
    }
}

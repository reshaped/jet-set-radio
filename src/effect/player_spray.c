#include "timing.h"
#include "effect/player_effects.h"
#include "motion/angles.h"
#include "effect/effect_skate.h"
#include "player/player_assets.h"

typedef struct {
    Command command;
    Model *model;
    TextureList *textures;
    Motion *motion;
    float frame;
} SprayCommand;

void capture_player_spray(Task *task, Command *command);
void render_player_spray(Command *command);

#define SPRAY(task) ((PlayerSpray *)(task))
#define SPRAY_COMMAND(command) ((SprayCommand *)(command))

void init_player_spray(Task *task)
{
    if (task->parent && task->parent->id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, task->parent->id);
    }
    SPRAY(task)->model = player_effect_models[EFFECT_SPRAY];
    SPRAY(task)->textures = effect_texture(EFFECT_SPRAY);
    SPRAY(task)->motion = player_effect_motions[EFFECT_SPRAY];
    SPRAY(task)->frame = 0;
}

#define AIM_SPRAY()                                                            \
    do {                                                                       \
        yaw = game_angle(start.x - end.x, start.z - end.z);                    \
        pitch =                                                                \
            game_angle(end.y - start.y, horizontal_distance(&start, &end));    \
        njPushMatrixEx();                                                      \
        njTranslateEx(&start);                                                 \
        rotate_y(yaw);                                                         \
        rotate_x(pitch + ANGLE_HALF_TURN);                                     \
        scale_matrix(1, 1, 1);                                                 \
        task->flags |= TASK_MATRIX;                                            \
        njGetMatrix(MATRIX_ARG(task->matrix));                                 \
        njPopMatrixEx();                                                       \
        advance_motion(SPRAY(task)->motion, &SPRAY(task)->frame, MOTION_STEP,  \
                       0);                                                     \
        SPRAY(task)->visible = 1;                                              \
        create_command(task, render_player_spray, capture_player_spray, 0,     \
                       sizeof(SprayCommand));                                  \
    } while (0)

void update_player_spray(Task *task)
{
    Player *player = (Player *)task->parent;
    Vec3 start, end;
    int yaw, pitch;
    if (player->state == PLAYER_STATE_FINISH ||
        player->state == PLAYER_STATE_STAGE_CLEAR) {
        delete_task(task);
        return;
    }
    if (player->action_motion_flags & PLAYER_MOTION_SPRAY) {
        start = player->points[PLAYER_POINT_SPRAY_START];
        end = player->points[PLAYER_POINT_SPRAY_END];
        AIM_SPRAY();
    } else if (player->spraying) {
        start = player->points[PLAYER_POINT_SPRAY_START];
        end = player->target_center;
        AIM_SPRAY();
    } else {
        SPRAY(task)->visible = 0;
    }
}

void draw_player_spray(Task *task)
{
    if (origin_visible(25, 500) && SPRAY(task)->visible) {
        njControl3D(0);
        njSetTexture(SPRAY(task)->textures);
        draw_motion(SPRAY(task)->model, SPRAY(task)->motion, SPRAY(task)->frame,
                    MESH_SIMPLE);
    }
}

void capture_player_spray(Task *task, Command *command)
{
    SPRAY_COMMAND(command)->textures = SPRAY(task)->textures;
    SPRAY_COMMAND(command)->model = SPRAY(task)->model;
    SPRAY_COMMAND(command)->motion = SPRAY(task)->motion;
    SPRAY_COMMAND(command)->frame = SPRAY(task)->frame;
}

void render_player_spray(Command *command)
{
    if (origin_visible(25, 500)) {
        njControl3D(0);
        njSetTexture(SPRAY_COMMAND(command)->textures);
        draw_motion(SPRAY_COMMAND(command)->model,
                    SPRAY_COMMAND(command)->motion,
                    SPRAY_COMMAND(command)->frame, MESH_SIMPLE);
    }
}

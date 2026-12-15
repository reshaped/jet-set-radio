#include "effect/hit.h"
#include "timing.h"
#include "runtime.h"
#include "motion/angles.h"
#include "effect/effect_motion.h"

/* a hit trail's life starts at HIT_TRAIL_LIFE and falls by 1 every
 * HIT_TRAIL_FADE_SECONDS. so the trail lives 3 seconds. its scale follows life
 * down from 1 */
#define HIT_TRAIL_LIFE 5.0F
#define HIT_TRAIL_FADE_SECONDS 0.6F

typedef struct {
    Command command;
    float scale;
    Model *model;
    TextureList *texture;
} TrailCommand;

void capture_hit_trail(Task *task, Command *command);
void render_hit_trail(Command *command);

void init_hit_trail(Task *task, void *arg)
{
    TrailEffect *effect = (TrailEffect *)task;
    effect->player_id = (unsigned)arg >> HIT_PLAYER_SHIFT;
    effect->part = (unsigned)arg & HIT_PART_MASK;
    effect->index = 0;
    effect->count = HIT_TRAIL_FRAMES;
    effect->life = HIT_TRAIL_LIFE;
    effect->scale = 1.0F;
    effect->position =
        ((Player *)find_task(effect->player_id))->effect_position;
    if (effect->player_id != TASK_PLAYER) {
        setup_task_work(task, WORK_REPEAT_REFERENCE, effect->player_id);
    }
}

void update_hit_trail(Task *task)
{
    TrailEffect *effect = (TrailEffect *)task;
    Player *player = (Player *)find_task(effect->player_id);
    if (player) {
        effect->model = player_effect_model(hit_trail_models[effect->index]);
        effect->texture =
            player_effect_texture(hit_trail_models[effect->index]);

        /* position is effect_position as the last update left it, so the
         * trail lags the skater by a tick */
        njPushMatrixEx();
        njTranslateEx(&effect->position);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();

        effect->index = (effect->index + 1) % effect->count;
        effect->life -= 1.0F / (GAME_TICKS_PER_SECOND * HIT_TRAIL_FADE_SECONDS);
        if (effect->life > 1.0F) {
            effect->scale = 1.0F;
        } else {
            effect->scale = effect->life;
        }
        effect->scale += (float)rand() / RAND_RANGE * 0.5F;

        if (effect->life <= 0.0F || player->state == PLAYER_STATE_GRAFFITI) {
            delete_task(task);
        } else {
            create_command(task, render_hit_trail, capture_hit_trail, 0,
                           sizeof(TrailCommand));
        }
        effect->position = player->effect_position;
    } else {
        delete_task(task);
    }
}

#define DRAW_TRAIL(effect)                                                     \
    if (origin_visible(EFFECT_CULL_RADIUS, EFFECT_DRAW_DISTANCE)) {            \
        njControl3D(0);                                                        \
        njPushMatrixEx();                                                      \
        njUnitRotPortion(0);                                                   \
        rotate_z(ANGLE_HALF_TURN);                                             \
        scale_matrix((effect)->scale, (effect)->scale, (effect)->scale);       \
        njSetTexture((effect)->texture);                                       \
        njCnkEasyDrawObject((effect)->model);                                  \
        njPopMatrixEx();                                                       \
    }

void draw_hit_trail(Task *task)
{
    DRAW_TRAIL((TrailEffect *)task)
}

void capture_hit_trail(Task *task, Command *command)
{
    TrailEffect *effect = (TrailEffect *)task;
    TrailCommand *cmd = (TrailCommand *)command;
    cmd->scale = effect->scale;
    cmd->texture = effect->texture;
    cmd->model = effect->model;
}

void render_hit_trail(Command *command)
{
    DRAW_TRAIL((TrailCommand *)command)
}

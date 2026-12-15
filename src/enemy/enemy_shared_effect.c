#include "enemy/enemy_shared_effect.h"
#include "motion/angles.h"

void create_enemy_beam_effect(Vec3 *position, Vec3 *target, int mode,
                              unsigned type, int *result)
{
    Task *parent = find_task(TASK_HUD_ROOT);
#ifdef NONMATCHING
    if (mode == BEAM_PROBE && !result) {
        return;
    }
#endif
    if (parent) {
        EnemyEffect *e = EFFECT(create_task_with_arg(
            parent, update_enemy_beam_effect, draw_enemy_beam_effect,
            init_enemy_beam_effect, destroy_enemy_beam_effect,
            sizeof(EnemyEffect), allocate_effect_id(), (void *)mode, 0));
        e->position = e->origin = *position;
        e->target = *target;
        e->type = type;
        e->result = result;
        if (result) {
            *result = 0;
        }
    }
}

void init_enemy_beam_effect(Task *task, void *arg)
{
    EnemyEffect *e = EFFECT(task);
    Player *player = (Player *)find_task(TASK_PLAYER);
    int mode = (int)arg;
#ifdef NONMATCHING
    if (mode == BEAM_HIT && !player) {
        mode = BEAM_GROUND;
    }
#endif
    if (mode == BEAM_HIT && !enemy_can_target_player() &&
        player->hit_timer > 0) {
        mode = BEAM_GROUND;
    }
    e->mode = mode;
    e->state = BEAM_AIM;
    if (mode != BEAM_PROBE) {
        e->model = enemy_shared_model;
        e->motion = enemy_shared_motion;
        e->frame = 0;
        e->body = create_body(32, 1, 0, &enemy_shared_sphere_model);
    } else {
        e->body = 0;
    }
    e->flags = BEAM_HIDDEN;
    e->segment = create_segment(task->id);
}

void destroy_enemy_beam_effect(Task *task)
{
    EnemyEffect *e = EFFECT(task);
    free_segment(e->segment);
    if (e->body) {
        free_body(e->body);
    }
    free_effect_id(task->id);
}

void update_enemy_beam_effect(Task *task)
{
    EnemyEffect *e = EFFECT(task);
    enemy_shared_states[e->state](task);
    if (!(e->flags & BEAM_HIDDEN) || e->state == BEAM_CHECK_LINE ||
        e->state == BEAM_CHECK_BODY) {
        if (e->sound) {
            if (e->sound->finished) {
                delete_task(&e->sound->task);
                e->sound = 0;
            } else {
                position_effect(e->sound, &e->position);
            }
        }
        njPushMatrixEx();
        njTranslateEx(&e->position);
        rotate_y(e->rotation.y);
        rotate_x(-e->rotation.x);
        rotate_z(-e->rotation.z);
        rotate_x(ANGLE_QUARTER_TURN);
        task->flags |= TASK_MATRIX;
        njGetMatrix(MATRIX_ARG(task->matrix));
        njPopMatrixEx();
        if (e->state == BEAM_CHECK_BODY) {
            register_enemy_effect_body(task);
        }
    }
}

void draw_enemy_beam_effect(Task *task)
{
    if (!(EFFECT(task)->flags & BEAM_HIDDEN)) {
        njControl3D(0);
        draw_motion(EFFECT(task)->model, EFFECT(task)->motion,
                    EFFECT(task)->frame, MESH_TOON);
    }
}

#include "collision/motion_call.h"
#include "enemy/enemy_shared_effect.h"

void register_enemy_effect_body(Task *task)
{
    EnemyEffect *effect = EFFECT(task);
    Player *player = (Player *)find_task(TASK_PLAYER);

#ifdef NONMATCHING
    if (!player) {
        return;
    }
#endif
    effect->body->parts->position = effect->origin;
    njPushMatrixEx();
    njTranslateEx(&player->effect_position);
    REGISTER_MOTION(body_call, effect->body, 0, 0.0F, &effect->body_hits,
                    task->id);
    njPopMatrixEx();
}

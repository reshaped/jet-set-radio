#include <assert.h>
#include "enemy/enemy_effect.c"

int request_busy, request_end_busy;
Motion **enemy_effect_motions[ENEMY_EFFECT_TYPES];
int enemy_effect_sounds[ENEMY_EFFECT_TYPES];
static EnemyResources resources;
static int retained, released, freed;

void delete_task(Task *task)
{
    task->flags |= TASK_DELETE;
}

EnemyResources *get_enemy_resources(unsigned type)
{
    assert(type < ENEMY_EFFECT_TYPES);
    return &resources;
}

void free_effect_id(unsigned id)
{
    assert(id == 7);
    ++freed;
}

void retain_enemy_bank(unsigned type)
{
    assert(!type);
    ++retained;
}

void release_enemy_bank(unsigned type)
{
    assert(!type);
    ++released;
}

/* init deletes an effect whose type lacks any of its resources. destroy
 * then frees only its id, and leaves the busy flags and the bank alone.
 * only the port has these guards */
static void reject(unsigned type)
{
    EnemyEffect effect = {0};
    effect.task.id = 7;
    init_enemy_effect(&effect.task, (void *)(unsigned long)type);
    assert((effect.task.flags & TASK_DELETE) && !effect.count);
    destroy_enemy_effect(&effect.task);
    assert(!request_busy && !request_end_busy);
    assert(!retained && !released);
}

int main(void)
{
    EnemyEffect effect = {0};
    Motion *still = (Motion *)-1;
    Model *model = 0, *shadow = 0;
    TextureList *textures = 0;

    reject(ENEMY_EFFECT_TYPES);
    reject(1);
    enemy_effect_motions[0] = &still;
    reject(0);
    resources = (EnemyResources){&model, &textures, &shadow, 0, 0};
    /* ENEMY_ROCKET also needs its second part */
    enemy_effect_motions[ENEMY_ROCKET] = &still;
    reject(ENEMY_ROCKET);
    assert(freed == 4);

    effect.task.id = 7;
    init_enemy_effect(&effect.task, 0);
    assert(!(effect.task.flags & TASK_DELETE) && !effect.motion);
    assert(request_busy && retained == 1);
    destroy_enemy_effect(&effect.task);
    assert(request_end_busy && released == 1 && freed == 5);
    return 0;
}

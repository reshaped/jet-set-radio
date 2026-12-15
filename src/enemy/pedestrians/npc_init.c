#include "enemy/pedestrians/npc_route.h"

RouteNpc *npc_slots[NPC_SLOTS];

#pragma opt_propagation off
/* each NPC's first update runs npc_init_state, which sets most of these
 * fields again. it zeroes timer before any read, so the value set here from
 * the task's address is never used */
#define INIT_NPC_BANK(n)                                                       \
    void init_##n(Task *task, void *arg)                                       \
    {                                                                          \
        RouteNpc *npc = NPC(task);                                             \
        RoutePlacement *entry = arg;                                           \
        unsigned index = entry->model & 0xff;                                  \
        npc->texture = n##_model_textures[index];                              \
        npc->model = n##_models[index];                                        \
        npc->motions = n##_motions;                                            \
        npc->extra_motions = n##_extra_motions;                                \
        npc->motion = npc->motions[entry->motion];                             \
        if (!npc->model)                                                       \
            delete_task(task);                                                 \
        npc->flags = (NPC_CULLED | NPC_HIDDEN);                                \
        npc->model_settings = &npc_route_models[index];                        \
        npc->motion_settings = &npc_route_motions[entry->motion];              \
        npc->frame = 0;                                                        \
        npc->state = NPC_INIT;                                                 \
        npc->point = 1;                                                        \
        npc->player = (Player *)find_task(TASK_PLAYER);                        \
        npc->placement = entry;                                                \
        npc->sound = 0;                                                        \
        npc->speed = npc->motion_settings->speed;                              \
        npc->timer = (unsigned)task & 0xff;                                    \
        if ((entry->model & 0xff) != NPC_ALT_MODEL_A &&                        \
            (entry->model & 0xff) != NPC_ALT_MODEL_B)                          \
            npc->segment = create_segment(task->id);                           \
    }

INIT_NPC_BANK(crowd_a)
INIT_NPC_BANK(crowd_b)
INIT_NPC_BANK(crowd_c)

void init_crowd_e(Task *task, void *arg)
{
    RouteNpc *npc = NPC(task);
    RoutePlacement *entry = arg;
    unsigned index = ((RoutePlacement *)arg)->model & 0xff;
    unsigned local;
    if (index < CROWD_E_FIRST_MODEL) {
        delete_task(task);
        /* @bug delete_task only marks the task, and the original goes on to
         * index crowd_e's tables by local, which has wrapped. the port
         * returns */
#ifdef NONMATCHING
        return;
#endif
    }
    local = index - CROWD_E_FIRST_MODEL;
    npc->texture = crowd_e_model_textures[local];
    npc->model = crowd_e_models[local];
    npc->motions = crowd_e_motions;
    npc->extra_motions = crowd_e_extra_motions;
    npc->motion = npc->motions[entry->motion];
    if (!npc->model) {
        delete_task(task);
    }
    npc->flags = (NPC_CULLED | NPC_HIDDEN);
    npc->model_settings = &npc_route_models[index];
    npc->motion_settings = &npc_route_motions[entry->motion];
    npc->frame = 0;
    npc->state = NPC_INIT;
    npc->point = 1;
    npc->player = (Player *)find_task(TASK_PLAYER);
    npc->placement = entry;
    npc->sound = 0;
    npc->speed = npc->motion_settings->speed;
    npc->timer = (unsigned)task & 0xff;
    npc->segment = create_segment(task->id);
}

#pragma opt_propagation reset

void destroy_npc(Task *task)
{
    if (NPC(task)->segment) {
        free_segment(NPC(task)->segment);
    }
    free_effect_id(task->id);
}

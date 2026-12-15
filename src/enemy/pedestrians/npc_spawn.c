#include "enemy/pedestrians/npc_route.h"
#include "system/byte.h"

Task *create_npc_group(Task *parent, register void *entry)
{
    Task *group;
    TaskInit init;
    register int kind;
    unsigned i, stage;
    unsigned char model;

    /* the original loops forever on a placement table outside the megabyte
     * that holds MISSION_SET_BUFFER */
#ifdef __MWERKS__
    if ((unsigned)entry < 0x8cd00000 || (unsigned)entry > 0x8cdfffff) {
        for (;;) {
        }
    }
#endif

    stage = stage_group();
    switch (stage) {
    case STAGE_SHIBUYA:
        init = init_crowd_a;
        break;
    case STAGE_KOGANE:
        init = init_crowd_b;
        break;
    case STAGE_BENTEN:
        init = init_crowd_c;
        break;
    case STAGE_BANTAM:
    case STAGE_GRIND_SQUARE:
        init = init_crowd_e;
        break;
#ifndef __MWERKS__
    /* the original has no default, and leaves init unset in any other stage
     * group */
    default:
        return 0;
#endif
    }

    group = create_task(parent, update_npc_group, draw_npc_group, 0,
                        destroy_npc_group, sizeof(RootTask),
                        allocate_effect_id(), 0);
    ((RootTask *)group)->counter = 0;
    while ((model = load_u8(&((RoutePlacement *)entry)->model)) != 0xff) {
        int id;

        if (model >= NPC_MODELS) {
            break;
        }
        if (((RoutePlacement *)entry)->motion >= NPC_PLACEMENT_MOTIONS) {
            entry = (RoutePlacement *)entry + 1;
            continue;
        }
        id = allocate_effect_id();
        LOAD_U8_INTO(kind, entry);
        if ((kind & 255) == NPC_ALT_MODEL_A ||
            (kind & 255) == NPC_ALT_MODEL_B) {
            create_task_with_arg(group, update_alt_npc, draw_alt_npc, init,
                                 destroy_npc, sizeof(RouteNpc), id, entry, 0);
        } else {
            create_task_with_arg(group, update_npc, draw_npc, init, destroy_npc,
                                 sizeof(RouteNpc), id, entry, 0);
        }
        entry = (RoutePlacement *)entry + 1;
    }

    {
        unsigned offset;
        i = 0;
        offset = 0;
        do {
            *(RouteNpc **)((char *)npc_slots + offset) = 0;
            ((RouteNpc **)((char *)npc_slots + offset))[1] = 0;
            i += 2;
            offset += 2 * sizeof(*npc_slots);
        } while (i < NPC_SLOTS);
    }
    return group;
}

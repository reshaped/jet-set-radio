#include "enemy/enemy_tracking.h"
#include "enemy/enemy_loader.h"
#include "enemy/enemy_resources.h"
#include "stages/stage_targets.h"
#include "sound/effect_ids.h"
#include "task/queue.h"

void create_enemy_controller(Task *parent)
{
    if (!enemy_controller) {
        create_task(parent, update_enemy_controller, 0, init_enemy_controller,
                    destroy_enemy_controller, sizeof(EnemyLoader),
                    allocate_effect_id(),
                    TASK_WHEN_DISABLED | TASK_WHEN_PAUSED | TASK_WHEN_BUSY);
    }
}

EnemyGroup *create_enemy_group(Task *parent, EnemySpawn *spawns)
{
    EnemyGroup *group = (EnemyGroup *)create_task(
        parent, update_enemy_group, 0, init_enemy_group, destroy_enemy_group,
        sizeof(EnemyGroup), allocate_effect_id(), 0);
    group->spawns = spawns;
    return group;
}

void stop_enemy_group(EnemyGroup *group)
{
    Task *child;

    group->state = ENEMY_GROUP_STOPPING;
    for (child = group->task.child; child; child = child->next) {
        ((EnemyTask *)child)->flags |= ENEMY_STOP_REQUEST;
    }
}

void trigger_enemy_group(EnemyGroup *group)
{
    Task *child;

    for (child = group->task.child; child; child = child->next) {
        ((EnemyTask *)child)->flags |= ENEMY_TRIGGERED;
    }
}

static inline int enemy_bank_ready(unsigned id)
{
    return (enemy_banks[id]->state & 0xff) == ENEMY_READY;
}

EnemyResources *get_enemy_resources(unsigned type)
{
    if (type >= ENEMY_BANK_COUNT) {
        switch (type) {
        case ENEMY_BOMBER_ALT:
            if (enemy_bank_ready(ENEMY_BOMBER)) {
                return enemy_by_type[type];
            }
            break;
        case ENEMY_ROCKET_ALT:
            if (enemy_bank_ready(ENEMY_ROCKET)) {
                return enemy_by_type[type];
            }
            break;
        case ENEMY_FLAME_ALT:
            if (enemy_bank_ready(ENEMY_FLAME)) {
                return enemy_by_type[type];
            }
            break;
        case ENEMY_HEAVY_HELICOPTER_ALT:
            if (enemy_bank_ready(ENEMY_HEAVY_HELICOPTER)) {
                /* @bug enemy_by_type has 27 entries, and
                 * ENEMY_HEAVY_HELICOPTER_ALT, type 32, reads the sixth pointer
                 * past them. the original layout has police_motions[0] there,
                 * which the other arm returns */
#ifdef __MWERKS__
                return enemy_by_type[type];
#else
                return (EnemyResources *)police_motions[0];
#endif
            }
            break;
        case ENEMY_CHAIN:
            return &enemy_shared_parts;
        }
    } else if (enemy_bank_ready(type)) {
        return enemy_by_type[type];
    }
    return 0;
}

struct TargetState *attach_enemy_target(Task *task, struct StageObject *object,
                                        TextureList *textures)
{
    EnemyGroup *group = (EnemyGroup *)task;

    group->target = create_standard_target(object);
    group->target_textures = textures;
    return group->target;
}

void release_unused_enemy_slots(void)
{
    unsigned i;

    for (i = 0; i < ENEMY_RESIDENT_SLOTS; i++) {
        /* the port skips a slot whose type has no bank, where the original
         * reads past enemy_bank_refs */
#ifdef NONMATCHING
        if (enemy_slots[i].type >= ENEMY_BANK_COUNT) {
            continue;
        }
#endif
        if (enemy_bank_refs[enemy_slots[i].type] <= 0 &&
            enemy_slots[i].state == ENEMY_SLOT_ACTIVE) {
            enemy_slots[i].state = ENEMY_SLOT_UNUSED;
        }
    }
}

/* the port returns -1 for a bank_index past enemy_banks, where the original
 * reads past it */
int enemy_bank_slot(unsigned bank_index)
{
#ifdef NONMATCHING
    if (bank_index >= ENEMY_BANK_COUNT) {
        return -1;
    }
#endif
    return enemy_banks[bank_index]->slot;
}

/* type must be below ENEMY_EFFECT_TYPES, and actor_count no more than
 * ENEMY_EFFECT_ACTORS. the original tests neither */
void start_enemy_effect(Task *parent, unsigned type, unsigned actor_count,
                        EnemyEffectScene *data)
{
#ifdef NONMATCHING
    if (type >= ENEMY_EFFECT_TYPES || !actor_count || !data) {
        return;
    }
#endif
    if (queue_busy) {
        return;
    }

    if (type >= ENEMY_BANK_COUNT) {
        switch (type) {
        case ENEMY_BOMBER_ALT:
            if (!enemy_bank_ready(ENEMY_BOMBER)) {
                return;
            }
            break;
        case ENEMY_ROCKET_ALT:
            if (!enemy_bank_ready(ENEMY_ROCKET)) {
                return;
            }
            break;
        case ENEMY_FLAME_ALT:
            if (!enemy_bank_ready(ENEMY_FLAME)) {
                return;
            }
            break;
        }
    } else if (!enemy_bank_ready(type)) {
        return;
    }
    create_enemy_effect(parent, type, actor_count, data);
}

/* a release that leaves no references empties the bank's slot. the port
 * ignores a release with none left. it empties the slot only while the slot is
 * active and holds the bank */
static inline void change_ref(unsigned bank, int retain)
{
    if (retain) {
        ++enemy_bank_refs[bank];
#ifdef NONMATCHING
    } else if (enemy_bank_refs[bank] > 0 && --enemy_bank_refs[bank] == 0) {
        unsigned slot = enemy_banks[bank]->slot;
        if (slot < ENEMY_RESIDENT_SLOTS && enemy_slots[slot].type == bank &&
            enemy_slots[slot].state == ENEMY_SLOT_ACTIVE) {
            enemy_slots[slot].state = ENEMY_SLOT_UNUSED;
        }
#else
    } else if (--enemy_bank_refs[bank] <= 0) {
        enemy_slots[enemy_banks[bank]->slot].state = ENEMY_SLOT_UNUSED;
        enemy_bank_refs[bank] = 0;
#endif
    }
}

/* the same map from type to banks as request_enemy_bank's. the port's default
 * skips a type with no bank, where the original reads past enemy_bank_refs */
static inline void change_enemy_refs(unsigned type, int retain)
{
    switch (type) {
    case ENEMY_RIOT_WIDE:
        change_ref(ENEMY_RIOT_POLICE, retain);
        break;
    case ENEMY_BOMBER_ALT:
        change_ref(ENEMY_BOMBER, retain);
        break;
    case ENEMY_ROCKET_ALT:
        change_ref(ENEMY_ROCKET, retain);
        break;
    case ENEMY_FLAME_ALT:
        change_ref(ENEMY_FLAME, retain);
        break;
    case ENEMY_POLICE_CAR_SQUAD:
        change_ref(ENEMY_POLICE, retain);
        change_ref(ENEMY_PATROL_CAR, retain);
        break;
    case ENEMY_RIOT_CAR_SQUAD:
        change_ref(ENEMY_RIOT_POLICE, retain);
        change_ref(ENEMY_PATROL_CAR, retain);
        break;
    case ENEMY_PARACHUTIST_GROUP:
        change_ref(ENEMY_PARACHUTIST, retain);
        break;
    case ENEMY_KILLER_SEDAN_SQUAD:
        change_ref(ENEMY_KILLER, retain);
        change_ref(ENEMY_SEDAN, retain);
        break;
    case ENEMY_TANK_CONVOY:
        change_ref(ENEMY_TANK, retain);
        break;
    case ENEMY_CHAIN:
        break;
    case ENEMY_HEAVY_HELICOPTER_ALT:
        change_ref(ENEMY_HEAVY_HELICOPTER, retain);
        break;
    default:
#ifdef NONMATCHING
        if (type < ENEMY_BANK_COUNT) {
            change_ref(type, retain);
        }
#else
        change_ref(type, retain);
#endif
        break;
    }
}

void retain_enemy_bank(unsigned type)
{
    change_enemy_refs(type, 1);
}

void release_enemy_bank(unsigned type)
{
    change_enemy_refs(type, 0);
}

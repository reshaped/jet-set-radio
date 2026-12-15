/* init_group_enemy places an enemy by its type, then runs the type's setup.
 * a place_ function reads the head of spawn->data in the layout its types
 * share. place_enemy_count reads spawn->count instead. a field still unset at
 * the setup is zero, as create_task_with_arg cleared it */
#include "enemy/waypoint.h"
#include "motion/angles.h"
#include "ninja_memory.h"
#include "enemy/enemy_banks.h"
#include "sound/effect_ids.h"
#include "task/pool.h"

/* the nodes in the ring of an enemy that plans routes */
#define ENEMY_PATH_NODES 64

typedef struct {
    Vec3 position;
    Angles rotation;
    int count;
} EnemyPlacement;

typedef struct {
    Vec3 position;
    int angle;
} EnemyHeading;

void place_enemy_default(EnemyTask *, EnemySpawn *);
void place_enemy_waypoint(EnemyTask *, EnemySpawn *);
void place_enemy_position(EnemyTask *, EnemySpawn *);
void place_enemy_heading(EnemyTask *, EnemySpawn *);
void place_enemy_reversed(EnemyTask *, EnemySpawn *);
void place_enemy_rotated(EnemyTask *, EnemySpawn *);
void place_enemy_count(EnemyTask *, EnemySpawn *);

void init_group_enemy(Task *task, void *arg)
{
    EnemyTask *enemy = (EnemyTask *)task;
    EnemySpawn *spawn;
    EnemyLink *link, *node;

    enemy->leader = 0;
    spawn = (EnemySpawn *)arg;
    enemy->follower = 0;
    enemy->flags = ENEMY_WAIT_PATH | ENEMY_HIDDEN;
    enemy->player = (struct Player *)find_task(TASK_PLAYER);
    enemy->type = spawn->type;
    enemy->variant = spawn->variant;
    enemy->test_data = spawn->test_data;
    enemy->group_target = 0;
    enemy->target_frame = 0.0F;
    enemy->target_region = -1;

    switch (spawn->type) {
    case ENEMY_ROCKET:
    case ENEMY_TANK:
    case ENEMY_HELICOPTER:
    case ENEMY_HEAVY_HELICOPTER:
    case ENEMY_ROCKET_ALT:
    case ENEMY_HEAVY_HELICOPTER_ALT:
        place_enemy_waypoint(enemy, spawn);
        break;
    case ENEMY_PATROL_CAR:
    case ENEMY_POLICE_BIKE:
    case ENEMY_SEDAN:
        place_enemy_position(enemy, spawn);
        break;
    case ENEMY_SNIPER:
    case ENEMY_ELECTRIC:
        place_enemy_rotated(enemy, spawn);
        break;
    case ENEMY_ONISHIMA:
    case ENEMY_TURBAN:
        place_enemy_heading(enemy, spawn);
        break;
    case ENEMY_LOVE_SHOCKERS:
    case ENEMY_POISON_JAM:
    case ENEMY_NOISE_TANKS:
    case ENEMY_POLICE_CAR_SQUAD:
    case ENEMY_RIOT_CAR_SQUAD:
    case ENEMY_PARACHUTIST_GROUP:
    case ENEMY_KILLER_SEDAN_SQUAD:
    case ENEMY_TANK_CONVOY:
        place_enemy_reversed(enemy, spawn);
        break;
    case ENEMY_CHAIN:
        place_enemy_count(enemy, spawn);
        break;
    default:
        place_enemy_default(enemy, spawn);
        break;
    }

    if (enemy->type < ENEMY_BANK_COUNT) {
        link = enemy_lists[enemy->type];
        if (!link) {
            node = syMalloc(sizeof(EnemyLink));
            enemy_lists[enemy->type] = node;
        } else {
            while (link->next) {
                link = link->next;
            }
            link->next = syMalloc(sizeof(EnemyLink));
            node = link->next;
        }
#ifdef NONMATCHING
        if (node) {
            node->enemy = enemy;
            node->next = 0;
        }
#else
        node->enemy = enemy;
        node->next = 0;
#endif
    } else {
        enemy_lists[enemy->type] = 0;
    }
    if (enemy_setup[enemy->type]) {
        enemy_setup[enemy->type](task, spawn);
    }
    retain_enemy_bank(enemy->type);
}

void destroy_group_enemy(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    EnemyLink *node, *prev;

    if (enemy->storage) {
        syFree(enemy->storage);
    }
    free_effect_id(task->id);
    if (enemy->type < ENEMY_BANK_COUNT && enemy_lists[enemy->type]) {
        node = enemy_lists[enemy->type];
        prev = 0;
        while (node->enemy != enemy && node->next) {
            prev = node;
            node = node->next;
        }
        if (node->enemy != enemy) {
#ifdef NONMATCHING
            /* the port releases the bank of an enemy that isn't on its list.
             * the original returns with it still retained */
            release_enemy_bank(enemy->type);
#endif
            return;
        }
        if (node->next && prev) {
            prev->next = node->next;
        } else if (!prev) {
            if (!node->next) {
                enemy_lists[enemy->type] = 0;
            } else {
                enemy_lists[enemy->type] = node->next;
            }
        } else {
            prev->next = 0;
        }
        syFree(node);
    }
    release_enemy_bank(enemy->type);
}

void update_group_enemy(Task *task)
{
    EnemyTask *enemy = (EnemyTask *)task;
    if (enemy->flags & ENEMY_DEPARTED) {
        delete_task(task);
    }
}

void place_enemy_default(EnemyTask *enemy, EnemySpawn *spawn)
{
    EnemyPlacement *p = spawn->data;
    enemy->position = enemy->start = p->position;
    njMemCopy(&enemy->rotation, &p->rotation, sizeof(Angles));
    njMemCopy(&enemy->initial_rotation, &p->rotation, sizeof(Angles));
    enemy->count = p->count;
    if (!enemy->count) {
        enemy->flags |= ENEMY_DEPARTED;
    }
    enemy->storage = enemy->path = allocate_enemy_path(ENEMY_PATH_NODES);
    start_enemy_path(enemy);
}

void place_enemy_waypoint(EnemyTask *enemy, EnemySpawn *spawn)
{
    EnemyWaypoint *p = spawn->data;
    enemy->position = enemy->start = p->position;
    clear_bytes(&enemy->rotation, sizeof(Angles));
    clear_bytes(&enemy->initial_rotation, sizeof(Angles));
    enemy->path = 0;
    enemy->storage = 0;
    enemy->count = p->member_count;
    if (!enemy->count) {
        enemy->flags |= ENEMY_DEPARTED;
    }
}

void place_enemy_position(EnemyTask *enemy, EnemySpawn *spawn)
{
    Vec3 *p = spawn->data;
    enemy->position = enemy->start = *p;
    clear_bytes(&enemy->rotation, sizeof(Angles));
    clear_bytes(&enemy->initial_rotation, sizeof(Angles));
    enemy->path = 0;
    enemy->storage = 0;
}

void place_enemy_heading(EnemyTask *enemy, EnemySpawn *spawn)
{
    EnemyHeading *p = spawn->data;
    enemy->position = enemy->start = p->position;
    clear_bytes(&enemy->rotation, sizeof(Angles));
    clear_bytes(&enemy->initial_rotation, sizeof(Angles));
    enemy->rotation.y = enemy->initial_rotation.y = p->angle;
    enemy->count = 1;
    enemy->storage = enemy->path = allocate_enemy_path(ENEMY_PATH_NODES);
    start_enemy_path(enemy);
}

void place_enemy_reversed(EnemyTask *enemy, EnemySpawn *spawn)
{
    EnemyPlacement *p = spawn->data;
    enemy->position = enemy->start = p->position;
    njMemCopy(&enemy->initial_rotation, &p->rotation, sizeof(Angles));
    enemy->initial_rotation.y += ANGLE_HALF_TURN;
    enemy->path = 0;
    enemy->storage = 0;
}

void place_enemy_rotated(EnemyTask *enemy, EnemySpawn *spawn)
{
    EnemyPlacement *p = spawn->data;
    enemy->position = enemy->start = p->position;
    njMemCopy(&enemy->rotation, &p->rotation, sizeof(Angles));
    njMemCopy(&enemy->initial_rotation, &p->rotation, sizeof(Angles));
    enemy->count = p->count;
}

void place_enemy_count(EnemyTask *enemy, EnemySpawn *spawn)
{
    enemy->count = spawn->count;
    if (!enemy->count) {
        enemy->flags |= ENEMY_DEPARTED;
    }
}

void touch_enemy_slot(unsigned index)
{
    unsigned i;
    EnemySlot *slot;

    for (i = 0; i < ENEMY_RESIDENT_SLOTS; ++i) {
        if ((enemy_slot_order[i]->index & 0xff) == index) {
            slot = enemy_slot_order[i];
            break;
        }
    }
#ifndef __MWERKS__
    /* the original doesn't return here. when no resident entry has index, it
     * stores an unset slot in enemy_slot_order[4], which nothing reads */
    if (i == ENEMY_RESIDENT_SLOTS) {
        return;
    }
#endif
    for (; i < ENEMY_RESIDENT_SLOTS - 1; ++i) {
        enemy_slot_order[i] = enemy_slot_order[i + 1];
    }
    enemy_slot_order[i] = slot;
}

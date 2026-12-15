/* a chain group places one node at each of its positions. a node starts its
 * countdown once the skater is within CHAIN_TRIGGER_DISTANCE, or once its
 * group has ENEMY_TRIGGERED. it sets off an impact when CHAIN_COUNTDOWN_TICKS
 * run out. an impact recorded within CHAIN_IMPACT_DISTANCE of it the tick
 * before sets it off at once. a stop request before the countdown removes it
 * with no impact */
#include "timing.h"
#include "player/player.h"
#include "enemy/enemy_banks.h"
#include "enemy/enemy_tracking.h"
#include "motion/vector.h"
#include "enemy/enemy_chain.h"
#include "enemy/enemy_sound_slots.h"
#include "enemy/enemy_group.h"
#include "sound/effect_ids.h"
#include "collision/body_model.h"
#include "collision/geometry.h"
#include "enemy/enemy_impact.h"

#define CHAIN_TRIGGER_DISTANCE 100.0F
#define CHAIN_IMPACT_DISTANCE 30.0F
#define CHAIN_COUNTDOWN_TICKS (2 * GAME_TICKS_PER_SECOND)

struct ChainNode {
    Task task;
    ChainPoint point;
    EnemyTask *owner;
    int state, ticks;
    CollisionBody *body;
    Hit *hits;
};

void init_chain_node(Task *task);
void destroy_chain_node(Task *task);
void update_chain_node(Task *task);
int chain_point_nearby(ChainNode *node);

void setup_chain_group(Task *task, EnemySpawn *spawn)
{
    EnemyTask *enemy = (EnemyTask *)task;
    unsigned i;
    ChainPoint *prev = 0;
    Vec3 *position = spawn->data;

    enemy->chain = 0;
    for (i = 0; i < enemy->count; ++i) {
        ChainNode *node = (ChainNode *)create_task(
            task, update_chain_node, 0, init_chain_node, destroy_chain_node,
            sizeof(ChainNode), allocate_effect_id(), 0);
        node->owner = enemy;
        node->point.previous = 0;
        node->point.next = 0;
        node->point.task = &node->task;
        if (i == 0) {
            enemy->chain = &node->point;
        }
        if (prev) {
            prev->next = &node->point;
            node->point.previous = prev;
        }
        prev = &node->point;
        prev->index = i;
        prev->position = *position;
        ++position;
    }
}

void init_chain_node(Task *task)
{
    ChainNode *node = (ChainNode *)task;
    node->state = CHAIN_WAIT_FOR_TRIGGER;
    node->point.flags = 0;
    node->ticks = 0;
    node->body = 0;
    node->hits = 0;
}

void destroy_chain_node(Task *task)
{
    ChainNode *node = (ChainNode *)task;
    if (node->body) {
        free_body(node->body);
    }
    free_effect_id(task->id);
}

void update_chain_node(Task *task)
{
    ChainNode *node = (ChainNode *)task;
    if (!(node->point.flags & ENEMY_DEPARTED)) {
        enemy_chain_states[node->state](node);
    }
}

void chain_wait_for_trigger(ChainNode *node)
{
    if (chain_point_nearby(node)) {
        node->state = CHAIN_SPAWN_EFFECT;
    } else if (njDistanceP2P(&node->owner->player->position,
                             &node->point.position) <= CHAIN_TRIGGER_DISTANCE ||
               (node->owner->flags & ENEMY_TRIGGERED)) {
        node->state = CHAIN_COUNTDOWN;
    } else if (node->owner->flags & ENEMY_STOP_REQUEST) {
        node->state = CHAIN_UNLINK;
    }
}

void chain_countdown(ChainNode *node)
{
    if (chain_point_nearby(node) || ++node->ticks >= CHAIN_COUNTDOWN_TICKS) {
        node->state = CHAIN_SPAWN_EFFECT;
    } else {
        offer_enemy_sound(&node->point.position, ENEMY_SOUND_CHAIN);
    }
}

void chain_spawn_effect(ChainNode *node)
{
    create_enemy_impact_effect(&node->point.position, IMPACT_COMMON);
    node->state = CHAIN_UNLINK;
}

void chain_unlink_and_delete(ChainNode *node)
{
    node->point.flags |= (ENEMY_DEPARTED | ENEMY_HIDDEN);
    if (node->point.previous) {
        node->point.previous->next = node->point.next;
        if (node->point.next) {
            node->point.next->previous = node->point.previous;
        }
    } else {
        node->owner->chain = node->point.next;
        if (node->point.next) {
            node->point.next->previous = 0;
        } else {
            node->owner->flags |= ENEMY_DEPARTED;
        }
    }
    delete_task(&node->task);
}

/* row and column are byte offsets into enemy_impact_points, spelled as shifts
 * and adds. a row of ENEMY_IMPACT_LIMIT vectors is 96 bytes */
#pragma opt_propagation off
int chain_point_nearby(ChainNode *node)
{
    unsigned i = 0;
    unsigned column = i * 2;

    column += i;
    column <<= 2;
    while (i < enemy_last_impact_count) {
        unsigned row = enemy_last_impact_row * 2;
        row += enemy_last_impact_row;
        row <<= 5;
        if (vector_distance(
                (Vec3 *)((char *)enemy_impact_points + row + column),
                &node->point.position) < CHAIN_IMPACT_DISTANCE) {
            return 1;
        }
        column += sizeof(Vec3);
        ++i;
    }
    return 0;
}

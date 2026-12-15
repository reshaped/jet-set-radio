/* a route alternates center nodes and crossing nodes. a center node holds a
 * region's index and points at the region's center. a crossing node has
 * is_crossing set and points at a crossing. its index is the region the route
 * enters there. a negative index ends the route */
#include "player/player.h"
#include "enemy/enemy_group.h"
#include "enemy/enemy_tracking.h"
#include "task/pool.h"
#include "stages/group.h"

EnemyPath *allocate_enemy_path(unsigned count)
{
#ifdef NONMATCHING
    if (count == 0) {
        return 0;
    }
#endif
    EnemyPath *head = syMalloc(sizeof(EnemyPath) * count);
    EnemyPath *node = head;
    unsigned i;
#ifdef NONMATCHING
    if (!head) {
        return 0;
    }
#endif
    for (i = 0; i < count - 1; ++i, ++node) {
        node->index = -1;
        node->next = node + 1;
    }
    node->index = -1;
    node->next = head;
    return head;
}

int start_enemy_path(EnemyTask *enemy)
{
    EnemyPath *path = enemy->path;
    int index = find_enemy_region(enemy_regions, &enemy->position);
    path->index = index;
    enemy->region = index;
    return index >= 0;
}

int update_enemy_route(EnemyTask *enemy)
{
    int target = find_enemy_region(enemy_regions, enemy->target);
    if (target < 0) {
        enemy->path->index = -1;
        enemy->target_region = target;
        return ENEMY_OFF_MAP;
    }
    if (target == enemy->region) {
        enemy->path->index = target;
        enemy->path->is_crossing = 0;
        enemy->path->point = &enemy_regions->regions[target].center;
        enemy->path->next->index = -1;
        enemy->target_region = target;
        return ENEMY_SAME_REGION;
    }
    if (enemy->target_region != target) {
        build_enemy_route(enemy, target);
    }
    enemy->target_region = target;
    return ENEMY_OTHER_REGION;
}

/* return nonzero when the enemy is triggered: by ENEMY_TRIGGERED, which it
 * clears, or by its path test. it then sets ENEMY_GROUP_TRIGGERED on the
 * enemy's group */
int poll_enemy_trigger(EnemyTask *enemy)
{
    if (enemy->flags & ENEMY_TRIGGERED) {
        enemy->flags &= ~ENEMY_TRIGGERED;
        ((EnemyGroup *)enemy->task.parent)->flags |= ENEMY_GROUP_TRIGGERED;
        return 1;
    }
    if (enemy_path_tests[enemy->variant](&enemy->task)) {
        ((EnemyGroup *)enemy->task.parent)->flags |= ENEMY_GROUP_TRIGGERED;
        return 1;
    }
    return 0;
}

/* return build_enemy_patrol's result, unless the skater is farther than limit.
 * the route is then the center of the enemy's own region alone, and
 * build_enemy_patrol_in_range returns zero */
#pragma opt_propagation off
int build_enemy_patrol_in_range(EnemyTask *enemy, float limit)
{
    Vec3 *player = &enemy->player->position;
    Vec3 *position = &enemy->position;
    float x = player->x - position->x;
    float y = player->y - position->y;
    float z = player->z - position->z;
    int index;

    if (x * x + y * y + z * z > limit * limit) {
        enemy->path->index = enemy->region;
        enemy->path->is_crossing = 0;
        index = enemy->region;
        enemy->path->point = &enemy_regions->regions[index].center;
        enemy->path->next->index = -1;
        return 0;
    }
    return build_enemy_patrol(enemy);
}
